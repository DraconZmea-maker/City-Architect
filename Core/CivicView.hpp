#pragma once
#include "Civic.hpp"
namespace ca::civic {
// Multi-source travel times along directed lanes. Use live congestion and
// staffed posts; unreachable properties have no coverage score.
inline void paint(Dispatch &d,World w){
    if(d.painted==d.layer)return;
    d.painted=d.layer;
    auto &net=w.sim.net;
    int task=d.layer==1?Law:d.layer==3?Aid:d.layer==5?Fight:d.layer==7?Help:d.layer==11?Memorial:-1;
    vector<float> eta(net.lanes.size(),1.e8f);
    using Link=pair<float,int>;
    priority_queue<Link,vector<Link>,greater<Link>> open;
    auto push=[&](int i,float t){if(t<eta[i]){eta[i]=t;open.emplace(t,i);}};
    if(task>=0)for(auto &entry:d.posts){
        auto &f=entry.second;if(!f.available||!Dispatch::suitable(task,catalog[f.type].role))continue;
        for(auto door:w.p.places.at(entry.first).doors){
            auto &l=net.lanes[door.track];if(!l.foot)push(door.track,-door.d*(1+4*net.load[door.track])/l.limit);
        }
    }
    while(!open.empty()){
        auto [t,i]=open.top();open.pop();if(t>eta[i])continue;
        auto &l=net.lanes[i];
        for(int j:l.next)push(j,t+l.length()*(1+4*net.load[i])/l.limit+3);
    }
    unordered_set<Key> active,crashes;
    for(auto &entry:d.calls){active.insert(entry.second.site);if(entry.second.vehicle)crashes.insert(entry.second.road);}
    for(auto &entry:w.d.lots){
        auto &b=entry.second;Key k=entry.first;
        int n=-2;
        if(!d.layer)n=-1;
        else if(w.p.places.count(k)){
            auto &a=w.p.places.at(k);auto &v=d.land[k];
            if(task>=0){
                n=0;
                for(auto door:a.doors)if(!net.lanes[door.track].foot){
                    auto &l=net.lanes[door.track];
                    float dist=eta[door.track]+door.d*(1+4*net.load[door.track])/l.limit;
                    if(dist>=0)n=max(n,int(max(0.f,100-dist*.45f)));
                }
            }else if(d.layer==2)n=max(0,100-v.crime);
            else if(d.layer==4){
                int num=0,sum=0;
                for(auto id:a.families){auto &h=w.p.families[id];for(int j=0;j<h.count;++j){++num;sum+=w.p.people[h.members[j]].health;}}
                if(num)n=sum/num;
            }else if(d.layer==6)n=100-v.risk;
            else if(d.layer==8)n=active.count(k)?0:100;
            else if(d.layer==9&&d.pavement.count(b.roadUID))n=int(d.pavement[b.roadUID]);
            else if(d.layer==10)n=crashes.count(b.roadUID)?0:100;
            else if(d.layer==12)n=max(0,100-int(v.waste*3));
            else if(d.layer==13)n=max(0,100-3*a.sanitation);
        }
        if(b.overlay!=n){b.overlay=n;w.d.dirty.insert(b.tile());}
    }
}
inline void draw(Dispatch &d,World w,traffic::Actors &a,const CameraFrame &f){
    float t=d.animations?w.sim.time:0;
    int left=64;
    for(auto &entry:d.calls){
        auto &c=entry.second;
        if(c.type==Beat||flat(c.pos-f.eye)>530)continue;
        if(--left<0)break;
        bool site=c.site&&w.d.lots.count(c.site);
        auto p=site?w.d.lots.at(c.site).center:c.pos;
        float h=site?w.d.lots.at(c.site).height():1;
        a.face(p,{1,0,0});
        if(c.fire>0&&d.effects){
            for(int i=0;i<6;i++){
                float r=1+fmodf(t*1.5f+i*.71f,5.f);
                a.part({sinf(i*2.f)*2,h+r*.33f,cosf(i*2.f)*2},{1.6f,r,1.3f},{1,.1f+.06f*r,.02f},18,city::Crown);
                a.part({r*.85f,h+3+r*2,0},{r,r*1.4f,r},{.25f,.245f,.24f},0,city::Crown);
            }
            if(c.arrived)for(int i=0;i<12;++i){
                float s=fmodf(i*.0833f+t,1.f);
                a.face(c.pos+(p-c.pos)*s,{1,0,0});
                a.part({0,1+h*s+9*s*(1-s),0},{.26f,.26f,.26f},{.43f,.78f,.98f});
            }
        }else if(c.type==Trash){
            a.face(c.pos,{1,0,0});
            for(int i=0;i<3;i++)a.part({float(i),.55f,0},{.94f,1.f,.82f},{.14f,.34f,.23f});
        }else if(c.road){
            for(int i=-2;i<=2;++i)a.part({i*1.9f,.56f,0},{.41f,1,.41f},{1,.42f,.03f},int(t*4)%2?18:0,city::Crown);
        }else{
            a.part({0,h+3,0},{.75f,1.9f,.75f},{1,.15f,.05f},18);
            a.part({0,h+1.3f,0},{.68f,.65f,.68f},{1,.15f,.05f},18);
        }
    }
}
}
