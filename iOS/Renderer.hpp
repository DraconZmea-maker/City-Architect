#pragma once
#import <MetalKit/MetalKit.h>
#include <unordered_map>
#include "../Core/RoadMesh.hpp"
#include "ZoneRenderer.hpp"
#include "CityRenderer.hpp"

namespace ca {
struct FrameData {
    Mat vp,lightVP;
    F4 eye,right,up,forward,sun,light,params;
};
static_assert(sizeof(Vertex)==36 && sizeof(Tree)==32 && sizeof(FrameData)==240);
struct BufferMesh {
    id<MTLBuffer> vertices=nil,indices=nil;
    NSUInteger count=0;
    void upload(id<MTLDevice> dev,const Mesh &mesh){
        vertices=[dev newBufferWithBytes:mesh.vertices.data() length:mesh.vertices.size()*sizeof(Vertex) options:MTLResourceStorageModeShared];
        indices=[dev newBufferWithBytes:mesh.indices.data() length:mesh.indices.size()*sizeof(uint32_t) options:MTLResourceStorageModeShared];
        count=mesh.indices.size();
    }
    void draw(id<MTLRenderCommandEncoder> encoder,NSUInteger instances=1)const{
        [encoder setVertexBuffer:vertices offset:0 atIndex:0];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:count indexType:MTLIndexTypeUInt32
                indexBuffer:indices indexBufferOffset:0 instanceCount:instances];
    }
};
struct Group {V center; NSUInteger start,count;};
struct RoadBuffer {
    id<MTLBuffer> vertices=nil,indices=nil;
    vector<road::Batch> batches;
    void upload(id<MTLDevice> dev,road::Geometry &mesh){
        batches=std::move(mesh.batches);
        vertices=nil;indices=nil;
        if(mesh.indices.empty())return;
        vertices=[dev newBufferWithBytes:mesh.vertices.data() length:mesh.vertices.size()*sizeof(road::PaveVertex) options:MTLResourceStorageModeShared];
        indices=[dev newBufferWithBytes:mesh.indices.data() length:mesh.indices.size()*sizeof(uint32_t) options:MTLResourceStorageModeShared];
    }
    void draw(id<MTLRenderCommandEncoder> e,CameraFrame c,bool depthOnly){
        if(!vertices||!indices)return;
        [e setVertexBuffer:vertices offset:0 atIndex:0];
        size_t first=0,count=0;
        auto flush=[&](){
            if(count)[e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:count indexType:MTLIndexTypeUInt32
                        indexBuffer:indices indexBufferOffset:first*sizeof(uint32_t)];
            count=0;
        };
        for(const auto &batch:batches){
            V d=batch.center-c.eye;
            float z=dot(d,c.forward),r=batch.radius;
            if(!depthOnly&&(z < -r||fabsf(dot(d,c.right))>z*c.tx+r*(1+c.tx)
                ||fabsf(dot(d,c.up))>z*c.ty+r*(1+c.ty)))continue;
            if(first+count!=batch.first)flush();
            if(!count)first=batch.first;
            count+=batch.count;
        }
        flush();
    }
};
class Renderer {
    id<MTLDevice> dev;
    id<MTLLibrary> library;
    id<MTLCommandQueue> queue;
    id<MTLRenderPipelineState> landPS,treesPS,depthLand,depthTrees,waterPS,skyPS,roadPS,depthRoad;
    RoadBuffer proposal;
    unordered_set<uint64_t> superseded;
    id<MTLRenderPipelineState> parcelPS;
    zone::Overlay parcels;
    city::CityRenderer blocks;
    id<MTLRenderPipelineState> cityPS,depthCity;
    float shadowExtent=0;
    unordered_map<uint64_t,RoadBuffer> streets;
    id<MTLTexture> portalMask;
    bool editing=false;
    id<MTLDepthStencilState> test;
    id<MTLTexture> shadowMap,reflection,reflectionDepth;
    id<MTLBuffer> treeBuffer;
    BufferMesh land,pine,water;
    vector<Group> groups;
    id<MTLRenderPipelineState> make(NSString *vs,NSString *fs){
        MTLRenderPipelineDescriptor *d=[MTLRenderPipelineDescriptor new];
        d.vertexFunction=[library newFunctionWithName:vs];
        if(fs){
            d.fragmentFunction=[library newFunctionWithName:fs];
            auto color=d.colorAttachments[0];
            color.pixelFormat=MTLPixelFormatBGRA8Unorm;
            if(![fs isEqualToString:@"skyFS"]){
                color.blendingEnabled=YES;
                color.sourceRGBBlendFactor=MTLBlendFactorSourceAlpha;
                color.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
                color.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
            }
        }
        d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
        NSError *error=nil;
        auto p=[dev newRenderPipelineStateWithDescriptor:d error:&error];
        if(!p)NSLog(@"Metal pipeline %@ %@",vs,error);
        return p;
    }
    id<MTLTexture> texture(int w,int h,bool depth){
        auto fmt=depth?MTLPixelFormatDepth32Float:MTLPixelFormatBGRA8Unorm;
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt width:w height:h mipmapped:NO];
        d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
        d.storageMode=MTLStorageModePrivate;
        return [dev newTextureWithDescriptor:d];
    }
    void prepareTargets(int w,int h){
        int size=shadows==0?1:(shadows==1?1024:2048);
        if(shadowMap.width!=NSUInteger(size))shadowMap=texture(size,size,true);
        int rw=mirrors?w/(mirrors==1?4:2):1;
        int rh=mirrors?h/(mirrors==1?4:2):1;
        if(reflection.width!=NSUInteger(rw)||reflection.height!=NSUInteger(rh)){
            reflection=texture(rw,rh,false);reflectionDepth=texture(rw,rh,true);
        }
    }
    static MTLRenderPassDescriptor* pass(id<MTLTexture> depth,id<MTLTexture> color){
        auto p=[MTLRenderPassDescriptor renderPassDescriptor];
        p.depthAttachment.texture=depth;
        p.depthAttachment.clearDepth=1;
        p.depthAttachment.loadAction=MTLLoadActionClear;
        p.depthAttachment.storeAction=color?MTLStoreActionDontCare:MTLStoreActionStore;
        if(color){
            p.colorAttachments[0].texture=color;
            p.colorAttachments[0].loadAction=MTLLoadActionDontCare;
            p.colorAttachments[0].storeAction=MTLStoreActionStore;
        }
        return p;
    }
    void scene(id<MTLCommandBuffer> cmd,MTLRenderPassDescriptor *desc,FrameData u,
               CameraFrame camera,bool depthOnly,bool mirrored){
        auto e=[cmd renderCommandEncoderWithDescriptor:desc];
        u.vp=depthOnly?u.lightVP:camera.projection();
        bool xray=editing&&!mirrored&&!depthOnly&&(editor.underground||editor.level<0);
        u.eye=vec(camera.eye,xray?-1.f:1.f);u.right=vec(camera.right*camera.tx,0);
        u.up=vec(camera.up*camera.ty,0);u.forward=vec(camera.forward,showGrid&&!mirrored?1.f:0.f);
        u.params.y=mirrored?-1:1;
        [e setVertexBytes:&u length:sizeof(u) atIndex:1];
        if(!depthOnly){
            [e setFragmentBytes:&u length:sizeof(u) atIndex:1];
            [e setRenderPipelineState:skyPS];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            [e setFragmentTexture:shadowMap atIndex:0];
            [e setFragmentTexture:portalMask atIndex:2];
        }else{
            [e setDepthBias:1.0 slopeScale:1.7 clamp:.001];
        }
        [e setDepthStencilState:test];
        [e setRenderPipelineState:(depthOnly?depthLand:landPS)];
        if(!xray)land.draw(e);
        [e setRenderPipelineState:(depthOnly?depthTrees:treesPS)];
        [e setVertexBuffer:treeBuffer offset:0 atIndex:2];
        if(!xray&&(!zoning||depthOnly||mirrored))for(auto g:groups){
            if(!depthOnly){
                V delta=g.center-camera.eye;
                float z=dot(delta,camera.forward);
                constexpr float radius=340;
                if(z < -radius || fabsf(dot(delta,camera.right))>z*camera.tx+radius*(1+camera.tx)
                    || fabsf(dot(delta,camera.up))>z*camera.ty+radius*(1+camera.ty))continue;
            }
            [e setVertexBufferOffset:g.start*sizeof(Tree) atIndex:2];
            pine.draw(e,g.count);
        }
        if(!zoning&&!xray){
            [e setRenderPipelineState:(depthOnly?depthCity:cityPS)];
            blocks.draw(e,camera,depthOnly,shadowExtent,this->camera.focus(surface));
        }
        [e setRenderPipelineState:(depthOnly?depthRoad:roadPS)];
        for(auto &item:streets){
            if(!depthOnly&&!mirrored&&superseded.count(item.first))continue;
            item.second.draw(e,camera,depthOnly);
        }
        if(!depthOnly&&!mirrored){
            proposal.draw(e,camera,false);
            [e setRenderPipelineState:waterPS];
            [e setFragmentTexture:reflection atIndex:1];
            water.draw(e);
            if(zoning){
                [e setRenderPipelineState:parcelPS];
                parcels.draw(e,camera);
            }
            if(xray){
                [e setRenderPipelineState:landPS];
                land.draw(e);
            }
        }
        [e endEncoding];
    }
