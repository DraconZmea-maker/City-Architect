#pragma once
#include "../Core/CivicView.hpp"
#include "../Core/CivicArchive.hpp"
#include "../Core/Projects.hpp"
#include <cassert>
#include <cstdio>
inline void civicTests(const ca::Surface &surface){
    using namespace ca;
    namespace c=ca::civic;
    road::Graph g;city::District d;zone::Grid z;traffic::Simulation sim;life::Population p;trade::Industry market;
    auto roadAt=[&](float x){return road::onGround(surface,{x,0,300});};
    g.add(0,road::route(surface,{roadAt(-2047),roadAt(-1400)},road::Line));
    money::Economy e;e.begin(money::Normal);e.attach(p,d);
    auto put=[&](int k,int type){
        auto &b=d.lots[k];b.key=b.frontageKey=k;b.kind=type<0?city::Condo:city::Plant;b.use=city::types[b.kind].use;
        b.phase=city::Phase::Ready;b.paid=true;b.municipal=type>=0;b.roadUID=g.edges[0].uid;b.design.civic=type;
        b.width=b.depth=24;b.across={1,0,0};b.back={0,0,1};b.streetGate=roadAt(-2000+36*k)+V{0,0,6};
        b.center=b.streetGate+V{0,0,12};b.base=b.low=b.center.y;b.threshold=b.entrance();
        for(int i=0;i<3;i++)b.meter.need[i]=b.meter.got[i]=2;
    };
    put(1,-1);put(2,1);put(3,9);put(4,14);put(5,19);put(6,22);put(7,24);put(8,29);put(9,34);put(10,5);put(11,8);
    sim.rebuild(surface,g,z,d);p.sync(sim,d);
    for(int k=2;k<=11;k++){
        life::Family h;h.id=p.families.size();h.home=1;
        auto id=p.create(h,31,true,life::Solo);p.families.push_back(h);p.settle(p.families.back(),1);
        p.people[id].work=k;p.people[id].where=1;p.places.at(k).workers.push_back(id);
    }
    e.sync(p,d,sim);market.sync(e,sim);
    for(int g:{trade::MedicineBox,trade::MedKit,trade::Bandages})e.firms.at(11).goods.qty[g]=e.firms.at(3).goods.qty[g]=16;
    c::Dispatch dispatch;c::World w{p,d,sim,e,market,g};
    dispatch.patrol=dispatch.intensity=0;dispatch.tick(w);assert(dispatch.posts.size()==10);
    auto step=[&](){
        for(int i=0;i<5;i++)sim.advance(surface,.1f,{});
        ++p.minute;e.now=p.minute;dispatch.tick(w);
        assert(e.total()==e.initial);
    };
    auto roundTrip=[&](){
        auto s=std::make_unique<projects::State>();s->graph=g;s->population=p;s->trafficSim=sim;s->district=d;
        s->economy=e;s->industry=market;s->zones=z;s->response=dispatch;
        s->graph.programs[3].green=15;
        auto raw=projects::encode(*s);
        auto copy=projects::decode(raw.data(),raw.size());
        assert(copy&&copy->response.calls.size()==dispatch.calls.size()&&copy->economy.cash==e.cash);
        assert(copy->population.people.size()==p.people.size()&&copy->trafficSim.agents.size()==sim.agents.size());
        assert(copy->graph.programs.at(3).green==15);
        for(auto &entry:dispatch.calls)assert(copy->response.calls.count(entry.first));
        assert(!projects::decode(raw.data(),raw.size()-1));raw.back()^=4;assert(!projects::decode(raw.data(),raw.size()));
        dispatch=std::move(copy->response);sim=std::move(copy->trafficSim);
    };
    auto complete=[&](int type,life::Id person=0,int level=1){
        int before=dispatch.stats[type].completed;
        auto id=dispatch.report(w,type,1,level,person);assert(id);
        bool seen=false;
        for(int i=0;i<2400&&dispatch.calls.count(id);i++){
            step();for(auto &a:sim.agents)if((a.unit||a.person==person)&&a.step==traffic::Travel)seen=true;
            if(i==2){
                auto data=c::archive(dispatch,w);auto cash=e.cash;auto vehicles=sim.agents.size();
                assert(!c::restore(data.substr(0,data.size()/2),dispatch,w));
                assert(c::restore(data,dispatch,w));dispatch.tick(w);
                assert(cash==e.cash&&vehicles==sim.agents.size());
            }
        }
        if(!seen||dispatch.stats[type].completed==before){
            fprintf(stderr,"incomplete %d seen %d time %d\n",type,seen,p.minute);
            for(auto &t:dispatch.calls)fprintf(stderr,"type %d state %d why %d\n",t.second.type,t.second.state,t.second.why);
            for(auto &a:sim.agents)fprintf(stderr,"unit %d step %d d %.1f p %.1f goal %.1f\n",a.unit,int(a.step),a.distance,a.p.x,a.goal.d);
        }
        assert(seen&&dispatch.stats[type].completed>before);
        for(int i=0;i<140;i++)step();
    };
    e.funding(6,0);step();assert(!dispatch.posts.at(2).available);
    e.funding(6,100);step();assert(dispatch.posts.at(2).available);
    complete(c::Crime,6);assert(!p.people[6].caseID);
    complete(c::Injury,6,2);assert(p.people[6].health>=95&&!p.people[6].caseID);
    assert(e.firms.at(3).goods.qty[trade::MedicineBox]==15);
    complete(c::Sickness,6);assert(dispatch.posts.at(11).visits==1);
    // A staffed engine must carry water on its first trip, even with no mains.
    for(auto &pair:d.lots){auto &m=pair.second.meter;m.got[1]=0;m.got[2]=0;}
    auto burn=[&](int type,int severity){
        int count=dispatch.extinguished;
        auto id=dispatch.report(w,type,1,severity);assert(id);roundTrip();
        bool sprayed=false,restored=false,returned=false,sawFire=false;
        for(int i=0;i<1800;i++){
            step();
            if(dispatch.calls.count(id)){
                auto &call=dispatch.calls.at(id);
                if(call.fire>0){
                    assert(p.burning.count(1));
                    if(!sawFire&&severity==1){
                        auto &resident=p.people[1];
                        assert(resident.where==1&&p.evacuate(resident,sim));
                        assert(resident.target!=1&&resident.moving&&resident.mode==life::Walking);
                    }
                    sawFire=true;
                }
                if(call.waterUsed>0&&call.fire>0&&!restored){
                    auto data=c::archive(dispatch,w);float heat=call.fire;
                    assert(c::restore(data,dispatch,w));
                    assert(dispatch.calls.at(id).fire==heat);restored=true;
                    step();assert(dispatch.calls.at(id).fire<heat);sprayed=true;
                }
            }else{
                bool home=true;
                for(auto &item:dispatch.units)if(item.second.base==4&&item.second.stage!=c::Idle)home=false;
                if(home){returned=true;break;}
            }
        }
        assert(p.burning.empty());
        assert(sawFire&&sprayed&&returned&&restored&&dispatch.extinguished==count+1);
        auto it=find_if(dispatch.journal.begin(),dispatch.journal.end(),[&](auto &v){return v.id==id;});
        assert(it!=dispatch.journal.end()&&it->state==c::Closed&&it->fire==0&&it->out>=it->attack&&it->waterUsed>0);
        printf("Fire cycle %d: arrived +%d, out +%d, water %.2f, back +%d\n",type,it->fireArrival-it->time,it->out-it->time,it->waterUsed,p.minute-it->time);
    };
    auto &subject=d.lots.at(1);
    auto use=[&](city::Kind type){subject.kind=type;subject.use=city::types[type].use;};
    use(city::Bungalow);
    dispatch.effects=false;burn(c::HouseFire,1);dispatch.effects=true;
    for(auto &pair:d.lots){auto &m=pair.second.meter;m.got[1]=m.got[2]=2;m.pressure=12;}
    for(int i=0;i<160;i++)step();
    use(city::Factory);burn(c::FactoryFire,3);
    use(city::GlassTower);burn(c::HouseFire,2);
    use(city::Condo);
    complete(c::HouseFire);complete(c::Industrial,0,2);
    dispatch.land[1].waste=37;complete(c::Trash);assert(dispatch.posts.at(9).used>=37);
    complete(c::Death);assert(dispatch.posts.at(8).used==1);
    auto before=dispatch.stats[c::Repair].completed;
    auto uid=g.edges.front().uid;dispatch.pavement[uid]=45;
    dispatch.report(w,c::Repair,0,1,0,0,uid);
    for(int i=0;i<600&&dispatch.stats[c::Repair].completed==before;i++)step();
    assert(dispatch.pavement[uid]>95);
    for(int i=0;i<80;i++)step();
    int lane=-1;
    for(auto port:sim.net.inbound)if(!sim.net.lanes[port.track].foot)lane=port.track;
    for(int cause:{c::Crash,c::CarFire}){
        int fires=dispatch.extinguished;
        assert(lane>=0&&sim.launch({lane,0},{lane,530},traffic::Sedan));
        auto damaged=sim.agents.back().id;
        for(int i=0;i<400&&w.agent(damaged)->distance<420;i++)step();
        if(cause==c::Crash){w.agent(damaged)->disabled=true;step();assert(dispatch.stats[c::Crash].posted>0);}
        auto crash=dispatch.report(w,cause,0,1,0,damaged,uid);
        assert(dispatch.report(w,cause,0,1,0,damaged,uid)==crash);
        if(cause==c::Crash){
            roundTrip();auto &record=dispatch.calls.at(crash);
            assert(record.belongs(1)&&record.belongs(2)&&record.need[c::Tow]&&record.need[c::Law]);
        }
        assert(crash&&w.agent(damaged)->disabled);
        bool loaded=false;
        for(int i=0;i<1200&&dispatch.calls.count(crash);i++){
            step();for(auto &a:sim.agents)if(a.unit&&a.loaded)loaded=true;
        }
        if(dispatch.calls.count(crash)){
            auto &c=dispatch.calls.at(crash);
            fprintf(stderr,"tow %d status %d why %d police %d count %d tow %d\n",loaded,c.state,c.why,c.done[c::Law],c.arrived,c.assigned[c::Tow]);
            for(auto &a:sim.agents)fprintf(stderr,"u %u step %d d %.2f wait %.1f p %.1f z %.1f goal %.2f off %.2f\n",a.unit,int(a.step),a.distance,a.wait,a.p.x,a.p.z,a.goal.d,a.pullOff.x);
        }
        assert(loaded&&!w.agent(damaged)&&dispatch.stats[cause].completed);
        if(cause==c::CarFire)assert(dispatch.extinguished==fires+1);
        for(int i=0;i<180;i++)step();
    }
    d.lots.at(1).meter.fault=2;
    complete(c::UtilityFault,0,2);
    assert(!d.lots.at(1).meter.fault&&d.lots.at(1).meter.wear==95);
    for(int i=0;i<c::count;i++){
        auto b=d.lots.at(2);b.design.civic=i;city::Kit model;model.build(b,0);
        assert(b.units(false)==c::catalog[i].jobs&&model.count()>4);
    }
    // With only one engine available, queue the other fire and reuse the engine.
    auto &station=dispatch.posts.at(4);
    station.limit=0;step();
    auto first=dispatch.report(w,c::HouseFire,1,1);
    auto second=dispatch.report(w,c::HouseFire,2,1);
    int baseline=dispatch.extinguished;
    for(int t=0;t<12;t++)step();
    assert(dispatch.calls.at(first).fire>0&&dispatch.calls.at(second).fire>0);
    assert(!dispatch.calls.at(first).assigned[c::Fight]&&!dispatch.calls.at(second).assigned[c::Fight]);
    station.limit=1;
    for(int t=0;t<1200&&(dispatch.calls.count(first)||dispatch.calls.count(second));t++)step();
    assert(dispatch.extinguished==baseline+2&&!dispatch.calls.count(first)&&!dispatch.calls.count(second));
    puts("Civic | dispatch, funding, patient, custody, fire, industrial rescue, burial, waste and road repair OK");
}
