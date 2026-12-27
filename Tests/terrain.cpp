#include "../Core/Earthworks.hpp"
#include "../Core/Projects.hpp"
#include <cassert>
#include <cstdio>
using namespace ca;
#include <fstream>
int main(int argc,char **argv){
    if(argc>1){
        ifstream input(argv[1],ios::binary);vector<char> bytes((istreambuf_iterator<char>(input)),{});
        auto legacy=projects::decode(bytes.data(),bytes.size());
        assert(legacy&&legacy->graph.edges.size()==1&&legacy->population.minute==1085&&legacy->population.speed==3);
        assert(!legacy->zones.plots.empty()&&legacy->patch.empty());
    }
    for(auto r:regions){
        Surface s(r);assert(s.original.size()==513*513);
        assert(isfinite(s.ground(0,0)));assert(r.valid());
    }
    Region generated;generated.kind=10;generated.seed=728;generated.extent=1024;generated.lakes=3;generated.rivers=2;
    Surface randomMap(generated);
    assert(randomMap.region.valid()&&randomMap.original==Surface(generated).original);
    Surface s;
    {
        road::Editor r;r.mode=road::Line;r.kind=0;
        auto hill=s;int k=(2048+320)/8*513+(2048-432)/8;
        hill.deform({{k,hill.original[k]+7}});
        r.points={road::onGround(hill,{-512,0,320}),road::onGround(hill,{-352,0,320})};
        r.refresh(hill);assert(r.error);
        Earthworks work;city::District district;money::Economy bank;bank.begin(money::Normal);
        assert(work.gradeRoad(hill,r,district,false)&&work.cost>0);
        assert(work.buildRoad(hill,r,bank)&&!r.graph.edges.empty());
    }
    {
        trade::Industry market;life::Population pop;city::District district;money::Economy bank;
        auto &firm=bank.firms[1];firm.cash=1000;market.fieldSize[1]=30;
        district.lots[1].meter.need[1]=10;pop.places[1].workers.push_back(1);
        market.farmWork(bank,pop,district);assert(!market.passes[1]&&firm.cash==1000);
        district.lots[1].meter.got[1]=10;
        for(int i=0;i<30;i++)market.farmWork(bank,pop,district);
        assert(market.passes[1]==60&&firm.current.supplies==1000-firm.cash&&firm.cash<1000);
    }
    auto city=make_unique<projects::State>();
    auto &e=city->economy; e.begin(money::Normal);
    auto &z=city->zones;auto &d=city->district;auto &g=city->graph;
    Earthworks t;V c{-432,0,320};
    for(int m=0;m<9;m++){
        t.mode=m;t.reference=1;t.plan(s,g,d,{c},false);
        if(m!=8)assert(t.ready()&&t.cost>0);
    }
    t.mode=1;t.plan(s,g,d,{c},false);
    auto cash=e.cash;e.cash=0;
    assert(!t.apply(s,z,d,g,e)&&s.changes().empty());
    e.cash=cash;assert(t.apply(s,z,d,g,e)&&e.cash==cash-t.cost);
    t.mode=8;t.plan(s,g,d,{c},true);assert(t.apply(s,z,d,g,e)&&s.changes().empty());
    g.add(0,road::route(s,{{-560,0,300},{-310,0,300}},road::Line));
    z.rebuild(s,g);
    t.mode=0;t.reference=3;t.plan(s,g,d,{c},false);assert(t.ready());
    city::Placement a;
    auto copy=s;copy.deform(t.patch);auto grid=z;grid.rebuild(copy,g);
    for(auto p:grid.plots)if(road::flat(p.center-c)<20){a.aim(p.center,copy,grid,d,g);if(a.valid)break;}
    assert(a.valid);
    // Make the intended footprint unbuildable before submitting the combined order.
    int col=int(roundf((a.last.x+2048)/8)),row=int(roundf((a.last.z+2048)/8));
    int peak=row*513+col;
    s.deform({{peak,s.original[peak]+15}});
    z.rebuild(s,g);
    city::Placement blocked;blocked.aim(a.last,s,z,d,g);assert(!blocked.valid);
    t.plan(s,g,d,{c},false);assert(t.ready());
    auto price=e.quote(a.preview).price;
    cash=e.cash;e.cash=t.cost+price-1;
    auto original=s.changes();
    assert(!t.apply(s,z,d,g,e,&a)&&s.changes()==original&&d.lots.empty()&&e.cash==t.cost+price-1);
    e.cash=cash;assert(t.apply(s,z,d,g,e,&a));assert(e.cash==cash-price-t.cost&&!d.lots.empty());
    assert(abs(s.ground(c.x,c.z)-t.target)<.001f);
    auto snapshot=make_unique<projects::State>();snapshot->patch=s.changes();
    snapshot->district=d;snapshot->district.dirty.clear();
    for(auto &item:snapshot->district.lots)item.second.phase=city::Phase::Ready;
    for(int speed:{1,2,3,5,10}){
        snapshot->population.speed=speed;
        auto bytes=projects::encode(*snapshot);auto saved=projects::decode(bytes.data(),bytes.size());
        assert(saved&&saved->district.lots.size()==d.lots.size());
        for(auto &item:d.lots){
            int tile=item.second.tile();
            assert(saved->district.dirty.count(tile)&&saved->district.tiles.at(tile).count(item.first));
        }
        assert(saved&&saved->population.speed==speed&&saved->patch==snapshot->patch);
    }
    for(auto &it:snapshot->district.lots){
        auto &b=it.second;b.design.project=metro::FourG;
        b.meter.need[1]=b.meter.need[2]=4;b.meter.fault=3;b.meter.pending=8;
    }
    auto archived=projects::encode(*snapshot);auto restored=projects::decode(archived.data(),archived.size());
    assert(restored);
    for(auto &it:restored->district.lots){
        auto &b=it.second;auto &m=b.meter;
        assert(!m.need[1]&&!m.need[2]&&!m.fault&&!m.pending);
        for(int lod=0;lod<3;lod++){city::Kit kit;kit.build(b,lod);assert(kit.count());}
    }
    projects::Archive out;out.out.resize(16);snapshot->visit(out,true);
    uint64_t n=out.out.size();auto ptr=out.out.data();memcpy(ptr,"CA16",4);memcpy(ptr+4,&n,8);
    auto crc=projects::checksum(ptr+16,n-16);memcpy(ptr+12,&crc,4);
    auto old=projects::decode(ptr,n);assert(old&&old->patch.empty());
    puts("Terrain, purchase, construction, maps and archive OK");
}
