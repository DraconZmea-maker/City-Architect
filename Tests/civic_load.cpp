#include "../Core/CivicView.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <sys/resource.h>
using namespace ca;
int main(int argc,char **argv){
    int n=argc==2?atoi(argv[1]):100;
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
    bank.sync(p,d,sim);
    for(auto &v:bank.firms){
        auto &f=v.second.goods;
        if(f.recipe==23)f.qty[trade::Flour]=8;
        if(f.recipe==11)f.qty[trade::Logs]=8;
    }
    for(auto &item:d.lots)if(item.second.design.plant==utility::Large)bank.firms.at(item.first).goods.qty[trade::Chem]=20;
    p.arrivalsEnabled=false;
    for(int i=0;i<rows;i++)hub.report(city,civic::Crime,1+2*i,1);
    int peakCalls=0,peakUnits=0;double waterTime=0,peakStep=0;
    int peak=0,trucks=0,orders=0;V eye{0,100,0};
    auto begin=chrono::steady_clock::now();
    networks.sync(g,d,sim.topology);
    double rebuild=chrono::duration<double,milli>(chrono::steady_clock::now()-begin).count();
    for(int i=0;i<120;i++){
        for(int j=0;j<5;j++)sim.advance(s,.1f,eye);
        p.advance(sim,d,.5,eye);bank.tick(p,d,sim);market.tick(s,bank,p,d,sim);
        auto a=chrono::steady_clock::now();
        networks.tick(g,bank,p,d,sim,market);
        double step=chrono::duration<double,milli>(chrono::steady_clock::now()-a).count();
        waterTime+=step;peakStep=max(peakStep,step);
        hub.tick(city);peakCalls=max(peakCalls,int(hub.calls.size()));
        int cars=0;for(auto &a:sim.agents)cars+=a.unit!=0;
        peakUnits=max(peakUnits,cars);
        peak=max(peak,int(sim.agents.size()));orders=max(orders,int(market.orders.size()));
        int count=0;for(auto &a:sim.agents)count+=a.freight!=0;
        trucks=max(trucks,count);
    }
    double ms=chrono::duration<double,milli>(chrono::steady_clock::now()-begin).count();
    struct rusage usage{};getrusage(RUSAGE_SELF,&usage);
    assert(bank.total()==bank.initial&&p.activeCount==n);
    printf("%d | %.1f | %ld | %d | %d | %d | %d | %d | %d | %.3f | %.3f | %.2f | %.2f | %.2f | %d\n",
        n,ms,usage.ru_maxrss,peakCalls,peakUnits,peak,trucks,orders,int(networks.net.nodes.size()),hub.dispatchMs,hub.routeMs,rebuild,waterTime,peakStep,market.totals.delivered);
}
