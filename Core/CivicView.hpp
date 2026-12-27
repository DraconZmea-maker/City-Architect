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
    unordered_set<Key> active,crashes,fires;
    for(auto &entry:d.calls){active.insert(entry.second.site);if(entry.second.fire>0)fires.insert(entry.second.site);if(entry.second.vehicle)crashes.insert(entry.second.road);}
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
            else if(d.layer==14)n=d.pressure(w,k)?100:0;
            else if(d.layer==15)n=fires.count(k)?0:100;
            else if(d.layer==13)n=max(0,100-3*a.sanitation);
        }
        if(b.overlay!=n){b.overlay=n;w.d.dirty.insert(b.tile());}
    }
}
inline void draw(Dispatch &d,World w,traffic::Actors &a,const CameraFrame &f,V breeze={}){
    if(d.focus&&d.calls.count(d.focus)){
        auto p=d.calls.at(d.focus).pos;a.face(p,{1,0,0});
        for(int i=0;i<20;i++)a.part({8*cosf(i*pi/10),1,8*sinf(i*pi/10)},{1.4f,.55f,1.4f},{1,.64f,.08f});
    }
    if(d.unitLayer||d.follow)for(auto &v:w.sim.agents)if(v.unit&&d.units.count(v.unit)&&v.step!=traffic::Done){
        auto &u=d.units.at(v.unit);
        if(d.follow!=v.unit&&d.unitLayer!=6&&d.unitLayer!=Dispatch::group(d.duty(u)))continue;
        if(flat(v.p-f.eye)<850){a.face(v.p,{1,0,0});a.part({0,6,0},{2,4,2},v.urgent?V{1,.22f,.13f}:V{.1f,.9f,.8f});}
        if(d.follow==v.unit&&!v.standby){
            int dots=0;
            for(size_t j=v.hop;j<v.route.size()&&dots<180;++j){
                auto &lane=w.sim.net.lanes[v.route[j]];
                float end=j+1<v.route.size()?lane.length():v.step==traffic::Leaving?v.onward.d:v.goal.d;
                for(float t=j==v.hop?v.distance:0;t<end&&dots<180;t+=6,++dots){
                    a.face(lane.pos(t),{1,0,0});a.part({0,.42f,0},{1,.4f,1},{.05f,.85f,.95f});
                }
            }
        }
    }
    float t=d.animations?w.sim.time:0;
    // Animate crews only after physical arrival. Departure removes the crew.
    if(d.animations)for(auto &entry:d.units){
        auto &u=entry.second;
        if(u.stage!=Working||!d.calls.count(u.call)||u.task==Fight)continue;
        auto &call=d.calls.at(u.call);
        if(!call.live()||flat(call.pos-f.eye)>235)continue;
        auto vehicle=w.agent(u.agent);if(!vehicle)continue;
        V dir=unit(road::horizontal(call.pos-vehicle->p));
        if(flat(dir)<.5f)dir=vehicle->heading;
        float remaining=max(0.f,u.due-w.now()-float(w.p.carry));
        float progress=1-smooth(0,2,remaining);
        V tint=u.task==Law?V{.08f,.18f,.35f}:u.task==Aid?V{.9f,.93f,.99f}:V{1,.43f,.08f};
        V position=vehicle->p+(call.pos-vehicle->p)*(.25f+.42f*progress);
        position=position+road::side(dir)*(u.task==Law?-1.5f:1.5f);
        a.face(position,dir);
        float work=sinf(t*3+u.id);
        a.part({0,.41f,0},{.39f,.82f,.29f},{.1f,.16f,.24f});
        a.part({0,1.16f,0},{.52f,.68f,.32f},tint);
        a.part({0,1.59f,0},{.34f,.31f,.34f},{.76f,.52f,.39f},0,city::Tube);
        a.part({0,1.78f,0},{.39f,.14f,.41f},tint,0,city::Tube);
        for(float side:{-1.f,1.f})
            a.part({side*.31f,1.15f+.08f*work,.21f},{.14f,.18f,.59f},tint,0,city::Block,0,.4f+.32f*work);
        if(u.task==Aid){
            a.part({0,.46f,1.04f},{.72f,.15f,1.92f},{.97f,.92f,.76f});
            a.part({.56f,.22f,.61f},{.41f,.42f,.5f},{.85f,.06f,.06f});
        }else if(u.task==Law)a.part({.32f,1.31f+.12f*work,.53f},{.11f,.48f,.11f},{1,.21f,.07f},18);
        else if(u.task==Tow&&u.model!=31){
            a.face(vehicle->p,vehicle->heading);
            float drop=1-progress;
            a.part({0,1.12f-.4f*drop,-3.6f},{1.99f,.13f,3.1f},{.38f,.44f,.49f},9,city::Block,0,-.37f*drop);
        }
    }
    int left=64;
    if(d.effects)for(auto &c:d.journal){
        if(w.now()-c.end>20)break;
        if(c.out<0||w.now()-c.out>=16||flat(c.pos-f.eye)>530)continue;
        float r=.25f*(16-w.now()+c.out);
        float h=w.d.lots.count(c.site)?w.d.lots.at(c.site).height():1;
        a.face(c.pos,{1,0,0});a.part({1,h+6+.4f*(w.now()-c.out),0},{r,r*1.6f,r},{.45f,.46f,.48f},0,city::Crown);
    }
    if(d.layer==14)for(auto &it:w.d.lots){
        auto k=it.first;int type=d.hydrant(w,k);
        if(!type||flat(it.second.streetGate-f.eye)>320)continue;
        a.face(it.second.streetGate+it.second.across*2,it.second.back);
        V color=d.pressure(w,k)?V{.09f,.89f,.45f}:V{1,.2f,.09f};
        a.part({0,.34f,0},{.52f,type==2?.09f:.73f,.52f},color,0,city::Tube);
        if(type==1)a.part({0,.56f,0},{.8f,.17f,.19f},{.92f,.9f,.83f});
    }
    for(auto &entry:d.calls){
        auto &c=entry.second;
        if(!c.live()||c.type==Beat||flat(c.pos-f.eye)>530)continue;
        if(!c.vehicle&&c.fire<=0&&--left<0)continue;
        bool site=c.site&&w.d.lots.count(c.site);
        auto p=site?w.d.lots.at(c.site).center:c.pos;
        float h=site?w.d.lots.at(c.site).height():1;
        a.face(p,{1,0,0});
        if(c.fire>0&&d.effects){
            float scale=clamp(sqrtf(c.fire/55.f),.13f,1.7f);
            for(int i=0;i<6;i++){
                float r=scale*(1+fmodf(t*1.5f+i*.71f,5.f));
                a.part({sinf(i*2.f)*2,h+r*.33f,cosf(i*2.f)*2},{1.6f,r,1.3f},{1,.1f+.06f*r,.02f},18,city::Crown);
                float age=fmodf(t*.25f+i/6.f,1.f);
                float radius=scale*(2+5*age)*min(1.f,(1-age)*5);
                a.part({breeze.z*age*age,h+3+age*17,breeze.x*age*age},{radius,radius*1.4f,radius},{.23f+.21f*age,.225f+.21f*age,.22f+.21f*age},0,city::Crown);
            }
            for(auto &item:d.units){
                auto &u=item.second;if(u.call!=c.id||u.task!=Fight||u.stage!=Working)continue;
                auto vehicle=w.agent(u.agent);if(!vehicle||(!u.water&&!d.pressure(w,c.site)))continue;
                V from=vehicle->p,dir=unit(road::horizontal(p-from));a.face(from,dir);
                float reach=smooth(-2.f,0.f,w.now()+float(w.p.carry)-u.due);
                a.part({0,.22f,1.35f*reach},{.12f,.1f,2.7f*reach},{.95f,.76f,.19f});
                a.part({0,.89f,2.7f*reach},{.53f,1.36f,.42f},{.15f,.21f,.31f});
                a.part({0,1.66f,2.7f*reach},{.51f,.35f,.48f},{1,.82f,.16f},0,city::Crown);
                if(u.model==10||u.model==25){
                    float size=min(30.f,h)*clamp((w.now()+float(w.p.carry)-u.due+1)/6.f,.01f,1.f);
                    for(float dx:{-.38f,.38f})a.part({dx,3+size*.43f,size*.25f},{.15f,.19f,size},{.87f,.88f,.92f},0,city::Block,0,-1.05f);
                }
                if(site&&d.pressure(w,c.site)){
                    V tap=w.d.lots.at(c.site).streetGate+w.d.lots.at(c.site).across*2;
                    V hose=tap-from;
                    if(flat(hose)>.2f&&flat(hose)<60&&reach>.05f){
                        a.face(from+hose*(.5f*reach),unit(hose));
                        a.part({0,.15f,0},{.105f,.105f,road::len(hose)*reach},{.98f,.61f,.11f});
                    }
                }
                if(w.now()<u.due||c.waterUsed<=0)continue;
                bool foam=u.model==26||u.model==27;
                from=from+dir*(2.7f*reach);
                for(int i=0;i<18;++i){
                    float s=fmodf(i/18.f+t,1.f);
                    a.face(from+(p-from)*s,dir);
                    a.part({0,1.3f+h*s+9*s*(1-s),0},{.15f+.23f*s,.15f+.2f*s,.38f},foam?V{.94f,.98f,1}:V{.43f,.78f,.98f});
                }
            }
        }else if(c.out>=0&&!c.road)continue;
        else if(c.type==Trash){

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
