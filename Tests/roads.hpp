#pragma once
#include "../Core/RoadMesh.hpp"
#include <cassert>
#include <cstdio>
inline void roadTests(const ca::Surface &s){
    using namespace ca;
    namespace rd=ca::road;
    auto p=[&](float x,float z){return rd::onGround(s,{-430+x,0,300+z});};
    V a=p(-80,0),b=p(80,0),c=p(0,-80),d=p(0,80),o=p(0,0);
    auto checkGraph=[](const rd::Graph &g){
        for(size_t i=0;i<g.edges.size();i++){
            auto &e=g.edges[i];
            assert(rd::flat(e.path.front()-g.nodes[e.from].p)<.01f&&rd::flat(e.path.back()-g.nodes[e.to].p)<.01f);
            for(int j:{e.from,e.to}){
                auto &adj=g.nodes[j].edges;assert(find(adj.begin(),adj.end(),int(i))!=adj.end());
            }
            int n=0;
            for(auto &lane:e.lanes){
                if(lane.foot)continue;
                n++;
                assert(lane.width>0&&fabsf(lane.offset)<rd::types[e.type].width/2);
                assert((lane.from==e.from&&lane.to==e.to)||(!rd::types[e.type].oneWay&&lane.from==e.to&&lane.to==e.from));
            }
            assert(n==rd::types[e.type].lanes);
        }
    };
    for(int kind=0;kind<9;kind++){
        rd::Editor e;e.kind=kind;
        e.tap(s,a,3);e.tap(s,b,3);
        if(e.error)fprintf(stderr,"type %d %s\n",kind,e.error);
        assert(e.ready()&&e.cost==lroundf(e.length*rd::types[kind].rate)&&e.length>=160);
        assert(e.graph.edges.empty()&&e.commit(s));checkGraph(e.graph);
        assert(e.graph.nodes.size()==2&&e.graph.edges.size()==1);
        rd::Geometry mesh(s);mesh.streets(e.graph);
        assert(mesh.vertices.size()>30&&!mesh.batches.empty()&&mesh.indices.size()%3==0);
        for(auto i:mesh.indices)assert(i<mesh.vertices.size());
        bool lamp=false;
        for(auto &v:mesh.vertices){
            assert(std::isfinite(v.p.y)&&std::isfinite(v.n.x));
            if(int(v.tag.z)==rd::Bulb)lamp=true;
            if(int(v.tag.z)==rd::Pavement)assert(fabsf(v.p.y-s.ground(v.p.x,v.p.z)-.145f)<.002f);
        }
        assert(lamp==rd::types[kind].lights);
        assert(rd::Clearance(e.graph).covered(o.x,o.z));
        assert(e.undo(s)&&e.graph.edges.empty());
    }
    rd::Editor e;e.tap(s,a,3);e.tap(s,b,3);assert(e.commit(s));
    e.tap(s,a,3);e.tap(s,b,3);assert(!e.commit(s));e.reset();
    e.tap(s,c,3);e.tap(s,d,3);assert(e.commit(s));checkGraph(e.graph);
    assert(e.graph.nodes.size()==5&&e.graph.edges.size()==4);
    int joint=0;for(auto &n:e.graph.nodes)joint+=n.edges.size()==4;assert(joint==1);
    assert(e.undo(s)&&e.graph.edges.size()==1);
    e.tap(s,c,3);e.tap(s,p(2,1),3);assert(e.commit(s));
    assert(e.graph.edges.size()==3&&e.graph.nodes.size()==4);checkGraph(e.graph);
    e.mode=rd::Replace;e.kind=3;e.tap(s,c,3);assert(e.commit(s));checkGraph(e.graph);
    e.mode=rd::Remove;e.tap(s,c,3);assert(e.cost==0&&e.commit(s)&&e.graph.edges.size()==2);
    assert(e.undo(s)&&e.graph.edges.size()==3);assert(e.undo(s)&&e.graph.edges.back().type==0);
    for(auto mode:{rd::Free,rd::Chain,rd::Curve}){
        rd::Editor draft;draft.mode=mode;
        draft.tap(s,a,2);draft.tap(s,p(0,39),2);draft.tap(s,b,2);
        assert(draft.ready()&&draft.length>160);
        rd::Geometry mesh(s);mesh.preview(draft,4);
        for(auto i:mesh.indices)assert(i<mesh.vertices.size());
        assert(draft.commit(s));checkGraph(draft.graph);
        assert(draft.graph.edges.size()==(mode==rd::Chain?2:1));
    }
    rd::Editor tool;tool.grid=true;tool.tap(s,p(2,2),3);
    assert(fmodf(tool.points[0].x,8)==0&&fmodf(tool.points[0].z,8)==0);
    tool.grid=false;tool.angles=true;tool.tap(s,p(60,3),3);
    assert(tool.points[1].z==tool.points[0].z);tool.undo(s);assert(tool.points.size()==1);
    tool.reset();tool.tap(s,{Surface::river(0),0,0},2);tool.tap(s,b,2);
    assert(!tool.ready()&&!tool.commit(s));
    rd::Editor grid;
    grid.snapRoad=false;
    for(int i=-60;i<=60;i+=20){
        grid.tap(s,p(i,-80),2);grid.tap(s,p(i,80),2);assert(grid.commit(s));
    }
    for(int i=-60;i<=60;i+=20){
        grid.tap(s,p(-80,i),2);grid.tap(s,p(80,i),2);assert(grid.commit(s));
    }
    checkGraph(grid.graph);
    assert(grid.graph.nodes.size()==77&&grid.graph.edges.size()==112);
    rd::Geometry city(s);city.streets(grid.graph);
    size_t count=0;
    for(auto &batch:city.batches){
        assert(batch.first==count&&batch.radius>0);
        count+=batch.count;
    }
    assert(count==city.indices.size());
    for(auto i:city.indices)assert(i<city.vertices.size());
    printf("Road test | %zu nodes, %zu edges, %zu triangles\n",grid.graph.nodes.size(),grid.graph.edges.size(),count/3);
    for(int i=0;i<14;i++)assert(grid.undo(s));
    assert(grid.graph.edges.empty()&&grid.graph.nodes.empty());
    Orbit cam;cam.x=o.x;cam.z=o.z;cam.pitch=1.25f;
    auto hit=rd::pick(s,cam.frame(s,2.1f),.5f,.5f);
    assert(hit&&rd::flat(*hit-o)<3);
    puts("OK | 9 profiles, mesh, terrain, graph, 4 tools, snapping, water, editing, undo");
}
