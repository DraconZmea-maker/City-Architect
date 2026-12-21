#include "climate.hpp"
#include "parking.hpp"
#include "expansion.hpp"
#include "civic.hpp"
#include "migration.hpp"
#include "utilities.hpp"
#include "industry.hpp"
#include "economy.hpp"
#include "population.hpp"
#include "traffic.hpp"
#include "buildings.hpp"
#include "zones.hpp"
#include "advanced.hpp"
#include "roads.hpp"
#include "../Core/World.hpp"
#include <cassert>
#include <cstdio>
using namespace ca;
float clip(Mat m,V p,int k){
    auto at=[&](F4 v){return k==0?v.x:k==1?v.y:k==2?v.z:v.w;};
    return p.x*at(m.cols[0])+p.y*at(m.cols[1])+p.z*at(m.cols[2])+at(m.cols[3]);
}
int main(){
    for(int id=0;id<108;++id){int k=id/4;assert(ca::city::category(id)==(k<9?1:k<15?2:k<21?3:k<26?4:5));}
    Surface s;
    roadTests(s);
    advanced(s);
    zoningTests(s);
    buildingTests(s);
    trafficTests(s);climateTests(s);
    populationTests(s);
    economyTests(s);
    industryTests(s);
    utilityTests(s);
    migrationTests(s);parkedCarTests(s);civicTests(s);expansionTests(s);
    float lo=0,hi=0;
    for(auto mesh:{&s.land,&s.water,&s.pine}){
        assert(!mesh->indices.empty()&&mesh->indices.size()%3==0);
        for(auto i:mesh->indices)assert(i<mesh->vertices.size());
        for(auto v:mesh->vertices)assert(fabsf(dot(v.n,v.n)-1)<.001);
    }
    for(auto v:s.land.vertices){
        lo=min(lo,v.p.y);hi=max(hi,v.p.y);
        assert(fabsf(s.ground(v.p.x,v.p.z)-v.p.y)<.001);
    }
    assert(lo<0&&hi>180&&s.trees.size()>5000);
    for(auto t:s.trees)assert(s.ground(t.placement.x,t.placement.z)>3);
    for(int i=-2048;i<=2048;i+=4)assert(s.ground(Surface::river(i),i)<0);
    Orbit cam;
    for(int i=0;i<240;i++){
        cam.yaw=i*.17f;cam.pitch=hash2(i,21)*2;cam.distance=hash2(i,22)*3500;
        cam.pan(100,-180,390);cam.limit();
        auto f=cam.frame(s,2.17f);V center=cam.focus(s);
        auto m=f.projection();auto r=f.mirror().projection();
        assert(f.eye.y>s.ground(f.eye.x,f.eye.z));
        assert(fabsf(clip(m,center,0))<.003&&fabsf(clip(m,center,1))<.003);
        assert(clip(m,center,2)>0&&clip(m,center,2)<clip(m,center,3));
        for(int k=0;k<4;k++)assert(fabsf(clip(m,{132,0,12},k)-clip(r,{132,0,12},k))<.001);
    }
    Clock time;
    for(int i=0;i<14400;i++)time.advance(1./60);
    assert(fabs(time.hour-8.5)<.004);
    time.running=false;auto before=time.hour;time.advance(.2);assert(time.hour==before);
    printf("OK | land %zu triangles | water %zu | trees %zu | heights %.1f..%.1f m\n",
        s.land.indices.size()/3,s.water.indices.size()/3,s.trees.size(),lo,hi);
}
