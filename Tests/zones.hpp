#pragma once
#include "../Core/RoadMesh.hpp"
#include "../Core/Zoning.hpp"
#include <chrono>
#include <cstdio>
#include <cassert>
inline void zoningTests(const ca::Surface &s){
    using namespace ca;
    namespace rd=ca::road;
    namespace zn=ca::zone;
    auto p=[&](float x,float z){return rd::onGround(s,{-430+x,0,300+z});};
    auto straight=[&](V a,V b){return rd::route(s,{a,b},rd::Line);};
    rd::Graph g;V a=p(-80,0),b=p(80,0);
    assert(g.join(0,straight(a,b),s));
    assert(!g.join(0,straight(b,a),s));
    assert(!g.join(1,straight(p(-70,4),p(60,4)),s));
    assert(!g.join(0,straight(p(-40,0),p(120,0)),s));
    rd::Editor touch;touch.graph=g;
    V end=touch.snap(s,p(0,5),2);assert(rd::flat(end-p(0,0))<.01f);
    assert(touch.graph.join(1,straight(p(0,80),end),s));
    assert(touch.graph.edges.size()==3&&touch.graph.nodes.size()==4);
    zn::Grid z;z.rebuild(s,g);
    printf("frontage %zu cells\n",z.plots.size());
    assert(z.plots.size()==240);
    auto verify=[&](){
        assert(z.byKey.size()==z.plots.size());
        for(int k=0;k<int(z.plots.size());k++){
            auto &x=z.plots[k];
            assert(x.area==64&&x.width==8&&x.length==8&&x.depth<=6&&zn::buildable(s,x));
            assert(z.pick(x.center)==k);
            z.nearby(x.center,12,[&](int j){
                if(k!=j)assert(!zn::overlap(zn::box(x),zn::box(z.plots[j])));
            });
            if(x.depth>1)assert(z.byKey.count(x.key-1));
        }
    };
    verify();auto point=z.plots[1].center;
    for(int u=1;u<=11;u++){
        z.setUse(zn::Use(u));z.preview(point,g);assert(z.area()==64);assert(z.apply());
        assert(z.plots[1].use==zn::Use(u)&&z.plots[1].density==zn::catalog[u].density);
    }
    assert(z.plots[1].groundUse()==zn::Sector::Commerce&&z.plots[1].upperUse()==zn::Sector::Housing);
    z.toggleErase();z.preview(point,g);assert(z.apply());assert(z.plots[1].use==zn::Use::Vacant);
    assert(z.undo()&&z.plots[1].use==zn::Use::Mixed);z.toggleErase();
    z.selectTool(zn::Brush);z.brush=2;z.preview(point,g);assert(z.area()>64);
    z.selectTool(zn::Rectangle);z.preview(point,g);z.preview(point+V{24,0,0},g);assert(z.area()==4*64);
    z.selectTool(zn::Block);z.preview(point,g);assert(z.area()==120*64);
    z.selectTool(zn::Frontage);z.preview(p(0,0),g);z.setBanks(1);assert(z.area()==120*64);
    assert(z.apply()&&z.pick(point)<0&&!z.plots[1].access);
    z.rebuild(s,g);assert(!z.plots[1].access&&z.undo()&&z.pick(point)==1);
    z.preview(p(0,0),g);z.setBanks(0);assert(z.apply()&&z.pick(point)<0);
    assert(z.undo());
    auto original=z.plots[1].key;
    assert(g.join(1,straight(p(0,-80),p(0,80)),s));
    assert(g.edges.size()==4&&g.nodes.size()==5);
    z.rebuild(s,g);verify();
    assert(z.byKey.count(original)&&z.plots[z.byKey.at(original)].use==zn::Use::Mixed);
    assert(z.pick(p(0,0))<0);
    rd::Graph empty;z.rebuild(s,empty);assert(z.plots.empty());
    for(int type:{4,5,6,8}){
        rd::Graph prohibited;prohibited.add(type,straight(a,b));z.rebuild(s,prohibited);assert(z.plots.empty());
    }
    for(float height:{-10.f,10.f}){
        auto line=straight(a,b);for(auto &v:line)v.y+=height;
        rd::Graph grade;grade.add(0,line);z.rebuild(s,grade);assert(z.plots.empty());
    }
    V water{Surface::river(0),0,0};
    rd::Graph wet;wet.add(0,straight(water-V{8,0,0},water+V{8,0,0}));z.rebuild(s,wet);
    assert(z.plots.empty());
    rd::Graph curve;
    auto arc=rd::route(s,{a,p(0,48),b},rd::Curve);
    assert(curve.join(0,arc,s));assert(!curve.join(0,arc,s));z.rebuild(s,curve);
    printf("curve %zu cells\n",z.plots.size());assert(z.plots.size()>45);verify();
    assert(curve.join(2,straight(p(0,-82),p(0,84)),s));
    assert(curve.nodes.size()==5&&curve.edges.size()==4);z.rebuild(s,curve);verify();
    rd::Geometry mesh(s);mesh.streets(curve);
    for(auto &v:mesh.vertices)assert(isfinite(v.p.y));
    // For convex and reflex street corners each asphalt fan must sweep
    // forward exactly once. A chord across a reflex sector folds triangles.
    auto checkHub=[&](const rd::Graph &network){
        for(int j=0;j<int(network.nodes.size());j++){
            auto &node=network.nodes[j];if(node.edges.size()<2)continue;
            rd::Geometry m(s);m.junction(network,j);
            double sweep=0;
            for(size_t t=0;t<m.indices.size();t+=3){
                auto &v=m.vertices[m.indices[t]];
                if(v.tag.z!=rd::Hub||rd::flat(v.p-node.p)>.0001f)continue;
                V u=m.vertices[m.indices[t+1]].p-node.p,w=m.vertices[m.indices[t+2]].p-node.p;
                float angle=atan2f(rd::det(u,w),dot(rd::horizontal(u),rd::horizontal(w)));
                assert(angle>-.0001f);sweep+=angle;
            }
            if(node.edges.size()==2&&network.edges[node.edges[0]].type!=network.edges[node.edges[1]].type&&
                dot(network.direction(j,node.edges[0]),network.direction(j,node.edges[1]))<-.12f){
                // A loft has no centre fan. Both cross sections must be welded to its ends.
                assert(!m.indices.empty());
                for(int id:node.edges){
                    auto &e=network.edges[id];auto v=m.trimmed(network,id);
                    if(e.to==j)reverse(v.begin(),v.end());
                    auto axis=rd::side(unit(rd::horizontal(v[1]-v[0])));
                    for(float dir:{-1.f,1.f}){
                        V q=m.roadPoint(v[0],axis*(dir*e.frontage()),.16f);
                        assert(any_of(m.vertices.begin(),m.vertices.end(),[&](auto &item){return rd::len(item.p-q)<.001f;}));
                    }
                }
            }else assert(fabs(sweep-2*pi)<.001);
            for(int id:node.edges){
                auto &e=network.edges[id];
                assert(rd::len((e.from==j?e.path.front():e.path.back())-node.p)<.0001f);
            }
        }
    };
    checkHub(g);checkHub(curve);checkHub(touch.graph);
    rd::Geometry draft(s);draft.ghost=1;draft.streets(curve);
    assert(draft.indices==mesh.indices&&draft.vertices.size()==mesh.vertices.size());
    for(size_t i=0;i<draft.vertices.size();i++){
        assert(rd::len(draft.vertices[i].p-mesh.vertices[i].p)<.001f);
        assert(draft.vertices[i].section.w==1);
    }
    for(float angle:{.55f,1.05f,pi*.5f,2.54f,pi}){
        rd::Graph bend;auto pivot=p(0,0);
        assert(bend.join(0,straight(pivot,b),s));
        assert(bend.join(2,straight(pivot,p(85*cosf(angle),85*sinf(angle))),s));
        checkHub(bend);
    }
    // Synthetic workload for layout throughput, independent of the Metal renderer.
    rd::Graph stress;
    for(int row=0;row<22;row++)for(int col=0;col<22;col++){
        V x{float(-1400+col*120),0,float(-1200+row*112)};
        stress.add(0,straight(x,x+V{120,0,0}));
        stress.add(1,straight(x,x+V{0,0,112}));
    }
    auto t0=std::chrono::steady_clock::now();
    z.rebuild(s,stress);
    auto t1=std::chrono::steady_clock::now();
    assert(z.plots.size()>10000);verify();
    z.dirty.clear();z.selectTool(zn::Single);
    auto t2=std::chrono::steady_clock::now();
    for(int k=0;k<1000;k++){
        z.setUse(zn::Use(1+k%11));z.preview(z.plots[k].center,stress);assert(z.apply());
        assert(z.dirty.size()==1);z.dirty.clear();
    }
    auto t3=std::chrono::steady_clock::now();
    printf("zones | %zu edges | %zu lots | %zu tiles | rebuild %.1f ms | 1000 changes %.1f ms\n",
        stress.edges.size(),z.plots.size(),z.chunks.size(),
        std::chrono::duration<double,std::milli>(t1-t0).count(),std::chrono::duration<double,std::milli>(t3-t2).count());
}
