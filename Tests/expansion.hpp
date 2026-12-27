#pragma once
#include "../Core/Catalogue.hpp"
#include "../Core/ExpansionArchive.hpp"
#include <cassert>
inline void expansionTests(const ca::Surface &s){
    using namespace ca;
    namespace m=ca::metro;
    money::Economy e;e.begin(money::Normal);
    e.progress(0);
    for(int i=1;i<=15;i++){
        e.progress(m::thresholds[i-1]);assert(e.level==i);
        auto cash=e.cash;e.progress(0);e.progress(m::thresholds[i-1]);assert(e.level==i&&cash==e.cash);
    }
    money::Economy sandbox;sandbox.begin(money::Free);sandbox.progress(0);assert(sandbox.open(15)&&sandbox.afford(1000000000));
    std::unordered_set<int> unique;
    for(auto &entry:m::directory(e)){
        assert(unique.insert(entry.code).second&&m::code(entry.plan)==entry.code&&entry.price>0);
        auto pixels=m::thumbnail(entry.plan);assert(!m::categoryName(entry).empty()&&count_if(pixels.begin(),pixels.end(),[](auto n){return !!n;})>8);
        city::Placement p;p.choice=entry.plan;auto a=p.sample();
        city::Kit kit;kit.build(a,0);assert(!kit.parts[city::Block].empty());
        if(entry.plan.project>=0)assert(a.units(false)==m::list[entry.plan.project].jobs);
    }
    road::Graph g;city::District d;zone::Grid z;traffic::Simulation sim;life::Population p;trade::Industry market;
    utility::System networks;civic::Dispatch dispatch;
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
    put(1,-1);put(2,m::Garage);put(3,m::Stop);put(10,m::Shelter);put(11,-1);put(5,m::Primary);put(6,m::Branch);
    put(7,m::Exchange);put(8,m::Data);put(9,m::Budget);put(12,m::Park);
    for(int id=0;id<m::Count;id++){
        city::Site site;site.design.project=id;
        for(int j=0;j<3;j++)site.meter.need[j]=3;
        site.meter.pending=1;site.meter.fault=2;
        site.normalizeDemand();
        auto req=site.demand();
        if(m::generationOf(id)||id==m::Stop||id==m::Shelter||id==m::TramStop||id==m::Relay||id==m::Data)
            assert(!req.water&&!req.sewer&&!site.meter.pending&&!site.meter.fault);
        assert((site.meter.need[1]>0)==req.water&&(site.meter.need[2]>0)==req.sewer);
    }
    for(int id=0;id<utility::Count;id++){
        city::Site site;site.design.plant=id;
        assert(site.demand().water==(utility::catalog[id].water>0));
    }
    city::Site house;assert(house.demand().water&&house.demand().sewer);
    house.design.parking=1;assert(!house.demand().water&&!house.demand().sewer);
    sim.rebuild(s,g,z,d);p.sync(sim,d);
    for(int k:{2,5,6,7,8,9,12}){
        life::Family h;h.id=p.families.size();h.home=k==12?11:1;
        auto id=p.create(h,31,false,life::Solo);auto &q=p.people[id];q.where=q.home=h.home;q.work=k;q.education=4;
        p.places.at(k).workers.push_back(id);p.families.push_back(h);p.settle(p.families.back(),h.home);
    }
    e.sync(p,d,sim);market.sync(e,sim);
    x.facilities(w);x.digital(w);assert(x.online>0);
    x.autoTowers=false;x.autoFiber=false;x.digital(w);assert(!x.online);x.autoTowers=true;
    x.autoFiber=true;
    for(int t:{m::ThreeG,m::FourG,m::FiveG}){
        d.lots.at(9).design.project=t;x.facilities(w);x.digital(w);
        assert(x.subscribers[m::generationOf(t)-3]>0);
        x.autoFiber=false;
        auto workers=p.places.at(9).workers;p.places.at(9).workers.clear();
        x.digital(w);assert(x.subscribers[m::generationOf(t)-3]>0);
        p.places.at(9).workers=workers;
        x.autoTowers=false;x.digital(w);assert(!x.online);
        x.autoTowers=true;x.autoFiber=true;
        d.lots.at(9).meter.got[0]=0;x.digital(w);assert(!x.subscribers[m::generationOf(t)-3]);
        d.lots.at(9).meter.got[0]=2;
    }
    d.lots.at(8).design.project=m::Geothermal;d.lots.at(9).design.project=m::HeatPoint;
    x.facilities(w);x.heating(w);
    assert(x.heatOutput>0&&x.heatLoss>0&&x.heatUsed>0);
    x.autoHeat=false;x.heating(w);assert(x.heatLoss==0);
    x.autoHeat=true;
    d.lots.at(8).design.project=m::Data;d.lots.at(9).design.project=m::Budget;
    x.facilities(w);x.digital(w);
    auto posts=x.feed.size();x.message(1,1,w.now(),3,"Спасибо!");x.message(1,1,w.now(),3,"Спасибо!");
    assert(x.feed.size()==posts+1&&x.unread>0);
    x.feed.front().likes=1;x.feed.front().replies.emplace_back(1,"Согласен");
    e.firms.at(8).goods.qty[trade::Electronics]=3;x.supply(w);assert(x.operations>0);
    auto &kid=p.people[2];kid.education=0;kid.age=8;x.schools(w);assert(kid.schoolKey==5);
    kid.where=5;kid.study=2999;x.lessons(w);assert(x.graduates==1);
    auto &tr=x.transit;
    m::Line l;l.stops={2,3,10};assert(tr.commit(l,w,s));assert(!tr.commit(m::Line{},w,s));
    auto &r=p.people[1];r.where=3;r.moving=false;
    assert(tr.choose(w,r,10,life::Visit,{}));auto cash=e.budgets[1].cash;
    // Written by the unmodified 0.14 core at the same stop, minute and population.
    const std::string legacy=
#include "expansion14.inc"
    ;
    auto beforeMigration=m::save(x,w);std::string archiveBackup;
    assert(m::migrate14(x,w,legacy,archiveBackup)&&archiveBackup==legacy&&tr.lines.at(1).name=="Ёлочная № 7 · 15 ₽");
    auto upgraded=m::save(x,w);assert(m::restore(x,w,upgraded)&&p.activeCount==7&&archiveBackup==legacy);
    assert(!m::migrate14(x,w,legacy,archiveBackup)&&m::restore(x,w,beforeMigration));
    tr.lines.at(1).name="Ёлочная № 7 · 15 ₽";auto &gov=w.e.council;
    for(int rule=1;rule<=45;rule++){
        assert(gov.toggle(rule,0,500)&&gov.on(rule)&&gov.cost(500)>0);
        if(rule==1)assert(!gov.toggle(2,0,501)&&gov.fare(30,true)==0);
        assert(gov.toggle(rule,0,502)&&!gov.on(rule));
    }
    int districtID=gov.create();gov.paint(districtID,500);gov.areas.at(districtID).tax=123;
    assert(gov.toggle(44,districtID,503));gov.benefits[3]=37;
    auto saved=m::save(x,w);
    gov.merge(districtID,0);gov.benefits[3]=99;
    assert(!m::restore(x,w,saved.substr(0,saved.size()-8))&&gov.areas.empty()&&gov.benefits[3]==99);
    assert(!saved.empty());assert(!m::restore(x,w,saved.substr(0,saved.size()/2)));assert(m::restore(x,w,saved));assert(gov.district(gov.center(500))==districtID&&gov.areas.at(districtID).tax==123&&gov.benefits[3]==37);
    assert(std::any_of(x.feed.begin(),x.feed.end(),[](auto &msg){return msg.likes==1&&!msg.replies.empty()&&msg.replies.back().second=="Согласен";}));
    assert(gov.decisions.size()==91&&gov.areas.at(districtID).rules==gov.bit(44));
    assert(tr.lines.at(1).name=="Ёлочная № 7 · 15 ₽");
    for(int i=0;i<650;i++){++p.minute;tr.tick(w,s,{});x.mail(w,s);}
    assert(tr.lines.at(1).riders==1&&tr.lines.at(1).trips>0&&p.people[1].where==10&&e.budgets[1].cash<cash);
    m::Line schedule=l;schedule.period=3;
    assert(schedule.scheduled(5*1440)&&!schedule.scheduled(4*1440));
    schedule.period=4;assert(!schedule.scheduled(6*1440)&&schedule.scheduled(0));
    schedule.reverseStops();assert(schedule.stops.size()==4&&schedule.stops.back()==3);
    assert(!tr.days.empty()&&tr.days.back().board[0]==1);
    {
        m::Transit taxis;
        d.lots.at(2).design.project=m::TaxiPark;
        taxis.taxis={2};taxis.cabFare=5;taxis.tick(w,s,{});
        auto &passenger=p.people[1];passenger.where=3;passenger.moving=false;
        auto initial=e.budgets[1].cash;
        assert(taxis.choose(w,passenger,10,life::Visit,{}));
        assert(taxis.lines.size()==1&&taxis.lines.begin()->second.order==1);
        for(int i=0;i<500;i++){++p.minute;taxis.tick(w,s,{});}
        assert(taxis.cabTrips==1&&taxis.cabIncome==initial-e.budgets[1].cash);
        assert(passenger.where==10&&taxis.lines.empty()&&taxis.cars.empty());
        d.lots.at(2).design.project=m::ElectricGarage;
        auto &meter=d.lots.at(2).meter;meter.charge=0;
        m::Transit electric;assert(electric.commit(l,w,s));assert(!electric.active(electric.lines.at(1),w));
        meter.charge=75;++p.minute;electric.tick(w,s,{});
        assert(electric.cars.size()==1&&meter.charge<75&&meter.charge>0);
        d.lots.at(2).design.project=m::Garage;
    }
    // Check full depot loops for every graph on the same known corridor.
    auto loop=[&](int mode,int depot,int one,int two,bool shared=false){
        d.lots.at(2).design.project=depot;d.lots.at(3).design.project=one;d.lots.at(10).design.project=two;
        m::Line test;test.mode=mode;test.stops=l.stops;test.streetRail=mode==4&&shared;test.shared=shared&&mode!=4;
        return tr.build(test,w,s)&&test.legs.size()==3;
    };
    assert(loop(1,m::TramDepot,m::TramStop,m::TramStop));
    assert(!loop(1,m::TramDepot,m::TramStop,m::TramStop,true));
    for(auto &lane:sim.net.lanes)lane.rails=!lane.foot;
    assert(loop(1,m::TramDepot,m::TramStop,m::TramStop,true));
    assert(!loop(4,m::RailDepot,m::Platform,m::CentralRail,true));
    for(auto &lane:sim.net.lanes){lane.rails=false;lane.train=!lane.foot;}
    assert(loop(4,m::RailDepot,m::Platform,m::CentralRail,true));
    assert(!loop(1,m::TramDepot,m::TramStop,m::TramStop,true));
    for(auto &lane:sim.net.lanes)lane.train=false;
    assert(loop(2,m::TaxiPark,m::TaxiRank,m::TaxiRank));
    assert(loop(3,m::MetroDepot,m::Underground,m::Elevated));
    assert(loop(4,m::RailDepot,m::Platform,m::CentralRail));
    m::Transit rail;m::Line train;train.mode=4;train.stops=l.stops;
    auto before=e.cash;assert(rail.commit(train,w,s)&&rail.serves(3)&&e.cash<before);
    before=e.cash;train=rail.lines.at(1);train.fare=0;
    assert(rail.commit(train,w,s)&&before==e.cash);
    assert(!loop(6,m::Hangar,m::Airport,m::FreightAir));
    for(auto k:l.stops){
        auto v=m::gate(w,k);
        tr.strips[k]={k,v+V{10,0,0},v+V{10,0,150},v+V{4,0,0}};
    }
    assert(loop(6,m::Hangar,m::Airport,m::FreightAir));
    {
        m::Line flight;flight.mode=6;flight.stops=l.stops;flight.id=1;
        assert(tr.build(flight,w,s));
        m::Transit airport;airport.epoch=int(sim.topology);airport.strips=tr.strips;
        flight.enabled=false;airport.lines[1]=flight;
        m::Vehicle air;air.line=1;air.id=1;airport.cars.push_back(air);
        air.id=2;airport.cars.push_back(air);
        ++p.minute;airport.tick(w,s,{});
        assert(airport.cars[0].distance>0&&airport.cars[1].queued);
        for(int i=0;i<2400&&!airport.cars.empty();i++){++p.minute;airport.tick(w,s,{});}
        assert(airport.lines.at(1).trips==2&&airport.cars.empty());
    }
    tr.strips.clear();
    assert(!loop(5,m::Pier,m::Ferry,m::Port));
    std::map<life::Key,V> backup;
    for(auto k:l.stops){
        backup[k]=m::gate(w,k);float z=10.f*k;
        p.places.at(k).p={Surface::river(z),0,z};
    }
    assert(loop(5,m::Pier,m::Ferry,m::Port));
    for(auto kv:backup)p.places.at(kv.first).p=kv.second;
    {
        assert(loop(4,m::RailDepot,m::CargoRail,m::Shunt));
        m::Line freight;freight.mode=4;freight.stops=l.stops;
        m::Vehicle cargo;cargo.leg=1;
        auto &src=e.firms[3].goods;auto &dst=e.firms[10].goods;
        src.recipe=dst.recipe=trade::stores+6;src.qty[trade::Grain]=24;
        tr.stopAt(w,freight,cargo,{});
        assert(cargo.cargo>0&&src.qty[trade::Grain]+cargo.cargo==24&&dst.incoming[trade::Grain]==cargo.cargo);
        cargo.leg=2;tr.stopAt(w,freight,cargo,{});tr.stopAt(w,freight,cargo,{});
        assert(!cargo.cargo&&!dst.incoming[trade::Grain]&&src.qty[trade::Grain]+dst.qty[trade::Grain]==24);
    }
    assert(loop(0,m::Garage,m::Stop,m::Shelter));
    assert(x.delivered>0);
    auto &land=x.land;
    V at=pt(-1800)+V{0,0,85};land.scatter(w,s,at);assert(land.plant(w));land.erase(at);assert(land.trees.empty());
    d.lots[12].design.plant=utility::Solar;
    m::Area area;for(float i:{-32.f,32.f})for(float j:{-32.f,32.f})area.points.push_back(at+V{i,0,j});
    std::swap(area.points[2],area.points[3]);assert(land.survey(12,area,w,s).empty());assert(area.hectares>.4f);
    land.areas[12]=area;land.geology(w,s);assert(d.lots[12].areaYield>0);
    x.assess(w,networks,dispatch);x.record(w,networks,dispatch);
    assert(x.history.size()==1&&x.demand[0]>0);assert(e.total()==e.initial);
    printf("Expansion | %zu entries, ranks, 7 route modes, bus, attendance, telecom, compute, trees, area, finance | mail %d\n",unique.size(),x.delivered);
}
