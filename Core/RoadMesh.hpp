#pragma once
#include "Roads.hpp"

namespace ca::road {
// tag = lateral coordinate, arc length, material, road type.
// section = driving half-width, median half-width, lane width, preview state.
struct PaveVertex {V p,n; F4 tag,section;};
static_assert(sizeof(PaveVertex)==56);
enum Material {Pavement,Kerb,Slab,Verge,Divider,Steel,Bulb,Hub,Pin,Guide,Paint,Concrete,Roof,RedSign,GoldSign,Red0,Amber0,Green0,Red1,Amber1,Green1};
struct Batch {size_t first,count;V center;float radius;};
struct Geometry {
    vector<F4> emitters;
    vector<PaveVertex> vertices;
    vector<uint32_t> indices;
    vector<Batch> batches;
    const Surface &s;
    int kind=0;
    float state=0,ghost=0;
    F4 profile{};
    explicit Geometry(const Surface &world):s(world){}
    void setup(int type,float preview){
        kind=type;state=preview;auto k=types[type];
        float w=k.width*.5f-k.side;
        profile={w,k.median*.5f,(2*w-k.median)/max(k.lanes,1),state};
    }
    void finish(size_t first){
        if(indices.size()==first)return;
        V lo{1e6,1e6,1e6},hi=lo*(-1);
        for(size_t i=first;i<indices.size();i++){
            V p=vertices[indices[i]].p;
            lo={min(lo.x,p.x),min(lo.y,p.y),min(lo.z,p.z)};
            hi={max(hi.x,p.x),max(hi.y,p.y),max(hi.z,p.z)};
        }
        batches.push_back({first,indices.size()-first,(lo+hi)*.5f,len(hi-lo)*.5f});
    }
    void vert(V p,V n,float x,float d,Material mat){
        if(n.y>.99f&&(mat==Pavement||mat==Hub||mat==Slab||mat==Verge||mat==Divider||mat==Paint||mat==Kerb)){
            float ground=s.ground(p.x,p.z);
            if(fabsf(p.y-ground)<.75f)
                n=unit({s.ground(p.x-1,p.z)-s.ground(p.x+1,p.z),2,s.ground(p.x,p.z-1)-s.ground(p.x,p.z+1)});
        }
        vertices.push_back({p,n,{x,d,float(mat),float(kind)},profile});
    }
    void quad(uint32_t a,uint32_t b,uint32_t c,uint32_t d){
        indices.insert(indices.end(),{a,b,c,c,b,d});
    }
    V raised(V p,float h)const{
        p.y=s.ground(p.x,p.z);
        if(state)p.y=max(p.y,0.f)+.26f;
        p.y+=.145f+h;return p;
    }
    void box(V p,V axis,float w,float h,float depth,Material mat){
        V a=axis*(w/2),b={0,h/2,0},c=side(axis)*(depth/2);
        auto face=[&](V x,V y,V z){
            uint32_t n=uint32_t(vertices.size());
            for(V v:{p+z-x-y,p+z+x-y,p+z-x+y,p+z+x+y})vert(v,unit(z),0,0,mat);
            quad(n,n+1,n+2,n+3);
        };
        for(float k:{-1.f,1.f}){face(a,b,c*k);face(a,c,b*k);face(b,c,a*k);}
    }
    void light(V p,V outward,float lateral){
        float height=kind==walk?4.2f:7.6f;
        V base=roadPoint(p,outward*lateral,.13f),up{0,1,0};
        box(base+up*(height*.5f),outward,.15f,height,.15f,Steel);
        box(base+up*.36f,outward,.32f,.72f,.32f,Steel);
        V top=base+up*height;
        emitters.push_back(vec(base-outward*1.5f,kind==walk?.041f:.009f));
        box(top-outward*.73f,outward,1.6f,.16f,.18f,Steel);
        box(top-outward*1.5f-up*.12f,outward,.97f,.20f,.51f,Bulb);
    }
    void disc(V p,float radius,Material mat,float height){
        size_t first=indices.size();
        int rings=max(1,int(ceilf(radius/1.5f)));
        constexpr int n=32;
        uint32_t center=uint32_t(vertices.size());
        vert(raised(p,height),{0,1,0},0,0,mat);
        for(int r=1;r<=rings;r++){
            uint32_t base=uint32_t(vertices.size());
            for(int i=0;i<n;i++){
                float a=i*2*pi/n;
                V d=V{cosf(a),0,sinf(a)}*(float(r)/rings);
                vert(raised(p+d*radius,height),{0,1,0},d.x,d.z,mat);
            }
            for(int i=0;i<n;i++){
                uint32_t x=base+i,y=base+(i+1)%n;
                if(r==1)indices.insert(indices.end(),{center,x,y});
                else quad(x-n,y-n,x,y);
            }
        }
        finish(first);
    }
    struct Strip {float left,right,h0,h1;Material mat;int steps;};
    void ribbon(const Path &line,float startCut=0,float endCut=0,bool guide=false,const Graph *g=nullptr,int id=-1){
        if(line.size()<2)return;
        const Profile &k=types[kind];
        float half=k.width/2,w=profile.x,m=profile.y;
        vector<Strip> strips;
        auto strip=[&](float a,float b,float l,float r,Material mat){
            strips.push_back({a,b,l,r,mat,max(1,int(ceilf(fabsf(b-a)/1.7f)))});
        };
        if(guide)strip(-.27f,.27f,0,0,Guide);
        else for(float sign:{-1.f,1.f}){
            strip(m*sign,w*sign,0,0,Pavement);
            if(m>0){
                strip(0,(m-.15f)*sign,.14f,.14f,Divider);
                strip((m-.15f)*sign,m*sign,.14f,.14f,Kerb);
                strip(m*sign,m*sign,.14f,0,Kerb);
            }
            if(kind<=3){
                strip(w*sign,w*sign,0,.16f,Kerb);
                strip(w*sign,(w+.25f)*sign,.16f,.16f,Kerb);
                strip((w+.25f)*sign,half*sign,.16f,.16f,Slab);
            }else strip(w*sign,half*sign,0,k.express?-.035f:0,Verge);
            strip(half*sign,half*sign,kind<=3?.16f:(k.express?-.035f:0),-.32f,Kerb);
        }
        Path samples{line[0]};
        for(size_t i=1;i<line.size();i++){
            V delta=line[i]-line[i-1];if(flat(delta)<.002f)continue;
            int n=max(1,int(ceilf(flat(delta)/1.7f)));
            bool grounded=fabsf(line[i].y-s.ground(line[i].x,line[i].z))<.03f&&
                          fabsf(line[i-1].y-s.ground(line[i-1].x,line[i-1].z))<.03f;
            for(int j=1;j<=n;j++){
                V point=line[i-1]+delta*(float(j)/n);
                if(grounded&&j<n)point.y=s.ground(point.x,point.z);
                samples.push_back(point);
            }
        }
        if(samples.size()<2)return;
        vector<V> axes;
        vector<float> dist(samples.size());
        for(size_t i=0;i<samples.size();i++){
            V a=unit(horizontal(samples[i]-samples[i?i-1:0]));
            V b=unit(horizontal(samples[min(i+1,samples.size()-1)]-samples[i]));
            V n=unit(side(a+b));
            axes.push_back(n*(1/max(.6f,dot(n,side(i? a:b)))));
            if(i)dist[i]=dist[i-1]+len(samples[i]-samples[i-1]);
        }
        float trimOffset=g?trim(*g,id,g->edges[id].from):0;
        for(size_t block=0;block+1<samples.size();block+=64){
            size_t first=indices.size(),last=min(block+64,samples.size()-1);
            for(auto strip: strips){
                for(size_t i=block;i<=last;i++){
                    float d=dist[i];
                    float taper=min(smooth(startCut-.01f,startCut+1.6f,d),
                                    smooth(endCut-.01f,endCut+1.6f,dist.back()-d));
                    if(startCut==0&&d<1.6f)taper=1;
                    if(endCut==0&&dist.back()-d<1.6f)taper=1;
                    if(g&&(strip.mat==Divider||(strip.mat==Kerb&&max(fabsf(strip.left),fabsf(strip.right))<=m))){
                        const Edge &edge=g->edges[id];
                        if(g->nodes[edge.from].edges.size()>1)taper=min(taper,smooth(0,1.2f,d));
                        if(g->nodes[edge.to].edges.size()>1)taper=min(taper,smooth(0,1.2f,dist.back()-d));
                    }
                    for(int j=0;j<=strip.steps;j++){
                        float t=float(j)/strip.steps;
                        float x=mix(strip.left,strip.right,t),h=mix(strip.h0,strip.h1,t);
                        V p=roadPoint(samples[i],axes[i]*x,h>0?h*taper:h);
                        V n=strip.left==strip.right?unit(axes[i])*(x>0?1.f:-1.f):V{0,1,0};
                        float station=g?g->edges[id].startStation+trimOffset+d:d;
                        vert(p,n,x,station,strip.mat);
                        if(i>block&&j){
                            uint32_t v=uint32_t(vertices.size()-1),stride=strip.steps+1;
                            quad(v-stride-1,v-1,v-stride,v);
                        }
                    }
                }
            }
            if(k.lights&&!guide){
                for(size_t i=block+1;i<=last;i++){
                    float total=dist.back();
                    int slots=max(1,int(ceilf(total/32.f)));
                    float step=total/slots;
                    int index=int(floorf(dist[i]/step+.5f))-1;
                    float d=(.5f+index)*step;
                    if(total<6||index<0||d>dist[i]||d<=dist[i-1]||d<startCut+2||total-d<endCut+2)continue;
                    V n=unit(axes[i]),p=samples[i-1]+(samples[i]-samples[i-1])*((d-dist[i-1])/(dist[i]-dist[i-1]));
                    float lateral=kind==walk?1.84f:half-.43f;
                    float sign=index%2?-1.f:1.f;
                    if(p.y<onGround(s,p).y-.2f)continue;
                    light(p,n*sign,lateral);
                    if(k.lanes>=4)light(p,n*(-sign),lateral);
                }
            }
            finish(first);
        }
        if(!guide){
            size_t first=indices.size();
            structures(samples,axes,dist,g,id);finish(first);
        }
    }
#include "Junctions.inc"
    void streets(const Graph &g){
        for(size_t j=0;j<g.nodes.size();j++)junction(g,int(j));
        for(size_t i=0;i<g.edges.size();i++)segment(g,int(i));
    }
    void preview(const Editor &e,float marker,bool guidesOnly=false){
        int type=e.mode==Remove&&e.selected>=0?e.graph.edges[e.selected].type:e.kind;
        setup(type,e.error||e.mode==Remove?-1.f:1.f);
        if(!guidesOnly)ribbon(e.draft);
        if(!guidesOnly)for(auto &link:e.links){
            setup(link.type,e.error?-1:1);
            ribbon(link.path);
        }
        if((e.mode==Curve||e.mode==Complex)&&e.points.size()>=3)ribbon(e.points,0,0,true);
        for(auto p:e.points){
            float h=max(0.f,p.y-max(0.f,onGround(s,p).y));
            disc(p,marker,Pin,.45f+h);
        }
    }
};
// Compact raster for tree exclusion. Rebuilt only after changes to the graph.
struct Clearance {
    static constexpr int N=1024;
    vector<unsigned char> cells;
    explicit Clearance(const Graph &g,const Surface *s=nullptr):cells(N*N,0){
        for(auto &e:g.edges){
            float r=types[e.type].width*.5f+3.5f;
            for(V p:e.path){
                if(s&&p.y<onGround(*s,p).y-5)continue;
                int x=int((p.x+2048)/4),z=int((p.z+2048)/4),k=int(r/4)+1;
                for(int j=max(0,z-k);j<=min(N-1,z+k);j++)
                    for(int i=max(0,x-k);i<=min(N-1,x+k);i++){
                        float dx=i*4-2046-p.x,dz=j*4-2046-p.z;
                        if(dx*dx+dz*dz<r*r)cells[j*N+i]=1;
                    }
            }
        }
    }
    bool covered(float x,float z)const{
        return cells[clamp(int((z+2048)/4),0,N-1)*N+clamp(int((x+2048)/4),0,N-1)];
    }
};
}
