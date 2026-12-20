#include "../Core/Population.hpp"
#include <cassert>
#include <cstdio>
inline void compareEntrances(const ca::Surface &s){
    using namespace ca;
    auto run=[&](int rate){
        road::Graph g;city::District d;zone::Grid z;traffic::Simulation sim;life::Population p;
        for(int k=1;k<=12;k++){
            float zc=300+k*60;
            g.add(0,road::route(s,{{-2047,0,zc},{-1560,0,zc}},road::Line));
            auto &b=d.lots[k];b.key=k;b.frontageKey=k;b.kind=city::Condo;b.use=city::types[b.kind].use;
            b.phase=city::Phase::Ready;b.paid=true;b.roadUID=g.edges[k-1].uid;b.width=b.depth=24;
            b.streetGate=road::atDistance(g.edges[k-1].path,75)+V{0,0,6};b.center=b.streetGate+V{0,0,12};
        }
        sim.rebuild(s,g,z,d);sim.net.spaces.clear();p.sync(sim,d);
        p.migration=rate;p.arrivalsEnabled=false;
        p.advance(sim,d,1,{});assert(p.pending.empty());p.arrivalsEnabled=true;
        int first=0;
        for(int i=0;i<700;i++){
            for(int j=0;j<5;j++)sim.advance(s,.1f,{});
            p.advance(sim,d,.5,{});
            if(i==299)first=p.arrivedFamilies;
        }
        printf("%d%% 300min %d 700min %d people %d cancelled %d pending %zu\n",rate,first,p.arrivedFamilies,p.activeCount,p.canceled,p.pending.size());return 1;
    };
    for(int r:{50,100,200,300,500})run(r);
}
int main(){ca::Surface s;compareEntrances(s);}
