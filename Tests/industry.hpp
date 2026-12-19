#pragma once
#include "../Core/TradeSnapshot.hpp"
#include "../Core/Mobility.hpp"
#include <cassert>
#include <cstdio>
inline void industryTests(const ca::Surface &s){
    using namespace ca;
    namespace t=trade;
    t::Resources geology;
    for(int i=0;i<8;i++){
        int present=0;
        for(int j=0;j<1024;j++)present+=geology.sample(s,t::Resources::center(j),i,0).remaining>0;
        assert(present>0&&present<1024);
    }
    for(auto &r:t::recipes)assert(r.minutes>0&&r.product<t::Count&&r.a<t::Count&&r.b<t::Count);
    t::Stock test;assert(test.hold(t::Ore,120)&&!test.hold(t::Ore,1)&&!test.consume(t::Ore,1));
    life::Population p;city::District d;traffic::Simulation sim;zone::Grid z;money::Economy e;t::Industry market;
    e.begin(money::Normal);e.attach(p,d);
    road::Graph g;
    auto roadAt=[&](float x){return road::onGround(s,{x,0,300});};
    g.add(0,road::route(s,{roadAt(-640),roadAt(-220)},road::Line));
    auto put=[&](int id,float x,city::Kind kind,int recipe){
        auto &b=d.lots[id];b.key=b.frontageKey=id;b.kind=kind;b.use=city::types[kind].use;
        b.roadUID=g.edges[0].uid;b.streetGate=roadAt(x)+V{0,0,6};b.width=b.depth=24;
        b.center=b.streetGate+V{0,0,12};b.across={1,0,0};b.back={0,0,1};b.base=b.low=b.center.y;
        b.threshold=b.entrance();b.phase=city::Phase::Ready;b.production.recipe=recipe;b.paid=true;b.level=2;
    };
    put(1,-510,city::Condo,-1);put(2,-451,city::Factory,11);put(3,-399,city::Plant,25);
    put(4,-340,city::Mall,-1);put(5,-300,city::Plant,5);
    auto refresh=[&](){
        z.rebuild(s,g);d.reconcile(s,z,&g);sim.rebuild(s,g,z,d);p.sync(sim,d);e.sync(p,d,sim);market.sync(e,sim);
    };
    refresh();assert(sim.net.inbound.empty()&&market.docks.size()==4);
    life::Family h;h.id=1;h.home=1;
    auto person=p.create(h,31,true,life::Solo);p.families.push_back(h);p.settle(p.families[1],1);
    p.people[person].work=2;p.places.at(2).workers.push_back(person);
    e.wallets(p);auto cash=e.firms.at(2).cash;
    e.firms.at(2).goods.qty[t::Logs]=8;
    assert(g.join(road::walk,road::route(s,{roadAt(-505),road::onGround(s,{-505,0,235})},road::Line),s));
    refresh();
    assert(!sim.net.spurs.empty()&&d.lots.at(1).level==2&&p.places.at(1).occupied==1&&p.people[person].work==2);
    assert(p.places.at(2).workers.size()==1&&e.firms.at(2).cash==cash&&e.firms.at(2).goods.qty[t::Logs]==8);
    for(auto &l:sim.net.lanes)if(!l.foot)for(int next:l.next)assert(!sim.net.lanes[next].foot);
    road::Editor edit;edit.draft={roadAt(-510),road::onGround(s,{-510,0,360})};
    assert(edit.draft.size()&&d.conflicts(edit).size()==1&&d.lots.count(1));
    assert(!market.request(4,t::Bread,8,e,p,sim));
    g.add(0,road::route(s,{roadAt(-2047),roadAt(-640)},road::Line));refresh();
    for(int mode=1;mode<=3;mode++){
        put(6,-563,city::Plant,-1);
        auto &b=d.lots.at(6);b.design.parking=mode;
        city::Kit mesh;mesh.build(b,0);assert(mesh.count()>8&&b.bays()==7);
        ++z.revision;refresh();
        auto &a=p.places.at(6);int n=0;
        for(auto &bay:sim.net.spaces)if(bay.parking==mode){
            ++n;bay.owner=1234;
            assert(!sim.launch(a.gate,bay.entry,traffic::Compact));
            bay.owner=0;
        }
        assert(n==7);
        life::Journey trip;
        for(auto &bay:sim.net.spaces)if(bay.parking==mode){
            auto plan=p.routes.plan(sim.net,a.gate,bay.entry);
            if(plan)trip=std::move(plan);
        }
        assert(trip&&sim.net.spaces[trip.to.space].parking==mode);
        assert(sim.launch(a.gate,trip.to,traffic::Compact,0,person,&trip.path));
        assert(!sim.launch(a.gate,trip.to,traffic::Compact,0,person,&trip.path));
        for(int i=0;i<2200&&sim.events.empty();i++)sim.advance(s,.1f,b.center);
        assert(!sim.events.empty()&&sim.agents.front().step==traffic::Parked);
        sim.events.clear();
        auto &v=sim.agents.front();auto parked=v.goal;auto &lane=sim.net.lanes.at(parked.track);
        assert(sim.depart(v,parked,{parked.track,lane.length()},{parked.track}));
        bool backward=false,forward=false;
        for(int i=0;i<1000&&v.step!=traffic::Travel;i++){
            V pos=v.p;sim.step(s,.05f,b.center);
            V moved=road::horizontal(v.p-pos);if(road::flat(moved)<.001f)continue;
            float alignment=dot(unit(moved),v.heading);assert(fabsf(alignment)>.97f);
            backward|=alignment<0;forward|=alignment>0;
        }
        assert(backward&&forward&&v.step==traffic::Travel);
        sim.cancel(person);sim.step(s,.1f,b.center);
    }
    auto &mill=e.firms.at(2).goods;
    market.produce(s,2,e,p,d);assert(mill.qty[t::Logs]==4&&mill.qty[t::Board]==12);
    auto &oil=e.firms.at(5).goods;auto q=d.lots.at(5).center;
    auto index=t::Resources::index(q,t::Crude);market.resources.changed[index]={80,3,0};
    p.places.at(5).workers={person};market.produce(s,5,e,p,d);assert(oil.qty[t::Oil]==3);
    p.minute+=60;market.produce(s,5,e,p,d);assert(oil.state==t::NoLand);
    auto &plant=e.firms.at(3).goods;p.places.at(3).workers={person};
    market.produce(s,3,e,p,d);assert(plant.state==t::NoInput);
    auto run=[&](){
        assert(market.orders.size()==1);auto job=market.orders.begin()->second;
        bool moving=false;
        for(int i=0;i<1400&&!market.orders.empty();i++){
            for(int j=0;j<5;j++)sim.advance(s,.1f,q);
            ++p.minute;market.progress(e,p,d,sim);
            for(auto &v:sim.agents)if(v.freight&&v.step==traffic::Travel)moving=true;
        }
        assert(moving&&market.orders.empty()&&!e.escrow&&e.total()==e.initial);
        auto before=market.totals.delivered;market.release(job,true,e,p,d,sim);assert(market.totals.delivered==before);
    };
    assert(market.request(3,t::Board,8,e,p,sim));assert(mill.reserved[t::Board]==8);
    run();assert(plant.qty[t::Board]==8&&mill.qty[t::Board]==4);
    assert(market.request(3,t::Metal,8,e,p,sim));run();
    market.produce(s,3,e,p,d);assert(plant.qty[t::Furniture]==12);
    market.quota.fill(15);
    auto offer=market.quote(3,0,t::Furniture,8,e,p,sim);
    assert(market.dispatch(offer,t::Furniture,8,e,p,sim));run();
    assert(market.totals.exports[t::Furniture]==8&&market.quota[t::Furniture]==7);
    assert(!market.dispatch(offer,t::Furniture,8,e,p,sim));
    auto &shop=e.firms.at(4);auto balance=shop.cash;
    e.buy(p,d,{person,4,life::Groceries,false});assert(shop.cash==balance);
    assert(market.request(4,t::Bread,8,e,p,sim));run();
    e.buy(p,d,{person,4,life::Groceries,false});assert(shop.goods.qty[t::Bread]==7&&e.total()==e.initial);
    auto beforeRefund=shop.cash;
    assert(market.request(4,t::Milk,8,e,p,sim));auto order=market.orders.begin()->second;
    assert(e.escrow>0&&shop.goods.incoming[t::Milk]==8);
    market.release(order,false,e,p,d,sim);market.release(order,false,e,p,d,sim);
    assert(!e.escrow&&shop.cash==beforeRefund&&!shop.goods.incoming[t::Milk]&&e.total()==e.initial);
    auto stream=t::snapshot(market,e,sim,p);
    assert(stream.find("CA-TRADE 11 ")==0&&stream.find("END ")!=string::npos);
    g={};refresh();assert(!d.lots.at(1).roadUID&&p.people[person].work==2&&p.places.at(1).occupied==1);
    printf("Industry | alley protection, depletion, production, local freight, import/export, retail OK | deliveries %d | drift %lld\n",market.totals.delivered,e.total()-e.initial);
}
