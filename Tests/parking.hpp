#pragma once
#include "../Core/ExpansionArchive.hpp"
#include <cassert>
inline void parkedCarTests(const ca::Surface &s){
    using namespace ca;
    road::Graph g;city::District d;zone::Grid grid;traffic::Simulation sim;life::Population p;
    trade::Industry industry;money::Economy e;e.begin(money::Normal);e.attach(p,d);
    civic::World world{p,d,sim,e,industry,g};metro::Expansion x;
    g.add(0,road::route(s,{{-2047,0,300},{-1180,0,300}},road::Line));
    for(int key=1;key<=2;key++){
        auto &b=d.lots[key];b.key=b.frontageKey=key;b.kind=key==1?city::Condo:city::Business;
        b.phase=city::Phase::Ready;b.paid=true;b.use=city::types[b.kind].use;
        b.roadUID=g.edges.front().uid;b.across={1,0,0};b.back={0,0,1};b.width=b.depth=24;
        b.streetGate=road::atDistance(g.edges.front().path,150+320*(key-1))+V{0,0,6};
        b.center=b.streetGate+V{0,0,12};b.base=b.low=b.center.y;
    }
    sim.rebuild(s,g,grid,d);p.sync(sim,d);
    life::Family family;family.home=family.id=family.cars=1;
    auto owner=p.create(family,30,false,life::Solo);p.families.push_back(family);p.settle(p.families.back(),1);
    auto &person=p.people.at(owner);person.work=2;person.where=person.home=1;person.preferred=life::Car;
    auto &home=p.places.at(1);p.places.at(2).workers.push_back(owner);
    auto j=p.toBay(sim,home.carGate,home);
    assert(j&&sim.launch(j.from,j.to,traffic::Sedan,0,owner,&j.path));
    auto id=sim.agents.back().id;sim.agents.back().family=1;
    auto ride=[&](int site){
        for(int i=0;i<2000;i++){
            sim.advance(s,.1f,{});
            auto events=std::move(sim.events);sim.events.clear();
            for(auto ev:events)p.finish(ev.person,ev.success,ev.space,sim);
            if(!person.moving&&sim.agents.size()==1&&sim.agents.front().step==traffic::Parked)break;
        }
        assert(sim.agents.size()==1);auto &v=sim.agents.front();
        assert(v.id==id&&v.family==1&&v.step==traffic::Parked&&v.goal.space>=0);
        assert(sim.net.spaces[v.goal.space].owner==id&&v.goal.site==uint64_t(site));
        assert(!person.moving&&person.where==uint64_t(site));
        int count=0;for(auto &bay:sim.net.spaces)count+=bay.owner==id;
        assert(count==1);sim.cancel(owner);assert(v.step==traffic::Parked);
    };
    ride(1);
    assert(p.start(person,2,life::Job,sim,{}));ride(2);
    assert(p.start(person,1,life::Home,sim,{}));ride(1);
    sim.rebuild(s,g,grid,d);ride(1);
    auto data=metro::save(x,world);assert(!data.empty());
    auto slot=sim.agents.front().goal.space;sim.net.spaces[slot].owner=0;sim.agents.clear();
    assert(!metro::restore(x,world,data.substr(0,data.size()-5))&&sim.agents.empty());
    assert(metro::restore(x,world,data)&&sim.agents.size()==1);
    assert(metro::restore(x,world,data)&&sim.agents.size()==1);
    assert(sim.agents.front().id==id&&sim.net.spaces[slot].owner==id);
    puts("Parking | home - office - home, identity, exclusive bay, road rebuild, atomic restore OK");
}
