#pragma once
#import <MetalKit/MetalKit.h>
#include "../Core/Zoning.hpp"

namespace ca::zone {
// One Metal instance per lot. Corner and midpoint elevations follow the terrain.
struct LotData {F4 basis,tint,h0,h1,options;};
static_assert(sizeof(LotData)==80);
struct Tile {
    id<MTLBuffer> buffer=nil;
    NSUInteger count=0;
    V center{};
    float radius=0;
};
class Overlay {
    unordered_map<int,Tile> gpu;
public:
    void sync(Grid &grid,const Surface &terrain,id<MTLDevice> dev){
        if(grid.fullUpload){
            gpu.clear();
            for(auto &entry:grid.chunks)grid.dirty.insert(entry.first);
            grid.fullUpload=false;
        }
        vector<LotData> data;
        for(int key:grid.dirty){
            auto found=grid.chunks.find(key);
            if(found==grid.chunks.end()){gpu.erase(key);continue;}
            data.clear();
            float low=1e6f,high=-1e6f;
            for(int i:found->second){
                auto &p=grid.plots[i];bool selected=grid.chosen.count(i)!=0;
                if(!grid.available(i)&&!selected)continue;
                Use shown=p.use;bool removing=false;
                if(selected){
                    if(grid.tool==Frontage){
                        removing=(grid.sides&(1u<<p.bank))==0;
                    }else{shown=grid.current;removing=grid.erase;}
                }
                if(!grid.show&&!selected&&shown==Use::Vacant)continue;
                V color=catalog[int(shown)].color;
                if(selected&&grid.tool==Frontage)color=p.bank?V{.22f,.8f,1}:V{1,.77f,.18f};
                if(removing)color={1,.22f,.16f};
                low=min(low,p.center.y);high=max(high,p.center.y);
                float heights[9];
                for(int v=0;v<9;v++){
                    V q=p.center+p.axis*float((v%3-1)*4)+road::side(p.axis)*float((v/3-1)*4);
                    heights[v]=terrain.ground(q.x,q.z)+.29f;
                }
                auto &h=heights;
                data.push_back({{p.center.x,p.center.z,p.axis.x,p.axis.z},
                    vec(color,selected?.88f:(shown==Use::Vacant?.215f:.69f)),
                    {h[0],h[1],h[2],h[3]},{h[4],h[5],h[6],h[7]},
                    {h[8],selected?1.f:0.f,grid.show?1.f:0.f,removing?-1.f:float(int(shown))}});
            }
            if(data.empty()){gpu.erase(key);continue;}
            auto &tile=gpu[key];tile.count=data.size();
            tile.center={float(key%32*128-1984),(low+high)*.5f,float(key/32*128-1984)};
            tile.radius=102.f+(high-low)*.5f;
            tile.buffer=[dev newBufferWithBytes:data.data() length:data.size()*sizeof(LotData) options:MTLResourceStorageModeShared];
        }
        grid.dirty.clear();
    }
    void draw(id<MTLRenderCommandEncoder> encoder,const CameraFrame &camera){
        for(auto &entry:gpu){
            const auto &t=entry.second;
            V d=t.center-camera.eye;float z=dot(d,camera.forward),r=t.radius;
            if(!t.buffer||z< -r||fabsf(dot(d,camera.right))>z*camera.tx+r*(1+camera.tx)
               ||fabsf(dot(d,camera.up))>z*camera.ty+r*(1+camera.ty))continue;
            [encoder setVertexBuffer:t.buffer offset:0 atIndex:0];
            [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:24 instanceCount:t.count];
        }
    }
};
}
