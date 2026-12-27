#pragma once
#include "../Core/Mobility.hpp"
#include "../Core/Lighting.hpp"
#include <cassert>
#include <cstdio>
#include <chrono>
// Synthetic saturation input is restricted to the regression executable.
struct StressTraffic:ca::traffic::Simulation {
    StressTraffic(){testTraffic=true;}
    void inject(){
        using namespace ca;
        using namespace ca::traffic;
        bool ped=(randomIndex(10)<4||net.entries.size()<2)&&net.walks.size()>1;
        auto &ports=ped?net.walks:net.entries;
        if(ports.size()<2||agents.size()>=min<size_t>(1200,18+net.lanes.size()*4))return;
        auto a=ports[randomIndex(ports.size())],b=ports[randomIndex(ports.size())];
        int kind=int(randomIndex(10));
        if(!ped&&body(kind)<4.96f&&!net.spaces.empty()&&randomIndex(3)==0){
            V target=net.lanes[b.track].pos(b.d);
            float best=180;
            for(auto &sp:net.spaces)if(!sp.owner){
                float cost=flat(sp.p-target);
                if(cost<best){best=cost;b=sp.entry;}
            }
        }
        if(a.site&&a.site==b.site&&b.space<0)return;
        if(flat(net.lanes[a.track].pos(a.d)-net.lanes[b.track].pos(b.d))<8)return;
        launch(a,b,kind);
    }
};
inline void trafficTests(const ca::Surface &s){
    using namespace ca;namespace tr=ca::traffic;namespace rd=ca::road;
    auto p=[&](float x,float z){return rd::onGround(s,{x-430,0,z+300});};
    rd::Editor e;
    auto line=[&](V a,V b,int kind){
        e.kind=kind;e.tap(s,a,3);e.tap(s,b,3);assert(e.commit(s));
    };
    line(p(-120,0),p(120,0),1);line(p(0,-120),p(0,120),1);
    auto &g=e.graph;
    int hub=-1;
    for(int i=0;i<int(g.nodes.size());i++)if(g.eligible(i))hub=i;
    assert(hub>=0&&g.toggleSignal(hub));
    assert(g.rule(hub,g.nodes[hub].edges.front())!=rd::Rule::Signal&&g.toggleSignal(hub));
    assert(g.rule(hub,g.nodes[hub].edges.front())==rd::Rule::Signal);
    for(int i=0;i<280;i++){
        float cycle=.1f*i;
        assert(!(roadAspect(cycle,0)&&roadAspect(cycle,1)));
        if(walkAspect(cycle))assert(!roadAspect(cycle,0)&&!roadAspect(cycle,1));
    }
    assert(roadAspect(8,0)==1&&roadAspect(2,0)==2&&roadAspect(15,0)==0);
    rd::Geometry mesh(s);mesh.streets(g);rd::Illumination light;
    for(auto v:mesh.emitters)light.add(v);
    assert(mesh.emitters.size()>16);
    for(auto v:mesh.vertices){
        assert(isfinite(v.n.y));
        if(v.tag.z==rd::Pavement||v.tag.z==rd::Hub)assert(v.n.y>.9f);
    }
    for(int id:g.nodes[hub].edges){
        auto &edge=g.edges[id];auto path=mesh.trimmed(g,id);
        V end=edge.to==hub?path.back():path.front();
        V axis=g.direction(hub,id);
        assert(fabsf(light.sample(end+axis*.001f)-light.sample(end-axis*.001f))<.001f);
    }
    zone::Grid grid;grid.rebuild(s,g);city::District district;district.reconcile(s,grid);
    StressTraffic sim;sim.rebuild(s,g,grid,district);
    auto &net=sim.net;assert(!net.spaces.empty());
    int in=-1,out=-1;
    for(int i=0;i<int(net.lanes.size());i++){
        auto &lane=net.lanes[i];if(lane.foot||lane.to!=hub||lane.adjacent.empty())continue;
        for(int j:lane.next)if(dot(lane.axis(lane.length()),net.lanes[j].axis(0))>.98f){in=i;out=j;break;}
        if(in>=0)break;
    }
    assert(in>=0&&out>=0);
    auto &l=net.lanes[in];
    assert(sim.launch({in,20},{out,52},tr::Sedan));
    assert(sim.change(0,l.adjacent.front()));assert(sim.agents[0].previous==in);
    sim.agents.clear();sim.index();
    assert(sim.launch({in,l.length()-5},{out,54},tr::Taxi));
    sim.time=l.phase?0:11;
    for(int i=0;i<80;i++)sim.step(s,.05f,p(0,0),false);
    assert(sim.agents.size()==1&&sim.agents[0].step==tr::Travel&&sim.agents[0].speed==0);
    sim.time=l.phase?10:0;
    for(int i=0;i<500;i++)sim.step(s,.05f,p(0,0),false);
    assert(sim.finished&&sim.agents.empty());
    sim.index();
    // Same lane: a leader that has cleared the entrance does not lock the exit.
    sim.time=l.phase?10:0;
    assert(sim.launch({in,l.length()-3},{out,55},tr::Sedan));
    assert(sim.launch({in,l.length()-12},{out,55},tr::Sedan));
    bool convoy=false;
    for(int j=0;j<120;j++){
        sim.step(s,.05f,p(0,0),false);
        if(net.nodes[hub].crossing.size()==2){
            convoy=true;assert(rd::flat(sim.agents[0].p-sim.agents[1].p)>5.f);
        }
    }
    assert(convoy);sim.agents.clear();sim.index();
    // Independent opposing straight paths on the same green.
    int opposite=-1,otherExit=-1;
    for(int i=0;i<int(net.lanes.size());++i){
        auto &q=net.lanes[i];
        if(q.to!=hub||q.foot||dot(q.axis(q.length()),l.axis(l.length()))>-.98f)continue;
        for(int j:q.next)if(dot(q.axis(q.length()),net.lanes[j].axis(0))>.98f){opposite=i;otherExit=j;break;}
    }
    assert(opposite>=0);
    sim.time=l.phase?10:0;
    assert(sim.launch({in,l.length()-3},{out,55},tr::Sedan));
    assert(sim.launch({opposite,net.lanes[opposite].length()-3},{otherExit,55},tr::Sedan));
    bool simultaneous=false;
    for(int i=0;i<80;i++){sim.step(s,.05f,{});simultaneous|=net.nodes[hub].crossing.size()==2;}
    assert(simultaneous);sim.agents.clear();sim.index();
    sim.time=l.phase?0:11;
    assert(sim.launch({in,l.length()-3},{out,55},tr::Sedan));
    sim.agents[0].urgent=true;
    for(int i=0;i<50;i++)sim.step(s,.05f,{});
    assert(sim.agents[0].step==tr::Turning||sim.agents[0].track()==out);
    sim.agents.clear();sim.index();
    {
        rd::Graph street;street.add(0,rd::route(s,{p(-120,0),p(120,0)},rd::Line));
        StressTraffic rescue;rescue.rebuild(s,street,grid,district);
        int lane=-1;for(int j:rescue.net.byEdge[0])if(!rescue.net.lanes[j].foot){lane=j;break;}
        assert(lane>=0&&rescue.launch({lane,50},{lane,160},tr::Sedan));
        rescue.agents[0].disabled=true;rescue.agents[0].speed=0;
        assert(rescue.launch({lane,12},{lane,180},tr::Van));rescue.agents[1].urgent=true;
        {
            auto extended=rescue;
            extended.agents[0].distance=88;
            auto &roadLane=extended.net.lanes[lane];
            extended.agents[0].p=roadLane.pos(88);
            extended.index();
            auto &ev=extended.agents[1];
            ev.wait=29;extended.passQueue(ev,roadLane,180);assert(ev.contraflow<0);
            ev.wait=30;extended.passQueue(ev,roadLane,180);assert(ev.contraflow>=0);
        }
        bool passed=false;
        for(int j=0;j<320&&rescue.agents.size()==2;j++){
            rescue.step(s,.05f,{});
            if(rescue.agents.size()==2){
                auto &v=rescue.agents[1];assert(rd::flat(v.p-rescue.agents[0].p)>2.1f);
                passed|=v.distance>76&&v.contraflow<0;
            }
        }
        assert(passed);
    }
    auto sp=net.spaces.front();
    assert(sim.launch({sp.entry.track,0},sp.entry,tr::Compact));
    for(int i=0;i<1350;i++)sim.step(s,.05f,p(0,0),false);
    assert(sim.arrivals&&sim.departures&&sim.walkTrips&&net.spaces.front().owner==0);
    int maxWait=0;
    auto begin=chrono::steady_clock::now();
    for(int i=0;i<2800;i++){
        if(i%2==1)sim.inject();
        sim.step(s,.065f,p(0,0));maxWait=max(maxWait,sim.stats.queued);
        for(auto &a:sim.agents){
            if(!a.foot&&i%4==0)for(auto &b:sim.agents)if(!b.foot&&a.id<b.id&&rd::flat(a.p-b.p)<9){
                auto box=[](const tr::Agent &q){
                    return zone::Box{q.p,q.heading,q.length()*.48f,q.kind==tr::Bike?.25f:q.kind==tr::Lorry?1.15f:.91f};
                };
                assert(!zone::overlap(box(a),box(b)));
            }
            assert(a.speed>=0&&a.speed<=net.lanes[a.track()].limit+.2f&&isfinite(a.p.x));
            if(a.step==tr::Travel&&a.previous<0)assert(rd::flat(a.p-net.lanes[a.track()].pos(a.distance))<.15f);
            if(a.foot)assert(net.lanes[a.track()].foot);
        }
    }
    auto end=chrono::steady_clock::now();
    assert(maxWait>=3&&sim.stats.walking&&sim.stats.moving&&sim.stops>0&&sim.changes>1);
    auto count=sim.agents.size();auto loads=net.heat;
    tr::Actors models;Orbit orbit{-430,300,0,1.24f,226};
    models.collect(sim,orbit.frame(s,2));
    assert(sim.stats.drawCars>0&&sim.stats.drawPeople>0);
    // Camera frustum and adaptive visibility must not drop an enabled class
    // completely when drawable size changes on a landscape device.
    sim.settings.factor=.30f;
    for(float scale:{.6f,.8f,1.f}){
        models.collect(sim,orbit.frame(s,roundf(2556*scale)/roundf(1179*scale)));
        assert(sim.stats.drawCars>0&&sim.stats.drawPeople>0&&sim.agents.size()==count&&net.heat==loads);
    }
    sim.settings.cars=10;sim.settings.people=sim.settings.parked=0;models.collect(sim,orbit.frame(s,2));
    assert(sim.stats.drawPeople==0&&sim.stats.drawParked==0&&sim.agents.size()==count&&net.heat==loads);
    sim.settings.measure(14);assert(sim.settings.factor<1);
    for(int mode=0;mode<4;mode++){sim.settings.mode=mode;sim.advance(s,.15f,p(0,0));}
    printf("Traffic | %zu agents | %d completed | %d changes | %d parked | %d peak queue | %.1f ms for 2800 ticks\n",
        count,sim.finished,sim.changes,sim.arrivals,maxWait,chrono::duration<double,milli>(end-begin).count());
    for(int k=0;k<10;k++){
        tr::Agent a;a.kind=k;
        for(int lod=0;lod<3;lod++){tr::Actors draw;draw.automobile(a,lod,3);assert(draw.shapes[0].size()>1);}
    }
    assert(e.undo(s));grid.rebuild(s,g);district.reconcile(s,grid);sim.rebuild(s,g,grid,district);
    assert(!sim.agents.empty());
    for(auto &a:sim.agents){assert(!a.route.empty());for(int t:a.route)assert(t>=0&&t<int(net.lanes.size()));}
    for(int i=0;i<400;i++)sim.step(s,.1f,p(0,0));
    for(auto &a:sim.agents)for(int track:a.route)assert(net.lanes[track].edge<int(g.edges.size()));
    rd::Graph one;one.add(3,rd::route(s,{p(0,0),p(85,0)},rd::Line));
    net.build(s,one);
    assert(net.route({0,45},{0,2}).empty()&&!net.route({0,2},{0,45}).empty());
    rd::Graph block;vector<V> square={p(-48,-48),p(48,-48),p(48,48),p(-48,48)};
    for(int i=0;i<4;i++)assert(block.join(0,rd::route(s,{square[i],square[(i+1)%4]},rd::Line),s));
    grid.rebuild(s,block);district.reconcile(s,grid);int interior=0;
    for(auto &plot:grid.plots)if(rd::flat(plot.center-p(0,0))<39)interior++;
    assert(interior>20);
    city::Placement choose;choose.choice={4,3,1,0};
    for(auto &plot:grid.plots){choose.aim(plot.center,s,grid,district,block);if(choose.valid)break;}
    assert(choose.valid&&choose.preview.area()==256);
    auto key=choose.preview.key;assert(choose.commit(grid));district.reconcile(s,grid);
    assert(district.lots.count(key));auto &built=district.lots.at(key);
    assert(built.kind==city::Family&&built.design.tone==3&&built.design.rotation==1);
    choose.aim(choose.last,s,grid,district,block);assert(!choose.valid);
    assert(grid.undo());district.reconcile(s,grid);assert(district.lots.empty());
    assert(grid.redo());district.reconcile(s,grid);assert(district.lots.count(key));
    grid.setUse(zone::Use::House);grid.selected.model=2;
    for(int i=0;i<int(grid.plots.size());i++)if(grid.plots[i].use==zone::Use::Vacant)grid.choose(i);
    assert(grid.apply());district.reconcile(s,grid);
    for(auto &item:district.lots)if(item.first!=key)assert(item.second.kind==city::Bungalow&&item.second.style==2);
    for(int id=0;id<city::Count*4;id++){
        choose.choice.model=id;auto a=choose.sample();
        assert(a.kind==id/4&&a.style==id%4);
        for(int r=0;r<4;r++){
            a.design.rotation=r;city::Kit kit;kit.build(a,0);
            for(auto &list:kit.parts)for(auto &part:list){
                assert(isfinite(part.scale.y)&&part.scale.y>0);
                assert(fabsf(part.base.x)+part.scale.z*.5f<=a.width*.5f+.001f||r%2==0);
                assert(fabsf(part.base.z)+part.scale.x*.5f<=a.width*.5f+.001f||r%2==0);
            }
        }
    }
    for(float level:{0.f,-12.f}){
        rd::Editor crossing;crossing.level=level;float x=Surface::river(0);
        crossing.tap(s,{x-185,0,0},3);crossing.tap(s,{x+185,0,0},3);
        assert(crossing.commit(s));tr::Network network;network.build(s,crossing.graph);
        auto &lane=network.lanes.front();
        assert(network.route({0,3},{0,lane.length()-3}).size()==1);
        assert(level==0?lane.pos(lane.length()*.5f).y>5:lane.pos(lane.length()*.5f).y< -8);
    }
    rd::Editor ring;ring.mode=rd::Circle;ring.tap(s,p(0,0),3);assert(ring.commit(s));
    tr::Network circular;circular.build(s,ring.graph);
    for(auto &lane:circular.lanes)if(!lane.foot)assert(!lane.next.empty());
    printf("OK | 216 catalogue variants, 4 orientations, manual and selected lots, street lighting, lane routes, signal phases, density and parking\n");
}
