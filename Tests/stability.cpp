#include "../Core/Projects.hpp"
#include <fstream>
#include <cassert>
#include <cstdio>
using namespace ca;
int main(int argc,char**argv){
    Surface s;traffic::Simulation sim;
    road::Graph g;zone::Grid z;city::District d;
    auto q=[&](float x){return road::onGround(s,{x,0,300});};
    g.add(2,road::route(s,{q(-650),q(-450)},road::Line));
    g.add(0,road::route(s,{q(-450),q(-250)},road::Line));
    z.rebuild(s,g);sim.rebuild(s,g,z,d);
    if(argc>1){
        ifstream stream(argv[1],ios::binary);vector<char> data((istreambuf_iterator<char>(stream)),{});
        auto old=projects::decode(data.data(),data.size());
        assert(old&&old->graph.edges.size()==2&&old->climate.lockedTemp==99);
    }
    for(auto r:regions){
        Surface map(r);metro::Climate climate;climate.configure(map);
        for(int season=0;season<4;season++){
            climate.lockedSeason=season;
            for(int t=1;t<1440*3;t+=5){
                auto a=climate.forecast(t);
                assert(a.season==season&&abs(a.temp-climate.forecast(t-1).temp)<1);
                if(!r.kind&&season==2)assert(a.temp>=9);
            }
        }
        climate.lockedTemp=-40;assert(climate.forecast(500).temp==-40);
    }
    for(int speed:{1,2,3,5,10}){
        life::Population city;city.speed=speed;city.setTime(1439);
        int start=city.minute;
        assert(city.elapsed(.5,false)==0);
        for(int frame=0;frame<60;frame++){
            double dt=city.elapsed(1./30,true),predicted=city.solarHour(dt);
            city.advance(sim,d,dt,{});
            assert(abs(remainder(city.solarHour()-predicted,24.))<1e-7);
        }
        assert(abs(city.minute+city.carry-start-4*speed)<1e-6);
        city.setTime(600);assert(city.solarHour()==10&&city.day()==1);
    }
    auto checkPosts=[&](road::Graph &roads,int node){
        auto id=roads.junctionKey(node);
        for(bool enabled:{true,false,true}){
            roads.signals[id]=enabled;
            road::Geometry mesh(s);mesh.junction(roads,node);
            int lens[3]={};
            for(auto &v:mesh.vertices)if(v.tag.z>=road::Red0&&v.tag.z<=road::Green1)
                ++lens[(int(v.tag.z)-road::Red0)%3];
            for(int count:lens)assert((count>0)==enabled);
        }
    };
    auto mixed=g;checkPosts(mixed,mixed.edges.front().to);
    road::Graph straight;straight.add(0,road::route(s,{q(-650),q(-250)},road::Line));
    int crossing=straight.crossing(q(-450));assert(crossing>=0);checkPosts(straight,crossing);
    int from=-1,to=-1;
    for(int i:sim.net.byEdge[0])if(!sim.net.lanes[i].foot&&!sim.net.lanes[i].next.empty()){
        from=i;to=sim.net.lanes[i].next.front();break;
    }
    assert(from>=0);
    traffic::Agent lead,tail;
    lead.id=1;lead.route={to};lead.goal={to,165};lead.p=sim.net.lanes[to].pos(0);
    tail.id=2;tail.route={from,to};tail.goal=lead.goal;tail.step=traffic::Turning;
    tail.connector=sim.net.turn(from,to,s);tail.p=tail.connector.pos(0);
    sim.agents={lead,tail};sim.index();
    for(int i=0;i<200;i++)sim.step(s,.05f,{},false);
    assert(sim.agents.size()==2);
    printf("lead %.2f tail %.2f\n",sim.agents[0].travelled,sim.agents[1].travelled);
    assert(sim.agents[0].travelled>20&&sim.agents[1].travelled>10);
}
