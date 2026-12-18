#pragma once
#import <MetalKit/MetalKit.h>
#include "../Core/RoadMesh.hpp"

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
    RoadBuffer streets,proposal;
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
            d.colorAttachments[0].pixelFormat=MTLPixelFormatBGRA8Unorm;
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
        u.eye=vec(camera.eye,1);u.right=vec(camera.right*camera.tx,0);
        u.up=vec(camera.up*camera.ty,0);u.forward=vec(camera.forward,showGrid&&!mirrored?1.f:0.f);
        u.params.y=mirrored?-1:1;
        [e setVertexBytes:&u length:sizeof(u) atIndex:1];
        if(!depthOnly){
            [e setFragmentBytes:&u length:sizeof(u) atIndex:1];
            [e setRenderPipelineState:skyPS];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            [e setFragmentTexture:shadowMap atIndex:0];
        }else{
            [e setDepthBias:1.0 slopeScale:1.7 clamp:.001];
        }
        [e setDepthStencilState:test];
        [e setRenderPipelineState:(depthOnly?depthLand:landPS)];
        land.draw(e);
        [e setRenderPipelineState:(depthOnly?depthTrees:treesPS)];
        [e setVertexBuffer:treeBuffer offset:0 atIndex:2];
        for(auto g:groups){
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
        [e setRenderPipelineState:(depthOnly?depthRoad:roadPS)];
        streets.draw(e,camera,depthOnly);
        if(!depthOnly&&!mirrored){
            proposal.draw(e,camera,false);
            [e setRenderPipelineState:waterPS];
            [e setFragmentTexture:reflection atIndex:1];
            water.draw(e);
        }
        [e endEncoding];
    }
public:
    Surface surface;
    road::Editor editor;
    void rebuildStreets(){
        road::Geometry mesh(surface);mesh.streets(editor.graph);
        streets.upload(dev,mesh);
        reloadForest();
    }
    void rebuildProposal(bool visible){
        road::Geometry mesh(surface);
        if(visible)mesh.preview(editor,clamp(camera.distance*.014f,1.2f,11.f));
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
        roadPS=make(@"streetVS",@"streetFS");depthRoad=make(@"streetVS",nil);
        skyPS=make(@"skyVS",@"skyFS");waterPS=make(@"terrainVS",@"waterFS");
        MTLDepthStencilDescriptor *ds=[MTLDepthStencilDescriptor new];
        ds.depthWriteEnabled=YES;ds.depthCompareFunction=MTLCompareFunctionLess;
        test=[dev newDepthStencilStateWithDescriptor:ds];
        land.upload(dev,surface.land);pine.upload(dev,surface.pine);water.upload(dev,surface.water);
        reloadForest();
        return queue&&roadPS&&depthRoad&&test&&landPS&&treesPS&&depthLand&&depthTrees&&skyPS&&waterPS&&treeBuffer
            &&land.vertices&&land.indices&&pine.vertices&&pine.indices&&water.vertices&&water.indices;
    }
    void reloadForest(){
        groups.clear();
        road::Clearance clearance(editor.graph);
        vector<Tree> bins[256],ordered;
        for(auto t:surface.trees){
            if(clearance.covered(t.placement.x,t.placement.z))continue;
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
        if(!shadowMap||!reflection||!reflectionDepth)return false;
        clock.advance(dt);camera.approach(target,float(dt));
        V sun=clock.sun(),light=sun.y>=0?sun:sun*(-1);
        light.y=max(.12f,light.y);light=unit(light);
        auto f=camera.frame(surface,float(w)/h);
        float extent=clamp(camera.distance*1.25f,180.f,3100.f);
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
