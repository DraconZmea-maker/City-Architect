#pragma once
#include "Utilities.hpp"
#include "Mobility.hpp"
namespace ca::utility {
inline bool groundLayer(int n){return n>=8&&n<=11;}
inline bool networkLayer(int n){return n==2||n==4||n==6||(n>=13&&n<=17);}
inline void paint(System &u,District &d,array<uint8_t,1024> &map){
    if(!u.layer||u.painted==u.layer)return;
    u.painted=u.layer;
    if(groundLayer(u.layer)){
        for(int i=0;i<1024;i++){
            auto &v=u.terrain[i];
            float x=u.layer==8?v.air:u.layer==9?v.soil:u.layer==10?v.river:v.aquifer/5400;
            map[i]=uint8_t(clamp(x*255.f,0.f,255.f));
        }
    }
    for(auto &entry:d.lots){
        auto &b=entry.second;auto &m=b.meter;
        int n=-1;
        if(u.layer==1||u.layer==3||u.layer==5){
            int c=(u.layer-1)/2;float r=m.ratio(c);
            n=m.need[c]<.00001f?-2:r<.001f?0:r<.5f?24:r<.999f?49:100;
        }
        if(u.layer==7)n=m.got[1]>0?int(m.quality*100):-2;
        if(u.layer==12)n=b.design.plant>=0?int(m.wear):-2;
        if(n!=b.overlay){b.overlay=n;d.dirty.insert(b.tile());}
    }
}
inline void draw(System &u,District &d,traffic::Actors &a,const CameraFrame &f,const Surface &s,float time){
    auto near=[&](V v,float radius=0.f){
        V delta=v-f.eye;float z=dot(delta,f.forward);
        return z> -radius&&z<1700+radius&&fabsf(dot(f.right,delta))<z*f.tx+2*radius+35&&fabsf(dot(f.up,delta))<z*f.ty+2*radius+35;
    };
    bool underground=u.tool>=0||networkLayer(u.layer);
    V palette[]={{1,.84f,.12f},{.16f,.66f,1},{.65f,.34f,.13f},{1,.96f,.45f}};
    auto segment=[&](V x,V y,float width,V color,int mat){
        V axis=y-x;float l=road::len(axis);
        if(l<.01f)return;
        V right=unit(road::side(axis)),up=unit(cross(axis,right))*(-1.f);
        a.shapes[city::Block].push_back({vec((x+y)*.5f-up*width*.5f,1),vec(right*width,0),vec(up*width,0),vec(axis,0),vec(color,float(mat))});
    };
    auto line=[&](V x,V y,int c,bool overhead,V tint,bool highlight,float depth=0){
        float dist=road::flat(y-x);
        if(!near((x+y)*.5f,dist*.5f))return;
        int n=max(1,int(ceilf(dist/(overhead?36.f:9.f))));
        V prev{};
        for(int j=0;j<=n;j++){
            V v=x+(y-x)*(float(j)/n);
            v=road::onGround(s,v);
            V axis=unit(road::horizontal(y-x));a.face(v,axis);
            if(overhead&&!underground){
                float height=c==3?12:6;
                a.part({0,height*.5f,0},{.35f,height,.35f},{.32f,.36f,.42f},9);
                a.part({0,height-.32f,0},{4,.27f,.32f},{.55f,.6f,.68f},9);
                v.y+=height;
            }else{
                // Common node coordinates keep branches joined even on bends.
                v.y-=depth>0?depth:float(1+c%3);
                if(j==0||j==n){
                    a.face(v,axis);a.part({0,0,0},{1.6f,.8f,1.6f},tint,19,city::Tube);
                }
            }
            if(j){
                if(overhead&&!underground){
                    for(float k:{-1.6f,1.6f}){
                        V start=prev+road::side(axis)*k,end=v+road::side(axis)*k,last=start;
                        for(int h=1;h<=5;h++){
                            float t=h*.2f;V sag=start+(end-start)*t-V{0,3*t*(1-t),0};
                            segment(last,sag,.09f,{.16f,.19f,.23f},0);last=sag;
                        }
                    }
                }else segment(prev,v,highlight?1.55f:.86f,tint,19);
            }
            prev=v;
        }
    };
    for(auto &edge:u.net.arcs){
        if(edge.run>=int(u.runs.size()))continue;
        int c=edge.channel;
        bool overhead=edge.run>=0&&lines[u.runs[edge.run].type].depth<0;
        if(!underground&&!overhead)continue;
        if(u.tool>=0&&u.tool<LineCount&&lines[u.tool].channel!=c)continue;
        if(!underground&&edge.station)continue;
        if(underground&&u.tool<0&&u.layer>=14)continue;
        if(underground&&u.tool<0&&u.layer!=13&&c%3!=u.layer/2-1)continue;
        V tint=edge.load()>.95f?V{1,.05f,.04f}:palette[c]*(edge.use>0?1.f:.64f);
        bool selected=edge.run>=0&&u.selection==edge.run;
        V start=u.net.nodes[edge.a].p,end=u.net.nodes[edge.b].p;
        float depth=edge.run>=0?lines[u.runs[edge.run].type].depth+4*u.runs[edge.run].depth:float(1+c%3);
        line(start,end,c,overhead,selected?V{1,.05f,.04f}:tint,selected,depth);
        if(underground&&fabsf(edge.flow)>.0001f&&road::flat(end-start)>7){
            V mid=(start+end)*.5f;
            if(!near(mid,4))continue;
            V dir=unit(road::horizontal(end-start))*(edge.flow>0?1.f:-1.f);

            mid.y=s.ground(mid.x,mid.z)-(depth>0?depth:float(c%3+1))+.5f;
            for(float sign:{-1.f,1.f})segment(mid+dir*2,mid-dir+road::side(dir)*sign*1.6f,.37f,{1,1,1},19);
        }
    }
    if(underground){
        for(size_t j=0;j<u.inspection.size();j++){
            auto at=[&](size_t i){V p=u.net.nodes[u.inspection[i]].p;p.y=s.ground(p.x,p.z)+4;return p;};
            V p=at(j);
            if(j)segment(at(j-1),p,.9f,{.4f,1,.76f},19);
            if(!j||j+1==u.inspection.size()){
                a.face(p,{1,0,0});a.part({0,0,0},{3,6,3},j?V{1,1,1}:V{.4f,1,.76f},19,city::Tube);
            }
        }
        if(u.tool==High||u.tool==HighCable||u.layer==2)for(float side:{-2047.f,2047.f})for(int i=-7;i<=7;i++)for(int axis:{0,1}){
            V p=axis?V{side,0,256.f*i}:V{256.f*i,0,side};
            if(!near(p,30))continue;
            p.y=max(0.f,s.ground(p.x,p.z));a.face(p,{1,0,0});
            a.part({0,2,0},{3,20,3},{1,.82f,.12f},19,city::Tube);
        }
    }
    if(u.tool>=0&&u.start){
        a.face(*u.start,{1,0,0});a.part({0,2,0},{2,4,2},{.3f,1,.62f},19,city::Tube);
        if(u.end&&u.tool<LineCount)line(*u.start,*u.end,lines[u.tool].channel,false,{.3f,1,.62f},true,lines[u.tool].depth+4*u.depth);
    }
    if(underground){
        if(u.tool>=0||u.layer<=13)for(auto &entry:u.net.ports){
            if(!d.lots.count(entry.first))continue;
            auto &site=d.lots.at(entry.first);
            if(!near(site.center,25)||road::flat(site.center-f.eye)>500)continue;
            int c=u.tool>=0&&u.tool<LineCount?lines[u.tool].channel:u.layer==4?1:u.layer==6?2:0;
            int n=entry.second.point[c];if(n<0)continue;
            auto &node=u.net.nodes[n];V p=node.p;
            p.y=s.ground(p.x,p.z)+1;
            a.face(site.center,site.back);
            for(float side:{-1.f,1.f}){
                a.part({side*site.width*.5f,.32f,0},{.22f,.13f,site.depth},{.7f,.85f,.88f},19);
                a.part({0,.32f,side*site.depth*.5f},{site.width,.13f,.22f},{.7f,.85f,.88f},19);
            }
            a.face(p,site.back);
            a.part({0,0,0},{2.5f,2,2.5f},node.arcs.empty()?V{1,.14f,.06f}:palette[c],19,city::Tube);
        }
        return;
    }
    for(Key k:u.plants){
        if(!d.lots.count(k))continue;
        auto &b=d.lots.at(k);auto &m=b.meter;int t=b.design.plant;
        if(t<0||!near(b.center,25))continue;
        a.face(b.center,b.facing());
        if(turbine(t)){
            float reach=hub(t)*.225f;
            a.face(b.point(0,0,1.5f),unit(metro::wind(b.center,u.stats.minute)));
            for(int j=0;j<3;j++){
                float angle=j*2*pi/3+b.rotor;
                a.part({reach*sinf(angle),hub(t)+reach*cosf(angle),-.6f},{.52f,2*reach,.18f},{.94f,.95f,.97f},0,city::Block,pi*.5f,angle);
            }
        }
        if(m.rate<=0)continue;
        a.part({8,2,-4.45f},{1.1f,.41f,.14f},{1,.74f,.25f},17);
        if(t<=Nuclear||t==Biomass){
            for(int i=0;i<4;i++){
                float h=fmodf(time*2+i*2,8.f),r=1.1f+.15f*h;
                V drift=metro::wind(b.center,u.stats.minute)*(.065f*h);
                a.part({(t==Nuclear?5.8f:3.6f)+dot(drift,a.right),(t==Nuclear?15:17+t%4)+h,(t==Nuclear?3.f:7.f)+dot(drift,a.front)},{r,r*.8f,r},
                    t==Nuclear?V{.84f,.89f,.91f}:V{.42f,.44f,.47f},0,city::Tube);
            }
        }else if(raw(t)){
            V q=waterPoint(b.center,s);q.y=.15f;
            a.face(q,{1,0,0});float r=min(15.f,1+sqrtf(m.rate));
            a.part({0,0,0},{r,.15f,r},{.39f,.31f,.14f},0,city::Tube);
        }else if(group(t)&&!bore(t)&&t!=Tower&&t!=Tank){
            a.part({4,2.25f+t%3,3},{4,.15f,.23f},{.91f,.93f,.96f},0,city::Block,time);
        }
    }
    for(Key k:u.alerts){
        if(!d.lots.count(k))continue;
        auto &b=d.lots.at(k);
        if(!near(b.center,25)||road::flat(f.eye-b.center)>340)continue;
        a.face(b.center,b.back);
        float h=max(b.height()+3,b.design.plant>=0?24.f:0.f);
        a.part({0,h,0},{.76f,2.4f,.76f},{1,.35f,.05f},19);
        a.part({0,h-2,0},{.8f,.8f,.8f},{1,.35f,.05f},19);
    }
}
}
