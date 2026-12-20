#pragma once
#include "../Core/Population.hpp"
#include <cassert>
#include <cstdio>
inline void migrationTests(const ca::Surface &s){
    using namespace ca;
    auto run=[&](int rate,bool hide,bool stall){
        road::Graph g;city::District d;zone::Grid z;traffic::Simulation sim;life::Population p;
        g.add(0,road::route(s,{{-2047,0,300},{-1560,0,300}},road::Line));
        for(int k=1;k<=8;k++){
            auto &b=d.lots[k];b.key=k;b.frontageKey=k;b.kind=city::Condo;b.use=city::types[b.kind].use;
            b.phase=city::Phase::Ready;b.paid=true;b.roadUID=g.edges[0].uid;b.width=b.depth=24;
            b.streetGate=road::atDistance(g.edges[0].path,30+k*38)+V{0,0,6};b.center=b.streetGate+V{0,0,12};
        }
        sim.rebuild(s,g,z,d);sim.net.spaces.clear();p.sync(sim,d);
        p.migration=rate;p.arrivalsEnabled=false;
        if(hide){sim.settings.cars=10;sim.settings.people=sim.settings.parked=0;}
        p.advance(sim,d,1,{});assert(p.pending.empty());p.arrivalsEnabled=true;
        if(stall){
            sim.agents.resize(1200);for(auto &a:sim.agents)a.step=traffic::Parked;
            p.advance(sim,d,.5,{});assert(!p.pending.empty());p.arrivalsEnabled=false;
            p.advance(sim,d,140,{});p.census(d);
            assert(p.canceled&&p.pending.empty()&&!p.stats.reserved);
            return 0;
        }
        int first=0;
        for(int i=0;i<3200;i++){
            for(int j=0;j<5;j++)sim.advance(s,.1f,{});
            p.advance(sim,d,.5,{});
            if(i==699)first=p.arrivedFamilies;
            for(auto &v:sim.agents)if(p.pending.count(v.person)){
                assert(!v.foot&&v.externalTaxi&&v.passengers>0);
                assert(!sim.net.lanes[v.route.front()].foot);
            }
        }
        if(!rate){assert(!p.arrivedFamilies&&p.pending.empty());return 0;}
        assert(first>0&&p.arrivedFamilies>first&&p.taxiArrivals==p.arrivedFamilies);
        for(auto &entry:p.places){
            auto &a=entry.second;assert(a.occupied+a.reserved<=a.capacity&&int(a.families.size())+a.waiting<=a.apartments);
        }
        for(auto &h:p.families)assert(!h.cars);
        return p.arrivedFamilies;
    };
    run(100,true,true);
    run(0,true,false);run(50,true,false);run(100,true,false);run(200,true,false);run(500,true,false);
    int slow=run(25,false,false),fast=run(300,true,false);
    assert(fast>slow&&slow==run(25,true,false));
    printf("Migration | 3200 min by external taxi at 25 / 300 percent: %d / %d families | display independent, expiry, 3200 minutes OK\n",slow,fast);
}
