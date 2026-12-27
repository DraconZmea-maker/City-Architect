#pragma once
#include "../Core/Architecture.hpp"
#include <functional>
namespace ca::city {
struct Batch {
    id<MTLBuffer> buffer=nil;
    array<NSUInteger,ShapeCount> counts{};
    V center{};
    float radius=0;
    int lod=-1;
};
struct CityRenderer {
    int missing=-1;
    float detail=1,range=6000;
    id<MTLBuffer> units=nil;
    array<NSUInteger,ShapeCount> starts{},sizes{};
    unordered_map<int,Batch> loaded;
    bool start(id<MTLDevice> dev){
        vector<UnitVertex> all;
        for(int k=0;k<ShapeCount;k++){
            auto v=primitive(Shape(k));starts[k]=all.size();sizes[k]=v.size();
            all.insert(all.end(),v.begin(),v.end());
        }
        units=[dev newBufferWithBytes:all.data() length:all.size()*sizeof(UnitVertex) options:MTLResourceStorageModeShared];
        return units!=nil;
    }
    static bool visible(const Batch &b,const CameraFrame &f){
        V d=b.center-f.eye;float z=dot(d,f.forward),r=b.radius;
        return z>=-r&&fabsf(dot(d,f.right))<=z*f.tx+r*(1+f.tx)&&fabsf(dot(d,f.up))<=z*f.ty+r*(1+f.ty);
    }
    void sync(District &district,const CameraFrame &camera,id<MTLDevice> dev,
              std::function<void(int,int)> progress={}){
        const bool preload=bool(progress);
        bool firstFrame=loaded.empty();
        for(int key:district.dirty){
            auto &b=loaded[key];float lo=1e6f,hi=-1e6f;
            for(auto idKey:district.tiles[key]){
                auto &site=district.lots.at(idKey);if(site.phase==Phase::Waiting)continue;
                lo=min(lo,site.low);hi=max(hi,site.base+site.height()+8);
            }
            if(hi<lo){loaded.erase(key);continue;}
            b.center={float(key%32*128-1984),.5f*(hi+lo),float(key/32*128-1984)};
            b.radius=hypotf(121,.5f*(hi-lo));
            b.lod=-1; // Keep the last valid mesh until its replacement is uploaded.
        }
        district.dirty.clear();
        vector<pair<float,int>> rebuild;
        for(auto &item:loaded){
            Batch &b=item.second;float distance=road::len(camera.eye-b.center)/detail;
            if(!preload&&distance*detail>range+b.radius)continue;
            bool inView=visible(b,camera);
            if(!preload&&!inView&&distance>620)continue;
            int lod=distance<(b.lod==0?270:230)?0:distance<(b.lod==1?660:580)?1:2;
            if(b.lod!=lod)rebuild.emplace_back(distance+(inView?0:10000)+(b.buffer?4000:0),item.first);
        }
        sort(rebuild.begin(),rebuild.end());
        int budget=preload?int(rebuild.size()):(firstFrame?24:8);
        for(auto pair:rebuild){
            if(!budget--)break;
            auto &b=loaded.at(pair.second);float d=road::len(camera.eye-b.center)/detail;
            int target=d<(b.lod==0?270:230)?0:d<(b.lod==1?660:580)?1:2;
            if(preload){if(d>480||(!visible(b,camera)&&d>230))target=2;}
            else if(firstFrame&&rebuild.size()>24&&d>250)target=2;
            Kit kit;
            for(auto key:district.tiles.at(pair.second)){
                auto &site=district.lots.at(key);
                array<size_t,ShapeCount> first{};
                for(int i=0;i<ShapeCount;i++)first[i]=kit.parts[i].size();
                kit.build(site,target);
                if(site.blackout)for(int i=0;i<ShapeCount;i++)
                    for(size_t j=first[i];j<kit.parts[i].size();j++)kit.parts[i][j].detail.w=-1;
                if(site.overlay==-1)continue;
                float v=site.overlay*.01f;
                V shade=v<0?V{.28f,.33f,.38f}:V{min(1.f,1.84f*(1-v)),min(.90f,1.65f*v)+.06f,.16f};
                for(int i=0;i<ShapeCount;i++)for(size_t j=first[i];j<kit.parts[i].size();j++)
                    kit.parts[i][j].tint=vec(shade,19);
            }
            NSUInteger bytes=kit.count()*sizeof(Part);if(!bytes){missing=pair.second;b.buffer=nil;b.lod=target;continue;}
            id<MTLBuffer> buf=[dev newBufferWithLength:bytes options:MTLResourceStorageModeShared];
            if(!buf){missing=pair.second;continue;}
            auto *destination=static_cast<Part *>(buf.contents);
            for(int i=0;i<ShapeCount;i++){
                auto &v=kit.parts[i];b.counts[i]=v.size();
                destination=std::copy(v.begin(),v.end(),destination);
            }
            b.buffer=buf;b.lod=target;
            if(preload&&(budget%8==0))progress(int(rebuild.size())-budget,int(rebuild.size()));
        }
    }
    void draw(id<MTLRenderCommandEncoder> encoder,const CameraFrame &f,bool depthOnly,float extent,V focus){
        [encoder setVertexBuffer:units offset:0 atIndex:0];
        for(auto &entry:loaded){
            const Batch &b=entry.second;
            if(!b.buffer||road::len(f.eye-b.center)>range+b.radius||(depthOnly?road::flat(b.center-focus)>extent*1.45f+b.radius:!visible(b,f)))continue;
            NSUInteger offset=0;
            for(int i=0;i<ShapeCount;i++){
                if(!b.counts[i])continue;
                [encoder setVertexBuffer:b.buffer offset:offset atIndex:3];
                [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:starts[i] vertexCount:sizes[i] instanceCount:b.counts[i]];
                offset+=b.counts[i]*sizeof(Part);
            }
        }
    }
};
}
