#include "../Core/Projects.hpp"
#include "../Core/Mobility.hpp"
#include <cassert>
#include <cstdio>
using namespace ca;
int main(int argc,char **argv){
 Surface s; auto q=[&](float x){return road::onGround(s,{x,0,300});};
 for(auto kinds:{pair{2,2},pair{1,2},pair{2,1},pair{0,1},pair{1,0}}){
  road::Graph g;g.add(kinds.first,road::route(s,{q(-650),q(-450)},road::Line));
  g.add(kinds.second,road::route(s,{q(-450),q(-250)},road::Line));
  traffic::Simulation sim;zone::Grid z;city::District d;sim.rebuild(s,g,z,d);
  auto &n=sim.net;int hub=g.edges[0].to;
  for(int i:n.byEdge[0]){
   auto &l=n.lanes[i];if(l.foot||l.to!=hub||l.next.empty())continue;
   int best=l.next.front();
   for(int j:l.next)if(abs(n.lanes[j].offset-l.offset)<abs(n.lanes[best].offset-l.offset))best=j;
   assert(sim.launch({i,l.length()-5},{best,115},traffic::Sedan));
  }
  if(kinds.first==2&&kinds.second==2)for(auto &v:sim.agents)v.speed=10;
  int peak=0;float fastest=0;
  for(int t=0;t<300;t++){
   sim.step(s,.04f,{},false);int count=0;
   for(auto &a:sim.agents)if(a.step==traffic::Turning){++count;fastest=max(fastest,a.speed);}
   peak=max(peak,count);
  }
  printf("%d -> %d simultaneous %d, speed %.2f, passed %u\n",kinds.first,kinds.second,peak,fastest,n.nodes[hub].passed);
  assert(n.nodes[hub].passed==unsigned(kinds.first+1));
  if(kinds.first==2&&kinds.second==2)assert(peak==3);
  if(kinds.first==1&&kinds.second==2)assert(fastest>7);
 }
 {
  road::Graph g;g.add(0,road::route(s,{q(-650),q(-250)},road::Line));
  int hub=g.crossing(q(-450));assert(hub>=0);
  auto key=g.junctionKey(hub);g.programs[key].green=22;
  auto state=make_unique<projects::State>();state->graph=g;
  state->trafficSim.rebuild(s,g,state->zones,state->district);
  auto bytes=projects::encode(*state);auto copy=projects::decode(bytes.data(),bytes.size());
  assert(copy&&copy->graph.signals.at(key)&&copy->graph.programs.at(key).green==22);
  traffic::Junction j;j.plan=copy->graph.programs.at(key);
  j.plan.setDuration(584,8);j.plan.setDuration(582,3);j.plan.setDuration(581,32);
  assert(j.plan.red()==32&&j.period()==57);
  int green=0,amber=0,red=0,walk=0;
  for(int t=0;t<57;++t){
   float p=j.phaseTime(t+.1f);int a=roadAspect(p,0),b=roadAspect(p,1);
   assert(!(a&&b));assert(!walkAspect(p)||(!a&&!b));
   green+=a==2;amber+=a==1;red+=!a;walk+=walkAspect(p);
  }
  assert(green==22&&amber==3&&red==32&&walk==8);
  road::Geometry mesh(s);mesh.junction(copy->graph,hub);
  auto lamps=[](auto &m){return count_if(m.vertices.begin(),m.vertices.end(),[](auto &v){return v.tag.z==road::Red0;});};
  assert(lamps(mesh)>=4*24&&!mesh.batches.empty());
  copy->graph.signals[key]=false;road::Geometry off(s);off.junction(copy->graph,hub);assert(!lamps(off));
  assert(copy->graph.crossing(q(-450))==hub&&copy->graph.signals.at(key));
 }
 {
  road::Editor editor;
  auto line=[&](V start,V end){editor.kind=2;editor.tap(s,start,3);editor.tap(s,end,3);assert(editor.commit(s));};
  line(q(-550),q(-310));
  line(road::onGround(s,{-430,0,180}),road::onGround(s,{-430,0,420}));
  auto &g=editor.graph;traffic::Simulation sim;zone::Grid z;city::District d;
  sim.rebuild(s,g,z,d);auto &n=sim.net;int hub=-1;
  for(int i=0;i<int(g.nodes.size());i++)if(g.eligible(i))hub=i;
  assert(hub>=0);
  for(int i=0;i<int(n.lanes.size());i++){
   auto &l=n.lanes[i];if(l.foot||l.to!=hub||l.phase)continue;
   for(int j:l.next)if(dot(l.axis(l.length()),n.lanes[j].axis(0))>.98f&&abs(n.lanes[j].offset-l.offset)<.1f){
    assert(sim.launch({i,l.length()-6},{j,70},traffic::Sedan));
    break;
   }
  }
  assert(sim.agents.size()==6);int peak=0;
  for(int i=0;i<160;i++){
   sim.step(s,.04f,{},false);int count=0;
   for(auto &v:sim.agents)if(v.step==traffic::Turning)count++;
   peak=max(peak,count);
  }
  printf("Six parallel and opposing approaches: %d simultaneously\n",peak);assert(peak==6);
 }
 {
  road::Editor e;
  auto line=[&](V a,V b){e.kind=2;e.tap(s,a,3);e.tap(s,b,3);assert(e.commit(s));};
  line(q(-730),q(-130));
  line(road::onGround(s,{-430,0,170}),road::onGround(s,{-430,0,430}));
  auto &g=e.graph;traffic::Simulation sim;zone::Grid z;city::District d;
  int h=-1;for(int i=0;i<int(g.nodes.size());++i)if(g.eligible(i))h=i;
  assert(h>=0);auto key=g.junctionKey(h);g.programs[key].green=80;
  sim.rebuild(s,g,z,d);auto &n=sim.net;
  for(int i=0;i<int(n.lanes.size());++i){
   auto &l=n.lanes[i];if(l.foot||l.to!=h||l.phase)continue;
   for(int j:l.next)if(dot(l.axis(l.length()),n.lanes[j].axis(0))>.99f&&abs(n.lanes[j].offset-l.offset)<.1f){
    for(int a=0;a<5;++a){
     assert(sim.launch({i,l.length()-15-23*a},{j,105},traffic::Sedan));
     sim.agents.back().speed=11;
    }
    break;
   }
  }
  int count=int(sim.agents.size());assert(count==30);
  {
    auto obstruction=sim;auto &first=obstruction.agents.front();
    int lane=first.next();auto lead=first;
    lead.id=99999;lead.route={lane};lead.hop=0;lead.speed=0;lead.disabled=true;
    lead.p=n.lanes[lane].pos(3);lead.distance=3;
    obstruction.agents.push_back(lead);obstruction.index();
    assert(!obstruction.exitSpace(obstruction.agents.front(),1.45f));
    assert(obstruction.exitSpace(obstruction.agents.at(5),1.45f));
  }
  float slow=100;int peak=0;
  for(int t=0;t<450&&n.nodes[h].passed<30;t++){
   sim.step(s,.04f,{},false);int current=0;
   for(auto &a:sim.agents){
    if(a.step==traffic::Turning)++current;
    if(a.step==traffic::Turning||a.next()>=0)slow=min(slow,a.speed);
   }
   peak=max(peak,current);
  }
  printf("Stream: %u/%d entered, %d inside, minimum %.2f m/s\n",n.nodes[h].passed,count,peak,slow);
  assert(n.nodes[h].passed==30&&slow>8);
 }
 for(int count:{1,3,10,20,40}){
  road::Graph g;g.add(2,road::route(s,{q(-850),q(-260)},road::Line));
  traffic::Simulation sim;zone::Grid z;city::District d;sim.rebuild(s,g,z,d);
  vector<int> lanes;for(int i:sim.net.byEdge[0])if(!sim.net.lanes[i].foot&&sim.net.lanes[i].from==g.edges.front().from)lanes.push_back(i);
  assert(lanes.size()==3);
  for(int i=0;i<count;i++){
   int lane=lanes[i%3];assert(sim.launch({lane,10.f+25*(i/3)},{lane,500},traffic::Sedan));
  }
  for(int i=0;i<40;i++)sim.step(s,.05f,{},false);
  int moving=0;for(auto &v:sim.agents)moving+=v.speed>1;
  printf("Flow: %d of %d moving\n",moving,count);assert(moving==count);
  if(count==40){
   sim.agents[0].disabled=true;sim.agents[0].speed=0;sim.measure();
   assert(sim.conditions[0].obstruction&&sim.net.heat[0]==1);
  }
 }
 for(float rise:{-20.f,0.f,22.f})for(int kind:{traffic::Sedan,traffic::Bus,traffic::Lorry,traffic::Fire}){
  traffic::Network n;n.lanes.resize(1);n.lanes[0].add({0,60,0});n.lanes[0].add({100,60+rise,0});
  traffic::Agent a;a.route={0};a.kind=kind;a.distance=50;
  auto dir=traffic::Actors::chassis(a,n);assert(abs(dir.y/dir.x-rise/100)<.001f);
  traffic::Actors actor;actor.face(n.lanes[0].pos(50),dir);
  assert(abs(dot(actor.front,actor.up))<.001f&&actor.up.y>.9f);
  a.p=n.lanes[0].pos(50);a.heading=dir;
  actor.automobile(a,0,3,&n,&s);
  for(auto &batch:actor.shapes)for(auto &part:batch)assert(isfinite(part.origin.y)&&isfinite(part.z.x));
 }
 {
  road::Graph g;g.add(0,road::route(s,{q(-650),q(-450)},road::Line));money::Economy bank;bank.begin(money::Normal);
  utility::System u;auto cost=u.retrofitCost(g,bank,7);assert(cost>0);
  assert(!u.retrofit(g,bank,7,cost+1));assert(u.retrofit(g,bank,7,cost));
  assert(g.edges.front().services==7&&u.retrofitCost(g,bank,7)==0);
 }
 PlayTime t;t.open();int today=50000;
 for(int speed:{1,2,3,5,10})t.add(60,today-1,speed,true,false);
 t.add(10,today,0,false,true);t.open();t.add(20,today,1,false,false);
 assert(t.valid()&&t.period(today,1)==30&&t.period(today,7)==330&&t.total==330);
 assert(t.previous==310&&t.longest==310&&t.current==20&&t.launches==2&&t.active==320&&t.paused==10&&t.speeds[4]==60);
 auto state=make_unique<projects::State>();state->played=t.total;state->play=t;
 auto bytes=projects::encode(*state);auto saved=projects::decode(bytes.data(),bytes.size());
 assert(saved&&saved->play.days==t.days&&saved->play.total==330&&saved->play.launches==2);
 bytes.back()^=1;assert(!projects::decode(bytes.data(),bytes.size()));
 if(argc>1){
  auto f=fopen(argv[1],"rb");assert(f);fseek(f,0,SEEK_END);bytes.resize(ftell(f));rewind(f);
  assert(fread(bytes.data(),1,bytes.size(),f)==bytes.size());fclose(f);
  saved=projects::decode(bytes.data(),bytes.size());assert(saved&&saved->play.total==123);saved->prepareTerrain();assert(saved->prepared->land.vertices.size());
 }
}
