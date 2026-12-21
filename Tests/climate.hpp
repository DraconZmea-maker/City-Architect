#pragma once
#include "../Core/Projects.hpp"
#include <cassert>
inline void winterTest(const ca::Surface &s){
    using namespace ca;
    namespace m=ca::metro;
    road::Graph g;city::District d;zone::Grid z;traffic::Simulation sim;life::Population p;trade::Industry market;
    utility::System networks;civic::Dispatch dispatch;
    money::Economy e;e.begin(money::Normal);e.progress(0);
    auto pt=[&](float x){return road::onGround(s,{x,0,300});};
    g.add(0,road::route(s,{pt(-2047),pt(-1120)},road::Line));
    e.attach(p,d);civic::World w{p,d,sim,e,market,g};
    m::Expansion x;x.attach(w);
    auto put=[&](int k,int type){
        auto &b=d.lots[k];b.key=b.frontageKey=k;b.kind=type<0?city::Condo:city::Kind(city::modelFor(type)/4);
        b.use=city::types[b.kind].use;b.phase=city::Phase::Ready;b.paid=true;b.municipal=type>=0;b.roadUID=g.edges[0].uid;b.design.project=type;
        b.width=b.depth=24;b.across={1,0,0};b.back={0,0,1};b.streetGate=pt(-2046+50*k)+V{0,0,6};
        b.center=b.streetGate+V{0,0,12};b.base=b.low=b.center.y;
        for(int i=0;i<3;i++)b.meter.need[i]=b.meter.got[i]=2;
    };

    put(1,-1);put(2,m::SnowSmall);put(5,m::Bunker);
    sim.rebuild(s,g,z,d);p.sync(sim,d);
    for(int k:{2,5}){
        life::Family h;h.id=p.families.size();h.home=1;
        auto id=p.create(h,31,false,life::Solo);auto &q=p.people[id];q.where=q.home=h.home;q.work=k;
        p.places.at(k).workers.push_back(id);p.families.push_back(h);p.settle(p.families.back(),1);
    }
    e.sync(p,d,sim);market.sync(e,sim);x.facilities(w);
    m::Climate c;c.frequency=0;c.forceSky=m::Frost;
    auto uid=g.edges[0].uid;c.streets[uid].depth=6;
    bool seen=false,returned=false;
    for(int step=0;step<1500;++step){
        c.tick(w,x,networks,dispatch);
        if(!c.fleet.empty()){
            auto &u=c.fleet.begin()->second.truck;
            if(auto *v=w.agent(u.agent))seen|=v->step==traffic::Travel;
            if(seen&&u.stage==civic::Idle){returned=true;break;}
        }
        for(int i=0;i<5;i++)sim.advance(s,.1f,{});
        ++p.minute;e.now=p.minute;
    }
    assert(seen&&returned&&c.cleared==1&&c.streets.at(uid).depth<1&&c.winterCost>0&&e.total()==e.initial);
    assert(c.capacity>0);
    c.strike(w,x,dispatch,m::Quake,d.lots.at(1).center,3);
    assert(d.lots.at(1).condition<100&&c.event.loss>0&&!dispatch.calls.empty()&&c.evacuate.count(1));
    c.event.type=-1;
    c.strike(w,x,dispatch,m::Wildfire,pt(-1550),1);c.forest(w,s,x,dispatch);
    assert(!c.scar.empty()&&c.forestCall&&dispatch.calls.at(c.forestCall).need[civic::Fight]);
    int j=g.crossing(pt(-1600));assert(j>=0&&g.edges.size()==2&&g.rule(j,0)==road::Rule::Signal);
    g.signals[g.junctionKey(j)]=false;assert(g.rule(j,0)==road::Rule::Open);
    puts("Winter | routed plow, supplies, clearance, return, shelter, quake damage and inline signal OK");
}
inline void climateTests(const ca::Surface &surface){
    using namespace ca;
    namespace m=ca::metro;
    winterTest(surface);
    m::Climate c;c.frequency=0;
    for(int i=0;i<16;++i){
        auto v=c.sample(1440,i);
        assert(v.sky==i&&v.visibility>0&&v.grip()>0&&v.grip()<=1&&v.humidity<=100);
    }
    for(int i=0;i<4;i++)assert(c.forecast(i*91*1440).season==i);
    assert(c.forecast(0).daylight<c.forecast(182*1440).daylight);
    assert(c.sample(0,m::Blizzard).grip()<c.sample(0,m::Clear).grip());
    for(int i=360;i<1440*8;i+=360)assert(fabsf(c.forecast(i).temp-c.forecast(i-1).temp)<.01f);
    road::Graph graph;graph.add(0,road::route(surface,{{-2047,0,300},{-1510,0,300}},road::Line));
    traffic::Simulation sim;city::District district;zone::Grid grid;sim.rebuild(surface,graph,grid,district);
    trade::Industry market;money::Economy e;e.begin(money::Free);e.progress(0);
    life::Population p;civic::World w{p,district,sim,e,market,graph};
    m::Expansion x;utility::System net;civic::Dispatch d;
    c.forceSky=m::Blizzard;c.tick(w,x,net,d);
    assert(c.snow>0&&x.temperature<0&&x.transit.groundAir&&sim.net.lanes[0].hazard<1);
    c.forceSky=m::Hot;p.minute+=60;c.tick(w,x,net,d);
    assert(c.snow==0&&net.thirst>1&&net.cooling>1);
    auto center=m::Climate::middle(graph.edges[0]);
    for(int i=0;i<m::Tsunami;i++){
        c.strike(w,x,d,i,center,2);assert(c.live(w.now())&&c.history.front().type==i);
        p.minute=c.event.end;c.tick(w,x,net,d);assert(!c.live(w.now()));
    }
    assert(!c.possible(m::Tsunami)&&!d.calls.empty()&&c.streets.at(graph.edges[0].uid).damaged);
    for(int i=46;i<=60;++i){auto sum=e.council.cost(500);assert(e.council.toggle(i,0,w.now()));assert(e.council.cost(500)>sum);}
    p.minute+=10;c.tick(w,x,net,d);assert(sim.adaptive&&sim.fastUnits&&sim.priorityLights);
    traffic::Junction j;j.plan.mode=2;j.queue[0]=4;j.adapt(0,false,false,false);assert(j.bias>0);
    j.plan.mode=1;j.bias=0;j.plan.green=18;assert(roadAspect(j.phaseTime(13),0)==2&&roadAspect(j.phaseTime(18),0)==1);
    j.plan.cross=16;j.plan.walkTime=8;assert(walkAspect(j.phaseTime(40)));
    puts("Climate | 16 states, forecast continuity, 4 seasons, snow, melt, utilities, signals and 11 inland hazards OK");
}
