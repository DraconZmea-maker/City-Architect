#pragma once
#import <MetalKit/MetalKit.h>
#include <unordered_map>
#include "../Core/RoadMesh.hpp"
#include "ZoneRenderer.hpp"
#include "CityRenderer.hpp"
#include "Dynamic.hpp"
#include "../Core/Earthworks.hpp"
#include "../Core/Lighting.hpp"

namespace ca {
struct FrameData {
    Mat vp,lightVP;
    F4 eye,right,up,forward,sun,light,params,weather,season;
    float quality[24];
};
static_assert(sizeof(Vertex)==36 && sizeof(Tree)==32 && sizeof(FrameData)==368);
struct BufferMesh {
    id<MTLBuffer> vertices=nil,indices=nil;
    NSUInteger count=0;
    void upload(id<MTLDevice> dev,const Mesh &mesh){
        if(mesh.indices.empty()){count=0;vertices=nil;indices=nil;return;}
        vertices=[dev newBufferWithBytes:mesh.vertices.data() length:mesh.vertices.size()*sizeof(Vertex) options:MTLResourceStorageModeShared];
        indices=[dev newBufferWithBytes:mesh.indices.data() length:mesh.indices.size()*sizeof(uint32_t) options:MTLResourceStorageModeShared];
        count=mesh.indices.size();
    }
    void draw(id<MTLRenderCommandEncoder> encoder,NSUInteger instances=1)const{
        if(!count)return;
        [encoder setVertexBuffer:vertices offset:0 atIndex:0];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:count indexType:MTLIndexTypeUInt32
                indexBuffer:indices indexBufferOffset:0 instanceCount:instances];
    }
};
struct Group {V center; NSUInteger start,count;};
struct RoadBuffer {
    id<MTLBuffer> vertices=nil,indices=nil;
    vector<road::Batch> batches;
    vector<F4> lamps;
    uint64_t ident=0;
    bool junction=false;
    void upload(id<MTLDevice> dev,road::Geometry &mesh){
        lamps=std::move(mesh.emitters);batches=std::move(mesh.batches);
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
    Dynamic mobile,portrait;
    traffic::Actors actors;
    id<MTLRenderPipelineState> motionPS,depthMotion;
    id<MTLBuffer> lightMap;
    int paintedLights=-1;
    void illumination(){
        paintedLights=networks.lightVersion;
        road::Illumination field;
        for(auto &pair:streets){
            float amount=networks.brightness(pair.second.ident);if(amount<=0)continue;
            for(auto lamp:pair.second.lamps){lamp.w/=amount;field.add(lamp);}
        }
        auto data=field.pack();
        lightMap=[dev newBufferWithBytes:data.data() length:data.size()*sizeof(F4) options:MTLResourceStorageModeShared];
    }
    unordered_map<uint64_t,RoadBuffer> streets;
    id<MTLTexture> portalMask,mineral;
    id<MTLSamplerState> materialFilter;
    int requestedMap=0;
    bool prepareMaterial(){
        int wanted=512<<clamp(textureTier,0,3);
        if(requestedMap==wanted&&mineral)return true;
        NSString *path=[NSBundle.mainBundle pathForResource:@"Mineral" ofType:@"bin"];
        NSData *bytes=path?[NSData dataWithContentsOfFile:path options:NSDataReadingMappedAlways error:nullptr]:nil;
        if(!bytes||bytes.length!=89478484)return mineral!=nil;
        for(int size=wanted;size>=512;size/=2){
            auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:size height:size mipmapped:YES];
            desc.storageMode=MTLStorageModeShared;desc.usage=MTLTextureUsageShaderRead;
            id<MTLTexture> image=[dev newTextureWithDescriptor:desc];
            if(!image)continue;
            int level=0;
            for(int n=size;n>=1;n/=2){
                auto data=static_cast<const uint8_t*>(bytes.bytes)+4*((n*n-1)/3);
                [image replaceRegion:MTLRegionMake2D(0,0,n,n) mipmapLevel:level withBytes:data bytesPerRow:n*4];
                ++level;
            }
            mineral=image;requestedMap=wanted;
            return true;
        }
        return mineral!=nil;
    }
    void bindMaterial(id<MTLRenderCommandEncoder> enc){
        [enc setFragmentTexture:mineral atIndex:3];
        [enc setFragmentSamplerState:materialFilter atIndex:0];
    }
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
        if(!reflectionDepth||reflection.width!=NSUInteger(rw)||reflection.height!=NSUInteger(rh)){
            // Keep the last complete pair if a larger drawable temporarily
            // leaves insufficient private memory for a reflection target.
            auto color=texture(rw,rh,false);auto depth=texture(rw,rh,true);
            if(color&&depth){reflection=color;reflectionDepth=depth;}
            else if(!reflection||!reflectionDepth){
                reflection=texture(1,1,false);reflectionDepth=texture(1,1,true);
            }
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
        u.up=vec(camera.up*camera.ty,(showTerrain()||industry.layer==1||utility::groundLayer(networks.layer))?growth.transparency*.01f:0.f);u.forward=vec(camera.forward,showGrid&&!mirrored?1.f:0.f);
        u.params.y=mirrored?-1:1;
        [e setVertexBytes:&u length:sizeof(u) atIndex:1];
        if(!depthOnly){
            [e setFragmentBytes:&u length:sizeof(u) atIndex:1];
            [e setRenderPipelineState:skyPS];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            [e setFragmentTexture:shadowMap atIndex:0];
            bindMaterial(e);[e setFragmentTexture:portalMask atIndex:2];
            [e setFragmentBytes:distribution.data() length:distribution.size() atIndex:4];
        }else{
            [e setDepthBias:1.0 slopeScale:1.7 clamp:.001];
        }
        [e setDepthStencilState:test];
        [e setRenderPipelineState:(depthOnly?depthLand:landPS)];
        if(!xray)land.draw(e);
        [e setRenderPipelineState:(depthOnly?depthTrees:treesPS)];
        [e setVertexBuffer:treeBuffer offset:0 atIndex:2];
        if(networks.tool<0&&!utility::networkLayer(networks.layer)&&!trafficMap&&!xray&&!placement.active&&(!zoning||depthOnly||mirrored))for(auto g:groups){
            if(road::flat(g.center-camera.eye)>1000+quality[3]*4800)continue;
            if(!depthOnly){
                V delta=g.center-camera.eye;
                float z=dot(delta,camera.forward);
                constexpr float radius=340;
                if(z < -radius || fabsf(dot(delta,camera.right))>z*camera.tx+radius*(1+camera.tx)
                    || fabsf(dot(delta,camera.up))>z*camera.ty+radius*(1+camera.ty))continue;
            }
            [e setVertexBufferOffset:g.start*sizeof(Tree) atIndex:2];
            pine.draw(e,max<NSUInteger>(1,NSUInteger(g.count*(.3f+.7f*quality[2]))));
        }
        if(!zoning){
            [e setRenderPipelineState:(depthOnly?depthCity:cityPS)];
            if(!trafficMap&&!xray&&networks.tool<0&&!utility::networkLayer(networks.layer))blocks.draw(e,camera,depthOnly,shadowExtent,this->camera.focus(surface));
            if(placement.active&&!depthOnly&&!mirrored)portrait.draw(e,blocks);
        }
        if(!mirrored){
            [e setRenderPipelineState:(depthOnly?depthMotion:motionPS)];mobile.draw(e,blocks);
        }
        [e setRenderPipelineState:(depthOnly?depthRoad:roadPS)];
        float status[4]={trafficSim.cycle(),-1.f,0,0};
        if(!depthOnly){
            [e setFragmentBuffer:lightMap offset:0 atIndex:2];
            [e setFragmentBytes:status length:sizeof(status) atIndex:3];
        }
        for(auto &item:streets){
            if(!depthOnly&&!mirrored&&superseded.count(item.first))continue;
            if((trafficMap||industry.layer==5||industry.layer==6||industry.layer==8)&&!depthOnly){
                auto &net=trafficSim.net;
                auto &b=item.second;
                status[1]=0;
                if(b.junction&&net.junctionMap.count(b.ident))status[1]=min(1.f,net.nodes[net.junctionMap.at(b.ident)].waiting/6.f);
                if(!b.junction&&net.lookup.count(b.ident)){
                    auto i=net.lookup.at(b.ident);
                    status[1]=trafficMap?(stopMap?(i<int(trafficSim.recurring.size())?trafficSim.recurring[i]:0):net.heat[i]):i<int(industry.freightHeat.size())?industry.freightHeat[i]:0;
                }
                [e setFragmentBytes:status length:sizeof(status) atIndex:3];
            }
            if(!depthOnly){
                auto &graph=trafficSim.net;
                if(item.second.junction&&graph.junctionMap.count(item.second.ident)){
                    auto &node=graph.nodes[graph.junctionMap.at(item.second.ident)];
                    status[0]=node.powered?node.phaseTime(trafficSim.time):-1;
                    [e setFragmentBytes:status length:sizeof(status) atIndex:3];
                }
                float snow=climate.streets.count(item.second.ident)?min(1.f,climate.streets.at(item.second.ident).depth*.18f):min(1.f,climate.snow*.18f);
                snow*=climate.visuals[3]*.01f;
                if(status[3]!=snow){status[3]=snow;[e setFragmentBytes:status length:sizeof(status) atIndex:3];}
                float light=networks.brightness(item.second.ident);
                if(light!=status[2]){status[2]=light;[e setFragmentBytes:status length:sizeof(status) atIndex:3];}
            }
            item.second.draw(e,camera,depthOnly);
        }
        if(!depthOnly&&!mirrored){
            proposal.draw(e,camera,false);
            [e setRenderPipelineState:waterPS];
            [e setFragmentTexture:reflection atIndex:1];
            water.draw(e);
            if(zoning||placement.active){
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
    const auto &visibleResidents()const{return actors.visiblePeople;}
    void (^snapshot)(NSData *)=nil;
    int missingBatch()const{return blocks.missing;}
    int takeMissingBatch(){int value=blocks.missing;blocks.missing=-1;return value;}
    void buildingRange(float value){blocks.range=300+5700*value;}
    void restoreBuildings(city::CityRenderer &cache){blocks.loaded=std::move(cache.loaded);}
    void resetDisplay(){
        // A saved editing layer must not hide the restored scene.
        networks.resetTool();networks.tool=-1;networks.layer=0;networks.painted=-1;
        networks.changed=true;networks.sync(editor.graph,district,trafficSim.topology);
        blocks.missing=-1;
        earth.clear();roadGrade.clear();grading=false;land.upload(dev,surface.land);water.upload(dev,surface.water);backlog=0;
        gallery=zoning=trafficMap=false;placement={};draftLine={};survey.clear();
        backlog=simulated=0;stopMap=false;terrainOverlay=growth.layer>=50?growth.layer:0;
        blocks.loaded.clear();parcels={};streets.clear();resourceDay=overlayMinute=-1;
        rebuildStreets(true);updatePortals();reloadForest();
    }
    Surface surface;
    road::Editor editor;
    zone::Grid zones;
    city::District district;
    traffic::Simulation trafficSim;
    life::Population population;
    trade::Industry industry;
    utility::System networks;
    civic::Dispatch response;
    metro::Expansion growth;
    metro::Climate climate;
    metro::Line draftLine;
    vector<V> survey;
#include "ReliefRenderer.inc"
    int overlayMinute=-1;
    const auto &visibleUnits()const{return actors.visibleUnits;}
    civic::World civicWorld(){return {population,district,trafficSim,economy,industry,editor.graph};}
    array<uint8_t,1024> distribution{};
    int terrainOverlay=0;
    bool showTerrain()const{return terrainOverlay>=50&&industry.layer!=1&&!utility::groundLayer(networks.layer);}
    int resourceDay=-1,resourceKind=-1;
    const auto &visibleFreight()const{return actors.visibleTrucks;}
    money::Economy economy;
    city::Placement placement;
    bool gallery=false,trafficMap=false,stopMap=false;
    float galleryYaw=2.62f,galleryScale=1;
    void refreshPreview(){
        city::Kit kit;
        if(gallery)kit.build(placement.sample(),0);
        else if(placement.active&&placement.pointed){
            kit.build(placement.preview,0);
            V shade=placement.valid?V{.09f,.99f,.34f}:V{1,.12f,.065f};
            for(auto &group:kit.parts)for(auto &part:group){
                V c{part.tint.x,part.tint.y,part.tint.z};part.tint=vec(c*.26f+shade*.74f,part.tint.w);
                part.base.y+=.11f;
            }
        }
        portrait.upload(kit.parts,dev);
    }
    void showroom(id<MTLCommandBuffer> cmd,MTLRenderPassDescriptor *desc,float aspect,FrameData u){
        aspect*=.73f/.58f;auto a=placement.sample();V focus{0,a.height()*.46f,0};
        float radius=max(a.height()+5,a.width*1.18f)*1.65f*galleryScale;
        V back=unit({sinf(galleryYaw),.44f,cosf(galleryYaw)});
        V right=unit(cross(back*(-1),{0,1,0}));
        CameraFrame f{focus+back*radius,right,cross(right,back*(-1)),back*(-1),aspect*.414214f,.414214f};
        u.vp=f.projection();u.eye=vec(f.eye,1);u.params.z=0;
        u.sun={.42f,.76f,.29f,1};u.light=vec(unit(V{.5f,1,-.68f}),0);
        desc.colorAttachments[0].loadAction=MTLLoadActionClear;
        desc.colorAttachments[0].clearColor=MTLClearColorMake(.072,.15,.196,1);
        auto e=[cmd renderCommandEncoderWithDescriptor:desc];
        [e setVertexBytes:&u length:sizeof(u) atIndex:1];[e setFragmentBytes:&u length:sizeof(u) atIndex:1];
        [e setFragmentTexture:shadowMap atIndex:0];[e setDepthStencilState:test];[e setRenderPipelineState:cityPS];
        double w=desc.colorAttachments[0].texture.width,h=desc.colorAttachments[0].texture.height;
        MTLViewport viewport{w*.04,h*.145,w*.73,h*.58,0,1};[e setViewport:viewport];
        bindMaterial(e);portrait.draw(e,blocks);[e endEncoding];
    }
    bool zoning=false;
    template<typename Callback> void enumerateMeshes(const road::Graph &g,Callback cache){
        vector<uint64_t> nodeKey;
        auto combine=[](uint64_t h,uint64_t v){return (h^v)*1099511628211ULL;};
        for(size_t i=0;i<g.nodes.size();i++){
            uint64_t key=1469598103934665603ULL;
            for(int id:g.nodes[i].edges)key=combine(key,g.edges[id].uid*2+(g.edges[id].from==int(i)));
            if(!g.nodes[i].edges.empty())key=combine(key,int(g.rule(int(i),g.nodes[i].edges.front())));
            nodeKey.push_back(key);
            if(g.nodes[i].edges.size()>1)cache(key,g.junctionKey(int(i)),true,[&](auto &m){m.junction(g,int(i));});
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
            cache(key,e.uid,false,[&](auto &m){m.segment(g,int(i));});
        }
    }
    void rebuildStreets(bool lightsOnly=false){
        superseded.clear();
        unordered_map<uint64_t,RoadBuffer> next;
        enumerateMeshes(editor.graph,[&](uint64_t key,uint64_t uid,bool hub,auto build){
            auto it=streets.find(key);
            if(it!=streets.end()&&!(lightsOnly&&hub)){next.emplace(key,std::move(it->second));return;}
            road::Geometry mesh(surface);build(mesh);next[key].ident=uid;next[key].junction=hub;next[key].upload(dev,mesh);
        });
        streets.swap(next);next.clear();illumination();
        if(lightsOnly){
            auto &g=editor.graph;
            for(auto &l:trafficSim.net.lanes){
                l.rule=g.rule(l.to,l.edge);
                auto &node=trafficSim.net.nodes[l.to];
                node.signal=l.rule==road::Rule::Signal;
                node.plan=g.programs.count(g.junctionKey(l.to))?g.programs.at(g.junctionKey(l.to)):road::Program{};
                node.bias=0;node.lastCycle=-1;
            }
            return;
        }
        zones.rebuild(surface,editor.graph);
        district.reconcile(surface,zones,&editor.graph);
        trafficSim.rebuild(surface,editor.graph,zones,district);
        economy.roadsChanged(editor.graph,surface);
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
                    enumerateMeshes(planned,[&](uint64_t key,uint64_t,bool,auto build){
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
    Clock clock; double simulated=0,backlog=0;
    bool showGrid=false;
    int shadows=2,mirrors=1,textureTier=1;
    array<float,24> quality{.6,.6,.7,.5,.5,.6,.6,.65,.6,.6,.5,.5,.5,.6,.7,.6,.7,.7,.7,.6,.65,.5,.5,.5};
    bool start(id<MTLDevice> device){
        dev=device;queue=[dev newCommandQueue];
        auto filter=[MTLSamplerDescriptor new];
        filter.minFilter=filter.magFilter=MTLSamplerMinMagFilterLinear;
        filter.mipFilter=MTLSamplerMipFilterLinear;filter.maxAnisotropy=4;
        filter.sAddressMode=filter.tAddressMode=MTLSamplerAddressModeRepeat;
        materialFilter=[dev newSamplerStateWithDescriptor:filter];
        library=[dev newDefaultLibrary];
        if(!library)return false;
        landPS=make(@"terrainVS",@"terrainFS");treesPS=make(@"forestVS",@"terrainFS");
        depthLand=make(@"terrainVS",nil);depthTrees=make(@"forestVS",nil);
        cityPS=make(@"cityVS",@"cityFS");depthCity=make(@"cityVS",nil);
        motionPS=make(@"motionVS",@"cityFS");depthMotion=make(@"motionVS",nil);illumination();
        parcelPS=make(@"parcelVS",@"parcelFS");
        roadPS=make(@"streetVS",@"streetFS");depthRoad=make(@"streetVS",nil);
        skyPS=make(@"skyVS",@"skyFS");waterPS=make(@"terrainVS",@"waterFS");
        MTLDepthStencilDescriptor *ds=[MTLDepthStencilDescriptor new];
        ds.depthWriteEnabled=YES;ds.depthCompareFunction=MTLCompareFunctionLess;
        test=[dev newDepthStencilStateWithDescriptor:ds];
        land.upload(dev,surface.land);pine.upload(dev,surface.pine);water.upload(dev,surface.water);
        updatePortals();reloadForest();
        return motionPS&&depthMotion&&lightMap&&cityPS&&depthCity&&blocks.start(dev)&&parcelPS&&portalMask&&queue&&roadPS&&depthRoad&&test&&landPS&&treesPS&&depthLand&&depthTrees&&skyPS&&waterPS&&treeBuffer
            &&land.vertices&&land.indices&&pine.vertices&&pine.indices&&water.vertices&&water.indices;
    }
    void reloadForest(){
        groups.clear();
        road::Clearance clearance(editor.graph,&surface);
        vector<Tree> bins[256],ordered;
        for(auto t:surface.trees){
            if(clearance.covered(t.placement.x,t.placement.z))continue;
            if(climate.scar.count(metro::Climate::forestCell({t.placement.x,0,t.placement.z})))continue;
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
        if(!prepareMaterial())return false;
        prepareTargets(w,h);
        if(district.seen!=zones.revision){
            district.reconcile(surface,zones);
            reloadForest();
        }
        if(zoning||placement.active)parcels.sync(zones,surface,dev);
        if(!shadowMap||!reflection||!reflectionDepth)return false;
        bool running=clock.running&&!gallery;
        backlog=running?min(1.,backlog+population.elapsed(dt,true)):0;
        double elapsed=floor(min(backlog,.666667)*30)/30.;
        backlog-=elapsed;simulated+=elapsed;
        district.advance(zones,float(elapsed));
        trafficSim.updatePorts(editor.graph,zones,district);
        clock.elapsed+=dt;
        clock.hour=population.solarHour(elapsed);
        if(response.follow&&response.units.count(response.follow)){
            if(auto *a=civicWorld().agent(response.units.at(response.follow).agent)){target.x=a->p.x;target.z=a->p.z;}
            else response.follow=0;
        }
        camera.approach(target,float(dt));
        auto skyClock=clock;
        if(economy.begun){
            double day=climate.now.daylight,rise=12-day*.5;
            skyClock.hour=clock.hour<rise?6*clock.hour/rise:clock.hour>24-rise?24-6*(24-clock.hour)/rise:6+12*(clock.hour-rise)/day;
        }
        V sun=skyClock.sun(),light=sun.y>=0?sun:sun*(-1);
        light.y=max(.12f,light.y);light=unit(light);
        auto f=camera.frame(surface,float(w)/h);
        // Stop each batch on a calendar boundary so hourly and daily jobs cannot be skipped.
        double remaining=elapsed;
        do{
            double batch=min(remaining,(1.-population.carry)*.5);
            if(batch>0)trafficSim.advance(surface,float(batch),f.eye);
            population.advance(trafficSim,district,batch,f.eye);
            if(economy.begun&&batch>0){
                climate.tick(civicWorld(),growth,networks,response);
                auto count=climate.scar.size();
                climate.forest(civicWorld(),surface,growth,response);
                if(count!=climate.scar.size())reloadForest();
            }
            economy.tick(population,district,trafficSim);
            industry.tick(surface,economy,population,district,trafficSim);
            networks.darkness=1-smooth(-.11f,.16f,sun.y);
            networks.tick(editor.graph,economy,population,district,trafficSim,industry);
            if(paintedLights!=networks.lightVersion)illumination();
            response.faultRate=networks.accidentRate;response.tick(civicWorld());
            if(economy.begun)growth.tick(civicWorld(),surface,networks,response,f.eye);
            remaining-=batch;
        }while(remaining>1e-8);
        clock.hour=population.solarHour();
        trafficSim.showUnits=response.visible;trafficSim.unitAnimations=response.animations;
        industry.visual(economy,district,trafficSim,population.minute);
        if(showTerrain()&&resourceDay!=population.minute/30){
            resourceDay=population.minute/30;
            for(int i=0;i<1024;i++){
                auto p=trade::Resources::center(i);float h=surface.ground(p.x,p.z);
                float dx=surface.ground(p.x+4,p.z)-surface.ground(p.x-4,p.z);
                float dz=surface.ground(p.x,p.z+4)-surface.ground(p.x,p.z-4);
                float slope=hypotf(dx,dz)/8;
                float value=terrainOverlay==50?h/400:terrainOverlay==51?slope:(h>.35f?1-slope/.30f:0);
                distribution[i]=uint8_t(1+254*clamp(value,0.f,1.f));
            }
        }
        if(industry.layer==1&&(resourceDay!=population.minute/30||resourceKind!=industry.resource)){
            resourceDay=population.minute/30;resourceKind=industry.resource;
            for(int i=0;i<1024;i++){
                auto dep=industry.resources.sample(surface,trade::Resources::center(i),resourceKind,population.day());
                distribution[i]=uint8_t(min(255,dep.remaining*255/4000));
            }
        }
        utility::paint(networks,district,distribution);
        if(networks.layer||industry.layer||economy.layer){response.layer=0;response.painted=0;}
        else if(response.layer||response.painted>0)civic::paint(response,civicWorld());
        if(!gallery){
            actors.collect(trafficSim,f,&surface);
            if(trafficMap)for(auto [key,id]:trafficSim.net.junctionMap){
                if(!trafficSim.net.nodes[id].signal)continue;
                V pos=editor.graph.nodes[id].p;
                if(dot(pos-f.eye,f.forward)<0)continue;
                float size=clamp(road::flat(pos-f.eye)*.024f,3.f,24.f);
                actors.face(pos,{1,0,0});
                V color=editor.graph.signals.count(key)?V{.12f,.95f,.37f}:V{.08f,.45f,1};
                actors.part({0,2,0},{size,1.6f,size},color,19,city::Tube);
            }
            for(auto &it:growth.land.areas){
                auto found=district.lots.find(it.first);
                if(found==district.lots.end())continue;
                auto &b=found->second;int recipe=b.production.recipe;
                if(recipe<7||recipe>10||b.phase!=city::Phase::Ready||road::flat(f.eye-b.center)>250)continue;
                float scale=min(b.width,b.depth)/24.f;
                float swing=industry.operating.count(it.first)?.32f*sinf(trafficSim.time*1.6f):0;
                V steel{.27f,.31f,.34f},yellow{.95f,.56f,.08f};
                V hinge=b.local(-2*b.width/24.f,1.55f*scale,3*b.depth/24.f);
                V forward=b.facing(),axis=road::side(forward)*(-1);
                actors.face(hinge,axis);
                float pitch=.75f+swing;
                V elbow=axis*(3.35f*scale*cosf(pitch))+V{0,3.35f*scale*sinf(pitch),0};
                actors.part({0,elbow.y*.5f,dot(elbow,axis)*.5f},{.52f*scale,.56f*scale,3.35f*scale},yellow,0,city::Block,0,-pitch);
                actors.face(hinge+elbow,axis);
                float angle=1.15f-.5f*swing;
                V tip{0,-2.23f*scale*sinf(angle),2.23f*scale*cosf(angle)};
                actors.part(tip*.5f,{.4f*scale,.36f*scale,2.23f*scale},yellow,0,city::Block,0,angle);
                actors.part(tip,{1.05f*scale,.61f*scale,.83f*scale},steel,9,city::Block,0,swing);
            }
            for(auto k:industry.operating){
                auto it=district.lots.find(k);if(it==district.lots.end())continue;
                auto &b=it->second;if(road::flat(f.eye-b.center)>350)continue;
                int r=b.production.recipe;
                if(r>=0&&r<=10){
                    float t=trafficSim.time,k=b.width/24.f;
                    V axis=b.facing();V ochre{.98f,.58f,.065f},dark{.14f,.18f,.21f};
                    actors.face(b.center+V{0,b.base-b.center.y,0},axis);
                    if(r==5){
                        actors.part({-5*k,8*k,3*k},{1*k,.74f*k,8*k},ochre,0,city::Block,0,.26f*sinf(t));
                    }else if(r>=7){
                        for(int j=0;j<4;j++)actors.part({8*k,3.3f*k,(7-fmodf(j*2.35f+t,9.4f))*k},{1.25f*k,.68f*k,.86f*k},dark,0,city::Crown);
                    }else{
                        float offset=2.2f*sinf(t*.38f);
                        actors.part({offset*k,.8f*k,-8.7f*k},{3.6f*k,1.1f*k,1.6f*k},ochre);
                        actors.part({(offset+1)*k,1.8f*k,-8.7f*k},{1.4f*k,1.3f*k,1.4f*k},dark);
                    }
                    continue;
                }
                actors.face(b.point(0,b.height()+2,0),b.back);
                actors.part({0,.35f,0},{.18f,.68f,.18f},{.35f,.4f,.45f});
                actors.part({0,.7f,0},{2.1f,.1f,.29f},{.88f,.77f,.4f},0,city::Block,trafficSim.time*2.6f);
            }
            for(auto k:networks.plants)if(district.lots.count(k)){
                auto &b=district.lots.at(k);
                if(utility::turbine(b.design.plant)&&b.meter.enabled&&b.meter.reliability>0)b.rotor=fmodf(b.rotor+float(elapsed)*(.15f+road::flat(metro::wind(b.center,population.minute))*.21f),2*pi);
            }
            utility::draw(networks,district,actors,f,surface,trafficSim.time);
            civic::draw(response,civicWorld(),actors,f,metro::wind(f.eye,population.minute));
            if(growth.layer&&overlayMinute!=population.minute/6){
                metro::paint(growth,civicWorld());overlayMinute=population.minute/6;
            }
            metro::draw(growth,civicWorld(),actors,f,surface,survey,networks.layer);
            if(economy.begun)climate.display(civicWorld(),actors,f,float(clock.elapsed),.35f+.65f*quality[5]);
            mobile.upload(actors.shapes,dev);
        }
        float extent=clamp(camera.distance*(.7f+quality[1]),180.f,3100.f);
        shadowExtent=extent;
        blocks.detail=.6f+quality[0]*.95f;
        if(!zoning)blocks.sync(district,f,dev);
        FrameData u={};copy(quality.begin(),quality.end(),u.quality);
        u.lightVP=shadowMatrix(camera.focus(surface),light,extent);
        u.light=vec(light,.55f*extent/float(shadowMap.width));
        u.sun=vec(sun,smooth(-.135f,.16f,sun.y));
        auto &meteo=climate.now;auto &v=climate.visuals;
        u.weather={meteo.cloud*v[1]*.01f,climate.wet*v[2]*.01f,min(1.f,climate.snow*.14f)*v[3]*.01f,
                   max(0.f,1-meteo.visibility*.12f)*v[4]*.01f};
        u.season={climate.phase(population.minute),meteo.windSpeed,meteo.sky==metro::Thunder?1.f:0.f,v[5]*.01f};
        u.params={float(clock.elapsed),1,float(shadows),float(mirrors)};
        id<MTLCommandBuffer> cmd=[queue commandBuffer];
        if(gallery){
            showroom(cmd,desc,float(w)/h,u);
            [cmd presentDrawable:drawable];[cmd commit];return true;
        }
        if(shadows)scene(cmd,pass(shadowMap,nil),u,f,true,false);
        if(mirrors)scene(cmd,pass(reflectionDepth,reflection),u,f.mirror(),false,true);
        scene(cmd,desc,u,f,false,false);
        if(snapshot){
            auto callback=snapshot;snapshot=nil;
            NSUInteger stride=(w*4+255)&~255;
            id<MTLBuffer> data=[dev newBufferWithLength:stride*h options:MTLResourceStorageModeShared];
            if(data){
                auto blit=[cmd blitCommandEncoder];
                [blit copyFromTexture:drawable.texture sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)
                    sourceSize:MTLSizeMake(w,h,1) toBuffer:data destinationOffset:0 destinationBytesPerRow:stride destinationBytesPerImage:stride*h];
                [blit endEncoding];
                [cmd addCompletedHandler:^(id<MTLCommandBuffer> finished){
                    if(finished.status!=MTLCommandBufferStatusCompleted)return;
                    auto space=CGColorSpaceCreateDeviceRGB();
                    auto context=CGBitmapContextCreate(data.contents,w,h,8,stride,space,kCGBitmapByteOrder32Little|kCGImageAlphaNoneSkipFirst);
                    if(context){
                        auto frame=CGBitmapContextCreateImage(context);
                        if(frame){
                            CGSize size=CGSizeMake(360,360.0*h/w);
                            UIGraphicsBeginImageContextWithOptions(size,YES,1);
                            [[UIImage imageWithCGImage:frame] drawInRect:CGRectMake(0,0,size.width,size.height)];
                            NSData *jpg=UIImageJPEGRepresentation(UIGraphicsGetImageFromCurrentImageContext(),.76);
                            UIGraphicsEndImageContext();CGImageRelease(frame);if(jpg)callback(jpg);
                        }
                        CGContextRelease(context);
                    }
                    CGColorSpaceRelease(space);
                }];
            }
        }
        [cmd presentDrawable:drawable];[cmd commit];
        return true;
    }
};
}