public:
    Surface surface;
    road::Editor editor;
    zone::Grid zones;
    city::District district;
    bool zoning=false;
    template<typename Callback> void enumerateMeshes(const road::Graph &g,Callback cache){
        vector<uint64_t> nodeKey;
        auto combine=[](uint64_t h,uint64_t v){return (h^v)*1099511628211ULL;};
        for(size_t i=0;i<g.nodes.size();i++){
            uint64_t key=1469598103934665603ULL;
            for(int id:g.nodes[i].edges)key=combine(key,g.edges[id].uid*2+(g.edges[id].from==int(i)));
            nodeKey.push_back(key);
            if(g.nodes[i].edges.size()>1)cache(key,[&](auto &m){m.junction(g,int(i));});
        }
        for(size_t i=0;i<g.edges.size();i++){
            auto &e=g.edges[i];
            uint64_t key=combine(combine(e.uid,nodeKey[e.from]),nodeKey[e.to]);
            // Re-evaluate pier exclusions when another road passes below this span.
            bool elevated=false;
            for(V p:e.path)if(p.y>surface.ground(p.x,p.z)+2){elevated=true;break;}
            if(elevated)for(auto &other:g.edges){
                if(e.uid==other.uid)continue;
                bool nearSpan=false;
                for(V p:e.path){
                    for(V q:other.path)if(p.y-q.y>4&&road::flat(p-q)<36){nearSpan=true;break;}
                    if(nearSpan)break;
                }
                if(nearSpan)key=combine(key,other.uid);
            }
            cache(key,[&](auto &m){m.segment(g,int(i));});
        }
    }
    void rebuildStreets(){
        superseded.clear();
        unordered_map<uint64_t,RoadBuffer> next;
        enumerateMeshes(editor.graph,[&](uint64_t key,auto build){
            auto it=streets.find(key);
            if(it!=streets.end()){next.emplace(key,std::move(it->second));return;}
            road::Geometry mesh(surface);build(mesh);next[key].upload(dev,mesh);
        });
        zones.rebuild(surface,editor.graph);
        district.reconcile(surface,zones);
        streets.swap(next);next.clear();
        updatePortals();reloadForest();
    }
    void updatePortals(){
        constexpr int n=2048;
        vector<uint8_t> mask(n*n);
        for(const auto &e:editor.graph.edges){
            float w=e.frontage();
            for(size_t i=0;i<e.path.size();i++){
                V p=e.path[i];float inside=surface.ground(p.x,p.z)-p.y;
                if(inside<.07f||inside>5.45f)continue;
                V axis=road::tangent(e.path,i);
                for(float x=-w;x<=w;x+=.9f)for(float t=-1.6f;t<=1.6f;t+=.8f){
                    V q=p+road::side(axis)*x+axis*t;
                    int a=int(q.x*.5f+1024),b=int(q.z*.5f+1024);
                    if(a>=0&&a<n&&b>=0&&b<n)mask[b*n+a]=255;
                }
            }
        }
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:n height:n mipmapped:NO];
        desc.usage=MTLTextureUsageShaderRead;desc.storageMode=MTLStorageModeShared;
        portalMask=[dev newTextureWithDescriptor:desc];
        [portalMask replaceRegion:MTLRegionMake2D(0,0,n,n) mipmapLevel:0 withBytes:mask.data() bytesPerRow:n];
    }
    void rebuildProposal(bool visible){
        editing=visible;
        road::Geometry mesh(surface);
        superseded.clear();
        if(visible){
            bool joined=false;
            if(editor.ready()&&editor.mode!=road::Remove){
                road::Graph planned;
                if(editor.integrate(planned,surface)){
                    for(auto &entry:streets)superseded.insert(entry.first);
                    mesh.ghost=1;
                    enumerateMeshes(planned,[&](uint64_t key,auto build){
                        if(superseded.erase(key))return;
                        build(mesh);
                    });
                    joined=true;
                }
            }
            mesh.ghost=0;
            mesh.preview(editor,clamp(camera.distance*.014f,1.2f,11.f),joined);
        }
        proposal.upload(dev,mesh);
    }
    Orbit camera,target;
    Clock clock;
    bool showGrid=false;
    int shadows=2,mirrors=1;
    bool start(id<MTLDevice> device){
        dev=device;queue=[dev newCommandQueue];
        library=[dev newDefaultLibrary];
        if(!library)return false;
        landPS=make(@"terrainVS",@"terrainFS");treesPS=make(@"forestVS",@"terrainFS");
        depthLand=make(@"terrainVS",nil);depthTrees=make(@"forestVS",nil);
        cityPS=make(@"cityVS",@"cityFS");depthCity=make(@"cityVS",nil);
        parcelPS=make(@"parcelVS",@"parcelFS");
        roadPS=make(@"streetVS",@"streetFS");depthRoad=make(@"streetVS",nil);
        skyPS=make(@"skyVS",@"skyFS");waterPS=make(@"terrainVS",@"waterFS");
        MTLDepthStencilDescriptor *ds=[MTLDepthStencilDescriptor new];
        ds.depthWriteEnabled=YES;ds.depthCompareFunction=MTLCompareFunctionLess;
        test=[dev newDepthStencilStateWithDescriptor:ds];
        land.upload(dev,surface.land);pine.upload(dev,surface.pine);water.upload(dev,surface.water);
        updatePortals();reloadForest();
        return cityPS&&depthCity&&blocks.start(dev)&&parcelPS&&portalMask&&queue&&roadPS&&depthRoad&&test&&landPS&&treesPS&&depthLand&&depthTrees&&skyPS&&waterPS&&treeBuffer
            &&land.vertices&&land.indices&&pine.vertices&&pine.indices&&water.vertices&&water.indices;
    }
    void reloadForest(){
        groups.clear();
        road::Clearance clearance(editor.graph,&surface);
        vector<Tree> bins[256],ordered;
        for(auto t:surface.trees){
            if(clearance.covered(t.placement.x,t.placement.z))continue;
            V q{t.placement.x,0,t.placement.z};bool blocked=false;
            zones.nearby(q,9,[&](int i){
                const auto &p=zones.plots[i];
                if(p.use!=zone::Use::Vacant&&p.access&&p.contains(q,2.2f))blocked=true;
            });
            if(blocked)continue;
            int x=int((t.placement.x+2048)/256),z=int((t.placement.z+2048)/256);
            bins[z*16+x].push_back(t);
        }
        for(int i=0;i<256;i++)if(!bins[i].empty()){
            groups.push_back({{float(i%16*256-1920),145,float(i/16*256-1920)},ordered.size(),bins[i].size()});
            ordered.insert(ordered.end(),bins[i].begin(),bins[i].end());
        }
        if(ordered.empty())return;
        treeBuffer=[dev newBufferWithBytes:ordered.data() length:ordered.size()*sizeof(Tree) options:MTLResourceStorageModeShared];
    }
    bool render(MTKView *view,double dt){
        auto desc=view.currentRenderPassDescriptor;
        auto drawable=view.currentDrawable;
        if(!desc||!drawable)return false;
        int w=int(drawable.texture.width),h=int(drawable.texture.height);
        if(w<8||h<8)return false;
        prepareTargets(w,h);
        if(district.seen!=zones.revision){
            district.reconcile(surface,zones);
            reloadForest();
        }
        if(zoning)parcels.sync(zones,surface,dev);
        if(!shadowMap||!reflection||!reflectionDepth)return false;
        if(clock.running)district.advance(zones,float(dt));
        clock.advance(dt);camera.approach(target,float(dt));
        V sun=clock.sun(),light=sun.y>=0?sun:sun*(-1);
        light.y=max(.12f,light.y);light=unit(light);
        auto f=camera.frame(surface,float(w)/h);
        float extent=clamp(camera.distance*1.25f,180.f,3100.f);
        shadowExtent=extent;
        if(!zoning)blocks.sync(district,f,dev);
        FrameData u={};
        u.lightVP=shadowMatrix(camera.focus(surface),light,extent);
        u.light=vec(light,.55f*extent/float(shadowMap.width));
        u.sun=vec(sun,smooth(-.135f,.16f,sun.y));
        u.params={float(clock.elapsed),1,float(shadows),float(mirrors)};
        id<MTLCommandBuffer> cmd=[queue commandBuffer];
        if(shadows)scene(cmd,pass(shadowMap,nil),u,f,true,false);
        if(mirrors)scene(cmd,pass(reflectionDepth,reflection),u,f.mirror(),false,true);
        scene(cmd,desc,u,f,false,false);
        [cmd presentDrawable:drawable];[cmd commit];
        return true;
    }
};
}
