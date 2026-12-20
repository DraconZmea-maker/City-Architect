#pragma once
#include "../Core/Population.hpp"
#include "../Core/Mobility.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
inline void populationTests(const ca::Surface &s){
    using namespace ca;
    using namespace ca::life;
    {
        Population cohort;Simulation streets;District buildings;
        for(int rate=1;rate<=3;rate++){
            cohort.speed=rate;int initial=cohort.minute;
            cohort.advance(streets,buildings,cohort.elapsed(1,false),{});
            assert(cohort.minute==initial);
            cohort.advance(streets,buildings,cohort.elapsed(1,true),{});
            assert(cohort.minute==initial+rate*2);
        }
        Address &a=cohort.places[1];a.capacity=12;a.apartments=4;a.jobs=2;
        Family h;h.id=1;h.home=1;h.couple=true;cohort.families.push_back(h);
        auto &family=cohort.families[1];Id mother=cohort.create(family,25,true,Married);
        Id father=cohort.create(family,28,false,Married);cohort.settle(family,1);
        // Pick a reproducible day on which this mother's birth draw succeeds.
        int d=1;while(scramble(mother*193+d*13u)%1800)++d;
        cohort.minute=1440*d;cohort.people[mother].birth=d-28*365;
        cohort.daily(mother,streets);assert(cohort.births==1&&a.occupied==3&&family.count==3);
        auto &adult=cohort.people[father];adult.birth=d-65*365-18;adult.work=1;
        a.workers.push_back(father);cohort.daily(father,streets);
        assert(!adult.work&&a.workers.empty()&&adult.age==65);
        adult.birth=d-106*365;cohort.daily(father,streets);
        assert(cohort.deaths==1&&family.count==2&&!cohort.alive(father)&&a.occupied==2);
        assert(cohort.people[mother].relation==Widowed);
    }
    zone::Grid grid;city::District district;road::Editor editor;
    traffic::Simulation sim;Population pop;
    auto &graph=editor.graph;
    auto point=[&](float x,float z){return road::onGround(s,{x-430,0,z+300});};
    V eye=point(0,0);
    auto frame=[&](double dt){
        district.advance(grid,float(dt));sim.updatePorts(graph,grid,district);
        sim.advance(s,float(dt),eye);pop.advance(sim,district,dt,eye);
    };
    auto rebuild=[&](){
        grid.rebuild(s,graph);district.reconcile(s,grid,&graph);sim.rebuild(s,graph,grid,district);
    };
    rebuild();for(int i=0;i<100;i++)frame(.1);
    assert(sim.agents.empty()&&!pop.stats.count);
    {
        road::Graph isolated;std::vector<V> v={point(-45,-45),point(45,-45),point(45,45),point(-45,45)};
        for(int i=0;i<4;i++)isolated.add(0,road::route(s,{v[i],v[(i+1)%4]},road::Line));
        Simulation closed;District island;Population residents;
        Site home;home.kind=city::Family;home.use=zone::Use::House;home.width=home.depth=16;
        home.key=1;home.roadUID=isolated.edges[0].uid;home.streetGate=point(0,-45);home.phase=city::Phase::Ready;
        island.lots.emplace(1,home);closed.rebuild(s,isolated,grid,island);
        residents.advance(closed,island,100,eye);
        assert(!residents.activeCount&&closed.agents.empty()&&residents.places.at(1).gate.track<0);
    }
    editor.kind=1;editor.tap(s,point(-180,0),3);editor.tap(s,point(180,0),3);assert(editor.commit(s));
    rebuild();for(int i=0;i<500;i++)frame(.1);
    assert(!sim.net.spaces.empty()&&sim.agents.empty()&&!pop.stats.count);
    traffic::Actors visible;Orbit orbit{-430,300,0,1.24f,226};
    visible.collect(sim,orbit.frame(s,2));for(auto &shape:visible.shapes)assert(shape.empty());
    using Use=zone::Use;
    for(auto use:{Use::Midrise,Use::Shop,Use::Office,Use::Industry}){
        grid.setUse(use);
        for(int i=0;i<int(grid.plots.size());i++){
            auto &plot=grid.plots[i];float x=plot.center.x+430;
            Use choice=x<0?Use::Midrise:x<60?Use::Shop:x<110?Use::Office:Use::Industry;
            if(choice==use&&plot.depth<4)grid.choose(i);
        }
        assert(grid.apply());
    }
    district.reconcile(s,grid);
    for(int i=0;i<450;i++)frame(.1);
    assert(pop.activeCount==0&&sim.agents.empty());
    graph.add(0,road::route(s,{{-2047,0,300},point(-180,0)},road::Line));
    rebuild();
    int queue=0,walk=0,cars=0;
    bool selected=false;
    for(int i=0;i<16800;i++){
        frame(.1);
        if(i%10==0){
            for(auto &family:pop.families)assert(family.away>=0&&family.away<=family.cars);
            queue=max(queue,sim.stats.queued);walk=max(walk,sim.stats.walking);cars=max(cars,sim.stats.moving);
            for(auto &v:sim.agents)if(v.step!=traffic::Done)assert(pop.alive(v.person)||pop.pending.count(v.person)||(v.externalTaxi&&!v.passengers&&!v.person));
            visible.collect(sim,orbit.frame(s,2));
            for(auto &item:visible.visiblePeople){
                assert(!pop.people[item.second].name().empty());
                if(!pop.alive(item.second))continue;
                assert(road::flat(pop.location(item.second,sim)-item.first)<.1f);selected=true;
            }
        }
        if(i==5000){sim.settings.people=0;sim.settings.cars=10;sim.settings.parked=0;}
    }
    pop.census(district);auto &st=pop.stats;
    printf("Population %d | families %d | employed %d | workplaces visited %d | home %d | shopping %d | dining %d | arrivals %d | car peak %d | walkers %d | queue %d | parked %d\n",
        st.count,st.families,st.workers,pop.completed[Job],pop.completed[Home],pop.completed[Groceries],pop.completed[Dining],st.in,cars,walk,queue,sim.arrivals);
    fflush(stdout);
    assert(queue>0&&sim.arrivals>0);
    assert(selected&&st.count>10&&st.families>1&&st.workers&&walk&&cars);
    assert(pop.completed[Job]&&pop.completed[Home]&&pop.completed[Groceries]+pop.completed[Dining]>0);
    assert(st.count==st.in-st.out+st.born-st.died);
    assert(st.count==st.jobless+st.workers+st.ages[0]+st.ages[1]+st.ages[2]+st.ages[5]);
    int housed=0,working=0;
    for(auto &it:pop.places){
        auto &a=it.second;housed+=a.occupied;working+=a.workers.size();
        assert(a.occupied<=a.capacity&&int(a.workers.size())<=a.jobs);
        for(Id h:a.families)assert(pop.families[h].home==it.first);
        for(Id id:a.workers)assert(pop.people[id].work==it.first);
    }
    for(auto &h:pop.families)assert(h.away>=0&&h.away<=h.cars);
    assert(housed==st.count&&working==st.workers&&!pop.history.empty());
    int before=pop.minute;frame(0);assert(pop.minute==before);
    assert(calendar(0).year==2026&&calendar(0).day==5&&ageAt(0,364)==0&&ageAt(0,365)==1);
    int previous=pop.activeCount;
    assert(editor.undo(s));rebuild();frame(.1);frame(.1);
    assert(pop.activeCount==previous&&pop.stats.count==previous&&sim.agents.empty());
    for(auto &b:district.lots)assert(!b.second.roadUID);
    vector<Key> ids;for(auto &b:district.lots)ids.push_back(b.first);
    for(auto id:ids)district.retire(grid,id);
    frame(.1);assert(!pop.activeCount&&!pop.stats.count&&pop.departed>=previous);
}
