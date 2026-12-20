#pragma once
#include "../Core/Architecture.hpp"
#include "../Core/CityLighting.h"
#include <chrono>
#include <cassert>
#include <cstdio>
#include <set>
inline void buildingTests(const ca::Surface &s){
    using namespace ca;
    namespace ct=ca::city;
    namespace zn=ca::zone;
    namespace rd=ca::road;
    auto p=[&](float x,float z){return rd::onGround(s,{-430+x,0,300+z});};
    rd::Editor ed;
    auto line=[&](V a,V b){
        ed.mode=rd::Line;ed.tap(s,a,4);ed.tap(s,b,4);assert(ed.commit(s));
    };
    // Regression through the actual editor, including grade generation.
    line({-250,0,0},{250,0,0});
    zn::Grid z;z.rebuild(s,ed.graph);
    size_t before=z.plots.size();assert(before>180);
    int west=0,east=0;
    for(auto &q:z.plots){
        assert(zn::buildable(s,q));west+=q.center.x<-125;east+=q.center.x>165;
        auto nearest=ed.graph.closest(q.center,60,true);assert(nearest.index>=0);
        assert(fabsf(nearest.p.y-s.ground(nearest.p.x,nearest.p.z))<.3f);
    }
    assert(west>0&&east>0);assert(ed.undo(s));
    line({-900,0,-619},{-650,0,-598});z.rebuild(s,ed.graph);
    assert(z.plots.empty()&&ed.undo(s));
    line(p(-96,0),p(96,0));z.rebuild(s,ed.graph);assert(z.plots.size()==288);
    auto anchor=z.plots.front().center;
    Orbit cam;cam.x=anchor.x;cam.z=anchor.z;cam.distance=120;cam.pitch=1.12f;
    auto f=cam.frame(s,2.17f);
    V rel=anchor+V{0,.29f,0}-f.eye;float den=dot(rel,f.forward);
    auto q=rd::pick(s,f,.5f+dot(rel,f.right)/(2*den*f.tx),.5f-dot(rel,f.up)/(2*den*f.ty),.29f);
    assert(q&&z.pick(*q)==0);
    for(auto tool:{zn::Single,zn::Brush,zn::Rectangle,zn::Block}){
        z.selectTool(tool);z.preview(*q,ed.graph);
        if(tool==zn::Rectangle)z.preview(anchor+V{33,0,-18},ed.graph);
        auto n=z.chosen.size();assert(n>0&&z.apply()&&z.paint.size()==n);
        assert(z.undo()&&z.paint.empty()&&z.redo()&&z.paint.size()==n);
        assert(z.undo());
    }
    z.selectTool(zn::Frontage);z.preview(p(0,0),ed.graph);z.setBanks(0);assert(z.apply());
    assert(z.pick(anchor)<0&&z.undo()&&z.redo()&&z.undo()&&z.pick(anchor)>=0);
    z.selectTool(zn::Single);
    auto paintAll=[&](zn::Use u){
        z.setUse(u);for(size_t k=0;k<z.plots.size();k++)z.choose(int(k));assert(z.apply());
    };
    auto validate=[&](const ct::District &city,const rd::Graph &g){
        unordered_set<uint64_t> land;
        for(auto &pair:city.lots){
            auto &a=pair.second;assert(a.area()>0&&city.fits(z,a));
            assert(ct::types[a.kind].use==a.use);
            assert(a.base>a.low&&a.span()<a.width&&a.length()<a.depth);
            for(auto k:a.land)assert(land.insert(k).second&&z.paint.at(k)==a.use);
            auto &front=z.plots.at(z.byKey.at(a.key));
            // A perpendicular street may be closer to a deep retained lot.
            // Verify the actual gate against its graph edge, including distance.
            auto source=find_if(g.edges.begin(),g.edges.end(),[&](auto &e){return e.uid==a.roadUID;});
            assert(source!=g.edges.end());float closest=1e6f;
            for(size_t k=1;k<source->path.size();k++){
                V u=source->path[k-1],v=source->path[k];
                V q=u+(v-u)*rd::fraction(a.streetGate,u,v);
                closest=min(closest,rd::flat(a.streetGate-q));
            }
            assert(fabsf(closest-source->frontage())<2.f);
            assert(dot(a.streetGate-front.center,a.back)<0);
            assert(dot(a.streetGate-a.threshold,a.back)<0);
            const auto &row=z.plots.at(z.byKey.at(a.frontageKey));
            assert(row.depth==1&&row.roadUID==a.roadUID&&row.access);
            for(auto &b:city.lots)if(b.first!=pair.first)assert(!zn::overlap(a.bounds(),b.second.bounds()));
            for(auto &e:g.edges)for(size_t i=1;i<e.path.size();i++){
                V delta=e.path[i]-e.path[i-1];
                zn::Box roadBox{e.path[i-1]+delta*.5f,unit(rd::horizontal(delta)),rd::flat(delta)*.5f,e.frontage()};
                assert(!zn::overlap(a.bounds(),roadBox));
            }
        }
    };
    ct::District city;
    for(int i=1;i<=11;i++){
        city=ct::District{}; // each catalogue family has a separate initial city
        paintAll(zn::Use(i));city.reconcile(s,z);assert(!city.lots.empty());
        validate(city,ed.graph);
        auto key=city.pending.front();
        city.advance(z,0);assert(city.lots.at(key).phase==ct::Phase::Waiting);
        set<int> stages{int(city.lots.at(key).phase)};
        for(int t=0;t<350;t++){
            city.advance(z,.1f);stages.insert(int(city.lots.at(key).phase));
            assert(city.active.size()<=ct::District::limit);
        }
        auto &a=city.lots.at(key);
        assert(stages.size()==6&&a.phase==ct::Phase::Ready);
        for(int stage=1;stage<=5;stage++){
            ct::Site copy=a;copy.phase=ct::Phase(stage);ct::Kit kit;kit.build(copy,0);assert(kit.count()>0);
            for(auto &list:kit.parts)for(auto &part:list){
                V delta=V{part.base.x,part.base.y,part.base.z}-a.center;
                assert(fabsf(dot(delta,a.back))+.5f*part.scale.z<=a.depth*.5f+.001f);
                assert(fabsf(dot(delta,a.across))+.5f*part.scale.x<=a.width*.5f+.001f);
            }
        }
        if(i==11)assert(a.units(true)&&a.units(false));
        int old=a.units(true)+a.units(false);
        for(int level=2;level<=5;level++){
            while(city.active.size()==ct::District::limit)city.advance(z,.1f);
            assert(city.upgrade(z,key));
            for(int t=0;t<220;t++)city.advance(z,.1f);
            assert(a.level==level&&a.phase==ct::Phase::Ready);
        }
        assert(!city.upgrade(z,key)&&a.units(true)+a.units(false)>old);
        Orbit look;look.x=a.center.x;look.z=a.center.z;look.pitch=1.49f;look.distance=a.height()+50;
        auto camera=look.frame(s,2);V v=a.point(0,1,a.setback()+a.length()/2)-camera.eye;
        assert(city.pick(camera,.5f+dot(v,camera.right)/(2*dot(v,camera.forward)*camera.tx),
               .5f-dot(v,camera.up)/(2*dot(v,camera.forward)*camera.ty),s)!=0);
        auto land=a.land;assert(city.demolish(z,key)&&!city.lots.count(key));
        city.reconcile(s,z,&ed.graph);
        for(int t=0;t<400;t++)city.advance(z,.1f);
        assert(!city.lots.count(key));
        for(auto id:land)assert(!z.paint.count(id)&&!z.plans.count(id));
        paintAll(zn::Use(i));city.reconcile(s,z,&ed.graph);assert(city.lots.count(key));
    }
    city=ct::District{}; // vacant, painted land for grid-only tests below
    uint64_t persistent=z.plots.front().key;
    line(p(0,-80),p(0,80));z.rebuild(s,ed.graph);city.reconcile(s,z);
    assert(z.byKey.count(persistent)&&z.plots[z.byKey.at(persistent)].use==zn::Use::Mixed);
    validate(city,ed.graph);
    assert(ed.undo(s));ed.mode=rd::Replace;ed.kind=1;ed.tap(s,p(0,0),3);assert(ed.commit(s));
    z.rebuild(s,ed.graph);city.reconcile(s,z);validate(city,ed.graph);
    ed.mode=rd::Remove;ed.tap(s,p(0,0),3);assert(ed.commit(s));z.rebuild(s,ed.graph);city.reconcile(s,z);
    assert(z.plots.empty()&&city.lots.empty()&&city.pending.empty()&&city.active.empty());
    ed.mode=rd::Curve;ed.kind=0;ed.tap(s,p(-80,0),3);ed.tap(s,p(0,48),3);ed.tap(s,p(80,0),3);
    assert(ed.commit(s));z.rebuild(s,ed.graph);paintAll(zn::Use::House);city.reconcile(s,z);validate(city,ed.graph);
    for(int i=0;i<ct::ShapeCount;i++){
        auto mesh=ct::primitive(ct::Shape(i));assert(mesh.size()>=12&&mesh.size()%3==0);
        for(auto &v:mesh)assert(fabsf(dot(v.n,v.n)-1)<.002f);
    }
    Clock lighting;
    lighting.hour=12;float day=smooth(-.135f,.16f,lighting.sun().y);
    lighting.hour=0;float night=smooth(-.135f,.16f,lighting.sun().y);
    for(int material:{ct::Brick,ct::Curtain,ct::Shopfront,ct::Door}){
        assert(windowEmission(material,.9f,day)==0&&windowEmission(material,.9f,night)>.65f);
    }
    assert(windowEmission(ct::Brick,.2f,night)==0&&windowEmission(ct::Door,.2f,night)>0);
    set<uint64_t> signatures;
    for(int skin=0;skin<2;skin++)for(int i=0;i<ct::Count;i++)for(int variant=0;variant<4;variant++){
        ct::Site a;a.design.arcade=skin;a.kind=ct::Kind(i);a.use=ct::types[i].use;a.style=variant;
        a.width=24;a.depth=24;a.phase=ct::Phase::Ready;a.across={1,0,0};a.back={0,0,1};
        a.low=-1;a.base=0;a.land.resize(9);
        ct::Kit details,far;details.build(a,0);far.build(a,2);assert(details.count()>far.count());
        uint64_t signature=1469598103934665603ULL;
        for(auto &group:details.parts)for(auto &part:group){
            assert(fabsf(part.base.x)+part.scale.x*.5f<=12.01f&&fabsf(part.base.z)+part.scale.z*.5f<=12.01f);
            for(float n:{part.base.x,part.base.y,part.base.z,part.scale.x,part.scale.y,part.scale.z,part.tint.x,part.tint.y,part.tint.z,part.tint.w}){
                assert(isfinite(n));signature=(signature^uint32_t(int(n*1000)))*1099511628211ULL;
            }
        }
        signatures.insert(signature);
    }
    printf("Designs with distinct model signatures: %zu\n",signatures.size());
    assert(signatures.size()>=200);
    rd::Graph network;
    for(int r=0;r<22;r++)for(int c=0;c<22;c++){
        V start{float(-1400+c*120),0,float(-1200+r*112)};
        network.add(0,rd::route(s,{start,start+V{120,0,0}},rd::Line));
        network.add(1,rd::route(s,{start,start+V{0,0,112}},rd::Line));
    }
    zn::Grid stress;stress.rebuild(s,network);
    for(auto &p:stress.plots)stress.write(p.key,zn::Use(1+p.roadUID%11));
    ct::District dense;auto t0=chrono::steady_clock::now();
    dense.reconcile(s,stress);auto t1=chrono::steady_clock::now();
    assert(dense.lots.size()>1000);
    for(int i=0;i<150000&&(!dense.pending.empty()||!dense.active.empty());i++)dense.advance(stress,.25f);
    size_t nearCount=0,farCount=0;
    for(auto &v:dense.lots){
        assert(v.second.phase==ct::Phase::Ready);
        ct::Kit nearKit,farKit;nearKit.build(v.second,0);farKit.build(v.second,2);
        nearCount+=nearKit.count();farCount+=farKit.count();
    }
    printf("Buildings | %zu crossing lots | %zu sites on %zu cells | %.1f ms allocation | %zu near / %zu far parts\n",
        before,dense.lots.size(),stress.plots.size(),chrono::duration<double,milli>(t1-t0).count(),nearCount,farCount);
}
