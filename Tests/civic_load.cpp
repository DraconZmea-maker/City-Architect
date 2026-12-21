#include "../Core/ExpansionArchive.hpp"
#include "../Core/Projects.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <sys/resource.h>
using namespace ca;
int main(int argc,char **argv){
    int n=argc>=2?atoi(argv[1]):100;
    Surface s;life::Population p;traffic::Simulation sim;city::District d;road::Graph g;zone::Grid grid;
    trade::Industry market;money::Economy bank;bank.begin(money::Normal);bank.attach(p,d);
    utility::System networks;int groups=n/100;
    int rows=min(32,groups);
    for(int i=0;i<rows;i++){
        float z=200+i*56;
        g.add(0,road::route(s,{{-2047,0,z},{-1567,0,z}},road::Line));
    }
    for(int i=0;i<rows;i++){
        auto &e=g.edges[i];e.services=7;
        for(int j=0;j<4;j++){
            auto &b=d.lots[n+i*4+j];b.key=b.frontageKey=n+i*4+j;
            b.kind=city::Plant;b.use=zone::Use::Industry;b.design.plant=array<int,4>{utility::Wind,utility::Well,utility::Large,utility::Tower}[j];
            b.phase=city::Phase::Ready;b.municipal=true;b.roadUID=e.uid;
            b.width=b.depth=24;b.across={-1,0,0};b.back={0,0,-1};
            b.streetGate=road::atDistance(e.path,110+34*j)+V{0,0,-6};b.center=b.streetGate+V{0,0,-12};
        }
    }
    // Repeated address cohorts on 32 corridors. Active factory gates remain distinct.
    for(int i=0;i<groups;i++){
        auto &e=g.edges[i%rows];
        for(int j=0;j<2;j++){
            auto &b=d.lots[2*i+j+1];b.key=b.frontageKey=2*i+j+1;
            b.kind=j?(i%4==0?city::Mall:city::Factory):city::Condo;
            b.use=city::types[b.kind].use;b.roadUID=e.uid;b.phase=city::Phase::Ready;
            b.width=b.depth=24;b.across={1,0,0};b.back={0,0,1};
            b.streetGate=road::atDistance(e.path,j?130+10*(i/rows):60)+V{0,0,6};
            b.center=b.streetGate+V{0,0,12};
            if(j&&i%4)b.production.recipe=i%4==1?23:i%4==2?11:trade::stores+2;
        }
    }
    civic::Dispatch hub;civic::World city{p,d,sim,bank,market,g};
    for(int i=0;i<rows;i++){
        int id=n+500+i;
        auto &b=d.lots[id];b.key=b.frontageKey=id;b.municipal=true;
        b.kind=city::Plant;b.use=zone::Use::Industry;b.design.civic=1;
        b.width=b.depth=24;b.across={1,0,0};b.back={0,0,1};b.roadUID=g.edges[i].uid;
        b.streetGate=road::atDistance(g.edges[i].path,417)+V{0,0,6};
        b.center=b.streetGate+V{0,0,12};b.phase=city::Phase::Ready;
    }
    bool extra=argc>2;
    metro::Expansion expansion;expansion.attach(city);
    if(extra){
        // First corridor has a productive well and trained utility staff.
        auto &well=networks.terrain[utility::cell(d.lots.at(n+1).center)];
        well.aquifer=well.maxVolume=2500;
        int types[]={metro::Garage,metro::Stop,metro::Shelter,metro::Primary,metro::Exchange,metro::Data,metro::Branch};
        for(int i=0;i<7;i++){
            int id=n+1000+i;
            auto &b=d.lots[id];b.key=b.frontageKey=id;b.municipal=true;
            b.kind=city::Plant;b.use=zone::Use::Industry;b.design.project=types[i];
            b.width=b.depth=24;b.across={1,0,0};b.back={0,0,1};b.roadUID=g.edges[0].uid;
            b.streetGate=road::atDistance(g.edges[0].path,i<3?134+17*i:134+35*i)+V{0,0,6};
            b.center=b.streetGate+V{0,0,12};b.phase=city::Phase::Ready;
        }
    }
    sim.rebuild(s,g,grid,d);p.sync(sim,d);
    for(int i=0;i<n;i+=4){
        life::Family h;h.id=p.families.size();h.home=1+2*(i/100);
        for(int j=0;j<4;j++){
            auto id=p.create(h,j<2?31:10,j%2,j<2?life::Married:life::Child);
            auto &q=p.people[id];q.lastDay=0;
            if(j==0){q.work=(i%100==0&&i/100<rows)?n+500+i/100:h.home+1;p.places.at(q.work).workers.push_back(id);}
        }
        p.families.push_back(h);p.settle(p.families.back(),h.home);
    }
    p.arrived=n;p.lastArrival=2000;p.minute=540;
    if(extra){
        for(int j:{0,3,4,5,6}){
            auto &q=p.people[2+j*4];q.work=n+1000+j;q.education=4;p.places.at(q.work).workers.push_back(q.id);
        }
        for(int j=0;j<4;j++){
            auto &q=p.people[2+(j+7)*4];q.work=n+j;q.education=4;p.places.at(q.work).workers.push_back(q.id);
        }
        metro::Line l;l.stops={life::Key(n+1000),life::Key(n+1001),life::Key(n+1002)};
        assert(expansion.transit.commit(l,city,s));
    }
    bank.sync(p,d,sim);
    for(auto &v:bank.firms){
        auto &f=v.second.goods;
        if(f.recipe==23)f.qty[trade::Flour]=8;
        if(f.recipe==11)f.qty[trade::Logs]=8;
    }
    for(auto &item:d.lots)if(item.second.design.plant==utility::Large)bank.firms.at(item.first).goods.qty[trade::Chem]=20;
    p.arrivalsEnabled=false;
    for(int i=0;i<rows;i++)hub.report(city,civic::Crime,1+2*i,1);
    metro::Climate climate;climate.frequency=0;
    int peakCalls=0,peakUnits=0;double waterTime=0,peakStep=0;
    int peak=0,trucks=0,orders=0;V eye{0,100,0};
    auto begin=chrono::steady_clock::now();
    networks.sync(g,d,sim.topology);
    double rebuild=chrono::duration<double,milli>(chrono::steady_clock::now()-begin).count();
    double peakMinute=0;size_t peakRuns=0;
    for(int i=0;i<120;i++){
        auto stepBegin=chrono::steady_clock::now();
        for(int j=0;j<5;j++)sim.advance(s,.1f,eye);
        p.advance(sim,d,.5,eye);bank.tick(p,d,sim);market.tick(s,bank,p,d,sim);
        auto a=chrono::steady_clock::now();
        networks.tick(g,bank,p,d,sim,market);
        double step=chrono::duration<double,milli>(chrono::steady_clock::now()-a).count();
        waterTime+=step;peakStep=max(peakStep,step);
        hub.tick(city);expansion.tick(city,s,networks,hub,eye);climate.tick(city,expansion,networks,hub);
        if(extra&&i==0&&argc>3)for(int j=0;j<3;j++){
            auto &a=p.places.at(n+1000+j);auto &meter=d.lots.at(n+1000+j).meter;
            fprintf(stderr,"stop %d edge %d jobs %d staff %zu power %.2f water %.2f sewage %.2f eff %.2f\n",
                j,a.edge,a.jobs,a.workers.size(),meter.ratio(0),meter.ratio(1),meter.ratio(2),meter.reliability);
        }
        peakRuns=max(peakRuns,expansion.transit.cars.size());
        peakMinute=max(peakMinute,chrono::duration<double,milli>(chrono::steady_clock::now()-stepBegin).count());
        peakCalls=max(peakCalls,int(hub.calls.size()));
        int cars=0;for(auto &a:sim.agents)cars+=a.unit!=0;
        peakUnits=max(peakUnits,cars);
        peak=max(peak,int(sim.agents.size()));orders=max(orders,int(market.orders.size()));
        int count=0;for(auto &a:sim.agents)count+=a.freight!=0;
        trucks=max(trucks,count);
    }
    double ms=chrono::duration<double,milli>(chrono::steady_clock::now()-begin).count();
    struct rusage usage{};getrusage(RUSAGE_SELF,&usage);
    assert(bank.total()==bank.initial&&p.activeCount==n);
    double transitMs=expansion.transit.routeMs;
    auto section=metro::save(expansion,city);
    auto loadStart=chrono::steady_clock::now();
    assert(!section.empty()&&metro::restore(expansion,city,section)&&bank.total()==bank.initial);
    double sectionTime=chrono::duration<double,milli>(chrono::steady_clock::now()-loadStart).count();
    auto beginSave=chrono::steady_clock::now();
    auto state=make_unique<projects::State>();state->graph=g;state->population=p;state->trafficSim=sim;state->district=d;
    state->economy=bank;state->industry=market;state->zones=grid;state->response=hub;state->growth=expansion;
    state->networks=networks;state->climate=climate;
    auto captured=chrono::steady_clock::now();auto bytes=projects::encode(*state);auto encoded=chrono::steady_clock::now();
    auto restored=projects::decode(bytes.data(),bytes.size());auto loaded=chrono::steady_clock::now();
    assert(restored&&restored->population.activeCount==n&&restored->economy.total()==bank.initial);
    getrusage(RUSAGE_SELF,&usage);
    fprintf(stderr,"%d snapshot/encode/restore %.2f %.2f %.2f ms %zu bytes\n",n,chrono::duration<double,milli>(captured-beginSave).count(),
        chrono::duration<double,milli>(encoded-captured).count(),chrono::duration<double,milli>(loaded-encoded).count(),bytes.size());
    printf("%d | %.1f | %ld | %d | %d | %d | %d | %d | %d | %.3f | %.3f | %.2f | %.2f | %.2f | %d | %.2f | %.2f | %zu | %zu | %.2f\n",
        n,ms,usage.ru_maxrss,peakCalls,peakUnits,peak,trucks,orders,int(networks.net.nodes.size()),hub.dispatchMs,hub.routeMs,rebuild,waterTime,peakStep,market.totals.delivered,peakMinute,transitMs,peakRuns,section.size(),sectionTime);
}
