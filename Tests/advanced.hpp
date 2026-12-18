#pragma once
#include "../Core/RoadMesh.hpp"
#include <cassert>
#include <cstdio>
inline void advanced(const ca::Surface &s){
    using namespace ca;
    namespace rd=ca::road;
    auto p=[&](float x,float z){return rd::onGround(s,{-430+x,0,300+z});};
    auto connected=[](const rd::Graph &g){
        assert(!g.nodes.empty());
        vector<bool> mark(g.nodes.size());mark[0]=true;
        for(size_t k=0;k<mark.size();k++)for(auto &e:g.edges)if(mark[e.from]||mark[e.to])mark[e.from]=mark[e.to]=true;
        for(bool m:mark)assert(m);
    };
    auto material=[&](const rd::Graph &g,rd::Material mat){
        rd::Geometry mesh(s);mesh.streets(g);
        for(auto index:mesh.indices)assert(index<mesh.vertices.size());
        bool seen=false;
        for(auto &v:mesh.vertices){
            assert(isfinite(v.p.x)&&isfinite(v.p.y)&&isfinite(v.p.z));
            seen|=int(v.tag.z)==int(mat);
        }
        return seen;
    };
    for(auto mode:{rd::Clover,rd::Diamond,rd::Trumpet}){
        rd::Editor e;e.mode=mode;e.tap(s,p(0,0),3);
        assert(e.ready()&&e.commit(s));
        connected(e.graph);assert(material(e.graph,rd::Concrete));
        assert(e.graph.edges.size()>6);
        for(auto &n:e.graph.nodes)assert(rd::flat(n.p-p(0,0))>1);
        assert(e.undo(s)&&e.graph.edges.empty());
    }
    rd::Editor e;
    e.tap(s,p(-95,0),3);e.tap(s,p(95,0),3);assert(e.commit(s));
    e.kind=1;e.tap(s,p(0,-95),3);e.tap(s,p(0,95),3);assert(e.commit(s));
    assert(material(e.graph,rd::Paint));bool signal=false;
    for(size_t j=0;j<e.graph.nodes.size();j++)for(auto t:e.graph.turns(int(j)))signal|=t.rule==rd::Rule::Signal;
    assert(signal);
    for(int k=0;k<4;k++){
        e.mode=rd::Circle;e.ringSize=k;e.tap(s,p(0,0),5);
        if(e.error)fprintf(stderr,"ring %d: %s\n",k,e.error);
        assert(e.ready()&&e.commit(s));connected(e.graph);
        int rings=0;for(auto &edge:e.graph.edges)rings+=edge.ring;
        assert(rings==4&&e.graph.edges.size()==8);assert(e.undo(s));
    }
    e.mode=rd::Line;assert(e.undo(s));
    e.level=8;e.kind=0;e.tap(s,p(0,-105),3);e.tap(s,p(0,105),3);
    assert(e.commit(s)&&e.graph.edges.size()==2);assert(material(e.graph,rd::Concrete));
    assert(e.undo(s));e.level=-9;e.tap(s,p(0,-105),3);e.tap(s,p(0,105),3);
    assert(e.commit(s)&&e.graph.edges.size()==2);assert(material(e.graph,rd::Roof));
    assert(e.undo(s));e.level=0;e.mode=rd::Parallel;e.offset=-26;
    e.tap(s,p(0,0),4);assert(e.commit(s)&&e.graph.edges.size()==2);
    assert(fabsf(e.graph.edges.back().path[0].z-274)<.05f);
    for(float level:{0.f,-12.f}){
        rd::Editor river;river.level=level;float x=Surface::river(0);
        river.tap(s,{x-185,0,0},3);river.tap(s,{x+185,0,0},3);
        assert(river.ready()&&river.automatic==(level==0));assert(river.commit(s));
        assert(material(river.graph,level<0?rd::Roof:rd::Concrete));
    }
    rd::Editor branch;
    branch.kind=3;branch.tap(s,p(-90,0),2);branch.tap(s,p(90,0),2);assert(branch.commit(s));
    branch.kind=0;branch.tap(s,p(0,0),3);branch.tap(s,p(56,72),2);assert(branch.commit(s));
    connected(branch.graph);
    bool yield=false;
    for(size_t i=0;i<branch.graph.nodes.size();i++){
        auto &n=branch.graph.nodes[i];if(n.edges.size()==3){
            for(auto transition:branch.graph.turns(int(i))){
                const auto &src=branch.graph.edges[transition.inEdge];
                const auto &dst=branch.graph.edges[transition.outEdge];
                assert(src.lanes[transition.inLane].to==int(i)&&dst.lanes[transition.outLane].from==int(i));
                assert(src.lanes[transition.inLane].foot==dst.lanes[transition.outLane].foot);
                yield|=transition.rule==rd::Rule::Yield;
            }
        }
    }
    assert(yield);
    rd::Editor ramps;ramps.level=8;ramps.tap(s,p(-96,0),3);ramps.tap(s,p(96,0),3);assert(ramps.commit(s));
    ramps.level=0;ramps.tap(s,p(0,0),3);ramps.tap(s,p(0,95),3);assert(ramps.commit(s));
    connected(ramps.graph);assert(ramps.graph.edges.size()==3);
    auto keep=ramps.graph.edges.front().uid;
    ramps.tap(s,p(-90,-55),3);ramps.tap(s,p(-20,-55),3);assert(ramps.commit(s));
    assert(ramps.graph.edges.front().uid==keep);
    rd::Editor low;low.level=2;low.tap(s,p(-90,0),2);low.tap(s,p(90,0),2);assert(low.commit(s));
    low.level=0;low.tap(s,p(0,-90),3);low.tap(s,p(0,90),3);
    assert(low.error&&!low.commit(s)&&low.graph.edges.size()==1);
    rd::Editor spline;spline.mode=rd::Complex;
    for(V v:{p(-90,0),p(-36,20),p(25,-10),p(96,8)})spline.tap(s,v,3);
    assert(spline.ready());float old=spline.length;
    spline.movePoint(s,1,p(-30,30),3);assert(spline.ready()&&fabsf(spline.length-old)>1);
    spline.continuous=true;assert(spline.commit(s)&&spline.points.size()==1);
    puts("OK | levels, river, underground, roundabouts, turns, templates, offset and controls");
}
