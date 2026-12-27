#pragma once
#include "../Core/UtilityView.hpp"
#include "../Core/UtilityArchive.hpp"
#include <cassert>
#include <cstdio>
inline void utilityTests(const ca::Surface &surface){
    using namespace ca;
    namespace u=ca::utility;
    auto roadAt=[&](float x){return road::onGround(surface,{x,0,300});};
    money::Economy bank;bank.begin(money::Normal);
    road::Editor ed;zone::Grid grid;city::District district;
    ed.services=5;ed.tap(surface,roadAt(-690),4);ed.tap(surface,roadAt(-210),4);
    assert(bank.build(ed,surface));assert(ed.graph.edges.front().services==5);
    ed.mode=road::Replace;ed.kind=1;ed.tap(surface,roadAt(-420),4);
    assert(bank.build(ed,surface)&&ed.graph.edges.front().services==5);
    assert(bank.undo(ed,surface));grid.rebuild(surface,ed.graph);
    {
        road::Graph streets;streets.add(0,road::route(surface,{roadAt(-690),roadAt(-210)},road::Line));
        auto &edge=streets.edges.front();edge.services=7;
        city::District houses;auto &b=houses.lots[1];b.key=1;b.phase=city::Phase::Ready;
        b.roadUID=edge.uid;b.streetGate=roadAt(-330);
        assert(streets.crossing(roadAt(-430))>=0);
        u::Network network;network.build(streets,houses,{});
        for(int n=0;n<3;n++)assert(!network.nodes[network.ports.at(1).point[n]].arcs.empty());
        assert(!network.ports.empty());
    }
    city::Placement aim;aim.choice.model=city::Bungalow*4;
    for(auto &plot:grid.plots)if(plot.depth==2){
        aim.aim(plot.center,surface,grid,district,ed.graph);assert(!aim.valid);break;
    }
    auto build=[&](float x){
        for(auto &plot:grid.plots)if(plot.depth==1&&fabsf(plot.center.x-x)<12){
            aim.aim(plot.center,surface,grid,district,ed.graph);
            if(aim.valid)break;
        }
        assert(aim.valid);
        auto key=aim.preview.key;
        assert(bank.place(aim,grid,district,surface,true));
        for(int i=0;i<100;i++)district.advance(grid,.25f);
        assert(district.lots.at(key).phase==city::Phase::Ready);
        return key;
    };
    auto key=build(-610);
    assert(district.demolish(grid,key));auto other=build(-360);
    grid.rebuild(surface,ed.graph);district.reconcile(surface,grid,&ed.graph);
    assert(!district.lots.count(key)&&district.lots.count(other)&&!grid.paint.count(key));
    assert(grid.byKey.count(key));grid.selectTool(zone::Single);grid.setUse(zone::Use::House);
    grid.choose(grid.byKey.at(key));assert(grid.apply());district.reconcile(surface,grid,&ed.graph);
    assert(district.lots.count(key));
    road::Graph g;city::District d;zone::Grid z;traffic::Simulation sim;life::Population p;trade::Industry market;
    g.add(0,road::route(surface,{roadAt(-2047),roadAt(-230)},road::Line));g.edges[0].services=7;
    money::Economy e;e.begin(money::Normal);e.attach(p,d);
    auto put=[&](int k,int type){
        auto &b=d.lots[k];b.key=b.frontageKey=k;b.kind=type<0?city::Condo:city::Plant;b.use=city::types[b.kind].use;
        b.phase=city::Phase::Ready;b.paid=true;b.municipal=type>=0;b.roadUID=g.edges[0].uid;b.design.plant=type;
        b.width=b.depth=24;b.across={1,0,0};b.back={0,0,1};b.streetGate=roadAt(-765+36*k)+V{0,0,6};
        b.center=b.streetGate+V{0,0,12};b.base=b.low=b.center.y;b.threshold=b.entrance();
    };
    put(1,-1);put(2,u::Wind);put(3,u::Well);put(4,u::Small);put(5,u::Tank);put(6,u::Transformer);put(7,u::Gas);
    sim.rebuild(surface,g,z,d);p.sync(sim,d);
    life::Family h;h.id=1;h.home=1;
    auto person=p.create(h,31,true,life::Solo);p.families.push_back(h);p.settle(p.families[1],1);
    p.people[person].work=7;p.places.at(7).workers.push_back(person);
    e.sync(p,d,sim);market.sync(e,sim);
    auto &reagents=e.firms.at(4).goods;reagents.qty[trade::Chem]=24;
    auto &fuel=e.firms.at(7).goods;u::System sys;
    auto &well=sys.terrain[u::cell(d.lots.at(3).center)];well.maxVolume=well.aquifer=1000;
    auto &home=d.lots.at(1).meter;
    auto tick=[&](){p.minute+=15;e.now=p.minute;sys.tick(g,e,p,d,sim,market);assert(e.total()==e.initial);};
    tick();
    assert(home.got[0]>0&&home.got[1]>0&&home.got[2]>0&&sys.stats.treated>0);
    for(int c=0;c<3;c++){sys.inspect(1,c,d);assert(sys.inspection.size()>1);}
    {
        u::Run test{roadAt(-640),roadAt(-590),u::Pipe};
        auto q=roadAt(-615);q.y-=4;
        sys.surface=&surface;sys.crossings={{q,q,1}};
        assert(sys.validateRun(test,d,g));
        assert(!sys.plan(test,d,g)&&test.depth==2);
        sys.crossings.clear();
    }
    assert(sys.stats.pumped>sys.stats.served[1]&&sys.stats.stored>0&&sys.stats.bought==0);
    assert(fuel.incoming[trade::NaturalGas]>0&&!fuel.qty[trade::NaturalGas]);
    assert(d.lots.at(7).meter.rate==0);
    for(int i=0;i<1600&&!market.orders.empty();i++){
        for(int j=0;j<5;j++)sim.advance(surface,.1f,d.lots.at(7).center);
        p.minute++;market.progress(e,p,d,sim);
    }
    assert(fuel.qty[trade::NaturalGas]>0&&market.orders.empty()&&e.total()==e.initial);
    auto &store=d.lots.at(5).meter;
    for(int i=0;i<16;i++)tick();
    d.lots.at(3).meter.enabled=false;float saved=store.stored;tick();
    assert(store.stored<saved&&home.got[1]>0);
    store.enabled=false;tick();assert(!home.got[1]&&!home.got[2]&&home.reliability==0);
    d.lots.at(3).meter.enabled=true;well.ground=.44f;
    g.edges[0].services=3;sys.changed=true;tick();
    assert(home.quality<.9f&&home.pending>0&&p.places.at(1).illnessRisk>0);
    for(int i=0;i<45;i++)tick();
    assert(sys.stats.spill>0);
    g.edges[0].services=7;sys.changed=true;tick();assert(!home.pending&&sys.stats.treated>0);
    sys.darkness=1;tick();assert(sys.streetPower>0&&sys.brightness(g.edges[0].uid)>0);
    sys.darkStreets.insert(g.edges[0].uid);tick();assert(!sys.streetPower&&!sys.brightness(g.edges[0].uid));
    sys.darkStreets.clear();tick();assert(sys.streetPower>0);
    d.lots.at(2).meter.enabled=false;tick();assert(!sys.streetPower&&!sys.brightness(g.edges[0].uid));assert(!home.got[0]&&d.lots.at(1).blackout);
    auto high=d.lots.at(6).streetGate;
    u::Run external{high,roadAt(-2047),u::High};
    assert(sys.install(external,d,g,e));assert(!sys.install(external,d,g,e));
    sys.sell=true;tick();assert(sys.stats.bought>0&&!sys.stats.sold&&home.got[0]>0);
    assert(d.lots.at(6).meter.rate>0&&sys.streetPower>0);sys.darkness=0;
    sys.importLimit=1;tick();assert(sys.stats.bought<=1&&sys.stats.outages[0]);
    sys.importLimit=2400;
    u::Run link{high,d.lots.at(7).streetGate,u::High};
    assert(sys.install(link,d,g,e));tick();tick();
    assert(sys.stats.generation>0&&sys.stats.sold>0&&!sys.stats.bought&&d.lots.at(7).meter.rate>0);
    assert(fuel.qty[trade::NaturalGas]<16);
    e.funding(2,0);tick();assert(!home.got[0]&&!sys.stats.sold);
    e.funding(2,100);e.funding(3,0);tick();assert(home.got[0]>0&&home.got[1]==0);
    e.funding(3,100);d.lots.at(2).meter.enabled=true;
    sys.runs.clear();g.edges[0].services=6;sys.changed=true;tick();assert(!home.got[0]);
    assert(sys.install({d.lots.at(2).streetGate,d.lots.at(1).streetGate,u::Cable},d,g,e));
    sys.sync(g,d,sim.topology);sys.inspect(1,0,d);
    assert(sys.awaitingFlow&&sys.inspection.size()>1&&u::affected(sys,0)>0);
    sys.tariffs[0][0]=12;sys.subsidy[0]=50;tick();assert(!sys.awaitingFlow);
    assert(home.got[0]>0&&home.bill[0]>0&&e.month.lines[money::Discount]<0);
    auto balance=e.cash;sys.tick(g,e,p,d,sim,market);assert(e.cash==balance);
    auto edges=sys.net.arcs.size();sys.changed=true;sys.sync(g,d,sim.topology);assert(sys.net.arcs.size()==edges);
    for(int i=0;i<u::Count;i++){
        auto site=d.lots.at(2);site.design.plant=i;
        city::Kit model;model.build(site,0);assert(model.count()>5);
    }
    auto data=u::archive(sys,g,d,e);
    u::System restored;assert(!u::restore(data.substr(0,data.size()/2),restored,g,d,e));
    assert(u::restore(data,restored,g,d,e));
    assert(restored.history.size()==sys.history.size()&&restored.runs.size()==1&&restored.tariffs[0][0]==12);
    auto value=e.cash;restored.tick(g,e,p,d,sim,market);assert(e.cash==value);
    // Meters survive reconnection, but not a demolition.
    auto employeeCount=p.activeCount;auto siteCash=e.firms.at(7).cash;
    auto oldUID=d.lots.at(7).roadUID;d.lots.at(7).roadUID=0;++d.generation;
    sim.updatePorts(g,z,d);p.sync(sim,d);e.sync(p,d,sim);
    assert(p.activeCount==employeeCount&&e.firms.at(7).cash==siteCash&&p.places.at(7).doors.empty());
    d.lots.at(7).roadUID=oldUID;++d.generation;
    sim.updatePorts(g,z,d);p.sync(sim,d);e.sync(p,d,sim);
    assert(!p.places.at(7).doors.empty()&&e.firms.at(7).cash==siteCash);
    assert(d.demolish(z,7));sim.updatePorts(g,z,d);p.sync(sim,d);e.sync(p,d,sim);
    assert(!e.firms.count(7)&&!p.places.count(7)&&!p.people[person].work&&p.activeCount==employeeCount);
    for(auto &sp:sim.net.spaces)assert(sp.entry.site!=7);
    assert(e.total()==e.initial);
    assert(!u::allowed(u::Intake,d.lots.at(1).center,surface));
    assert(u::System::potential(u::SunFarm,d.lots.at(1).center,0,1)==0);
    assert(u::System::potential(u::Solar,d.lots.at(1).center,720,1)>.99f);
    assert(u::System::potential(u::SunFarm,d.lots.at(1).center,720,0)==0);
    assert(!u::allowed(u::Hydro,d.lots.at(1).center,surface));
    assert(!sys.upgrade(0,u::DrainS,0,d,g,e));
    assert(sys.upgrade(0,u::Drop,1,d,g,e));
    assert(sys.runs.size()==1&&sys.runs.front().depth==1);
    u::System periods;
    for(int i=0;i<30*96;i++){periods.stats.minute=i*15;periods.stats.served[0]=4;periods.record();}
    assert(periods.period(4).data[1]==2880&&periods.period(3).data[1]==672&&periods.period(2).data[1]==96);
    assert(periods.period(1).data[1]==4&&periods.period(7).data[1]==2880);
    g.edges[0].services=7;sys.runs.clear();sys.changed=true;
    auto &acc=d.lots.at(5);acc.design.plant=u::CellS;acc.meter={};tick();
    float stored=acc.meter.stored;assert(stored>0&&sys.stats.charged>0);
    d.lots.at(2).meter.enabled=false;sys.buy=false;tick();
    assert(acc.meter.stored<stored&&sys.stats.released*.25f<=stored&&sys.stats.generation==0);
    d.lots.at(2).meter.enabled=true;d.lots.at(3).design.plant=u::BoreS;
    acc.design.plant=u::Well;acc.center=d.lots.at(3).center;acc.meter={};
    auto &aquifer=sys.terrain[u::cell(acc.center)];aquifer.maxVolume=aquifer.aquifer=.05f;
    sys.changed=true;tick();assert(aquifer.aquifer>=0&&sys.stats.pumped*.25f<=.0501f);
    acc.meter.enabled=false;
    aquifer.maxVolume=aquifer.aquifer=100;
    tick();assert(d.lots.at(3).meter.rate>0&&home.got[1]>0);
    g.edges[0].services=5;sys.changed=true;tick();assert(!home.got[1]&&home.got[0]>0);
    g.edges[0].services=7;sys.changed=true;tick();assert(home.got[1]>0);
    sys.autoMask=4;g.edges.front().corridor=1;
    sys.automaticDepth=false;sys.depth=2;
    sys.lightPolicy=2;sys.darkStreets.insert(g.edges.front().uid);
    auto section=u::archive(sys,g,d,e);
    assert(u::restore(section,restored,g,d,e)&&restored.lightPolicy==2&&restored.darkStreets.count(g.edges.front().uid)&&restored.autoMask==4&&g.edges.front().corridor==1);
    assert(restored.lifetime.steps==sys.lifetime.steps&&!restored.automaticDepth&&restored.depth==2);
    puts("Utilities | demolition, frontage, auto lines, meters, fuel delivery, HV, trade, tank, sewage, outages, finance OK");
}
