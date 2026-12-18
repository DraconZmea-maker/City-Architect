// Headless resident workload. Build separately from the iPhone application.
#include "../Core/Population.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
using namespace ca;
using namespace ca::life;
int main(){
    Surface s;
    for(int n:{100,1000,10000,50000,100000}){
        Population pop;Simulation sim;District district;road::Graph g;zone::Grid z;
        auto point=[&](float x,int row){return road::onGround(s,{x-430,0,300.f+row*30});};
        for(int r=0;r<32;r++)g.add(1,road::route(s,{point(-150,r),point(150,r)},road::Line));
        int groups=(n+99)/100;
        for(int i=0;i<groups*2;i++){
            Site b;b.kind=i%2?city::GlassTower:city::Condo;b.roadUID=g.edges[(i/2)%32].uid;
            b.use=city::types[b.kind].use;b.key=i+1;b.width=b.depth=24;b.phase=city::Phase::Ready;
            b.streetGate=point((i%2?50:-140)+float(i%87),(i/2)%32);district.lots.emplace(b.key,b);
        }
        sim.rebuild(s,g,z,district);pop.sync(sim,district);
        for(int j=0;j<n;j+=4){
            Family h;h.id=pop.families.size();h.cars=1;h.couple=true;
            Key k=1+2*(j/100);h.home=k;
            for(int m=0;m<4;m++){
                auto id=pop.create(h,m<2?36:8,m%2,m<2?Married:Child);
                auto &p=pop.people[id];p.lastDay=0;p.lastSearch=0;
                if(m<2){p.work=k+1;pop.places.at(k+1).workers.push_back(id);}
            }
            pop.families.push_back(h);pop.settle(pop.families.back(),k);
        }
        pop.arrived=n;pop.lastArrival=2000;pop.minute=540;
        auto t=chrono::steady_clock::now();
        pop.census(district);
        for(int j=0;j<12;j++){
            sim.advance(s,.25,{850,80,800});sim.advance(s,.25,{850,80,800});
            pop.advance(sim,district,.5,{850,80,800});
        }
        auto dt=chrono::duration<double,milli>(chrono::steady_clock::now()-t).count();
        assert(pop.stats.count==n&&pop.stats.families==n/4&&pop.stats.workers==n/2);
        assert(!sim.agents.empty()&&sim.agents.size()<=1200);
        if(n>=10000)assert(!pop.distant.empty());
        for(auto &a:pop.distant)assert(pop.alive(a.person)&&!a.route.path.empty());
        printf("%d people | %zu moving in detail | %zu aggregated | %.2f ms / 12 city minutes | %zu bytes for resident and family records\n",
            n,sim.agents.size(),pop.distant.size(),dt,n*sizeof(Citizen)+n/4*sizeof(Family));
    }
}
