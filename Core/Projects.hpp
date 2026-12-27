#pragma once
#include "Climate.hpp"
#include "PlayTime.hpp"
#include <cstring>
#include <memory>
#include <stdexcept>
namespace ca::projects {
using Bytes=std::vector<uint8_t>;
inline void require(bool valid){if(!valid)throw std::runtime_error("Invalid city archive");}
struct Archive {
    Bytes out;
    const uint8_t *input=nullptr;
    size_t left=0,allocated=0;
    void raw(void *ptr,size_t n){
        if(!n)return;
        if(input){require(left>=n);memcpy(ptr,input,n);input+=n;left-=n;}
        else{auto b=(uint8_t*)ptr;out.insert(out.end(),b,b+n);}
    }
    template<class T> void one(T &v){
        static_assert(std::is_arithmetic_v<T>||std::is_enum_v<T>);
        if constexpr(std::is_same_v<T,bool>){
            uint8_t b=v;raw(&b,1);require(b<=1);v=b;
        }else{
            raw(&v,sizeof v);
            if constexpr(std::is_floating_point_v<T>)require(std::isfinite(v));
        }
    }
    template<class T> size_t count(T &v){
        uint64_t n=v.size();one(n);
        if(input){
            require(n<=left&&n<=(1024ull<<20)/sizeof(typename T::value_type));
            allocated+=n*sizeof(typename T::value_type);require(allocated<=(1024ull<<20));
            v.clear();
        }
        return size_t(n);
    }
    void one(std::string &v){size_t n=count(v);if(input)v.resize(n);raw(v.data(),n);}
    template<class T> void one(std::optional<T> &v){
        bool ok=v.has_value();one(ok);if(input){if(ok)v.emplace();else v.reset();}if(ok)one(*v);
    }
    template<class A,class B> void one(std::pair<A,B>& v){fields(v.first,v.second);}
    template<class T,size_t N> void one(T (&v)[N]){for(auto &a:v)one(a);}
    template<class T,size_t N> void one(std::array<T,N>& v){for(auto &a:v)one(a);}
    template<class T> void sequence(T &v){auto n=count(v);if(input)v.resize(n);for(auto &a:v)one(a);}
    template<class T> void one(std::vector<T>& v){sequence(v);}
    template<class T> void one(std::deque<T>& v){sequence(v);}
    template<class T> void keys(T &v){
        auto n=count(v);
        if(input)while(n--){typename T::key_type k{};one(k);require(v.insert(k).second);}
        else for(auto k:v)one(k);
    }
    template<class T> void table(T &v){
        auto n=count(v);
        if(input)while(n--){typename T::key_type k{};one(k);auto it=v.try_emplace(k);require(it.second);one(it.first->second);}
        else for(auto &kv:v){auto k=kv.first;fields(k,kv.second);}
    }
    template<class T> void one(std::unordered_set<T>& v){keys(v);}
    template<class T> void one(std::set<T>& v){keys(v);}
    template<class K,class T> void one(std::map<K,T>& v){table(v);}
    template<class K,class T> void one(std::unordered_map<K,T>& v){table(v);}
    template<class... T> void fields(T&... v){(one(v),...);}
#include "ProjectFields.inc"
};
struct State {
    road::Graph graph;zone::Grid zones;city::District district;traffic::Simulation trafficSim;
    life::Population population;trade::Industry industry;utility::System networks;civic::Dispatch response;
    metro::Expansion growth;money::Economy economy;Clock clock;Orbit target;
    metro::Climate climate;double played=0;PlayTime play;
    Region region;
    Surface::Changes patch;
    void visit(Archive &a,bool legacy=false){
        a.fields(graph,zones,district,trafficSim,population,industry,networks,response,growth,economy,clock,target,climate,played);
        if(!legacy)a.fields(region.kind,region.seed,region.relief,region.mountains,region.rivers,region.lakes,
            region.extent,region.connections,region.woods,region.fertility,region.ore,region.temperature,patch,climate.lockedSeason,climate.lockedTemp,industry.passes,industry.fieldSize);
    }
    template<class E> void capture(E &e){
        region=e.surface.region;patch=e.surface.changes();graph=e.editor.graph;zones=e.zones;district=e.district;trafficSim=e.trafficSim;population=e.population;
        industry=e.industry;networks=e.networks;response=e.response;growth=e.growth;economy=e.economy;
        clock=e.clock;target=e.target;climate=e.climate;
    }
    std::optional<Surface> prepared;
    void prepareTerrain(){
        prepared.emplace(region);
        prepared->deform(patch);
        climate.configure(*prepared);
        climate.now=climate.forecast(population.minute);
    }
    template<class E> void apply(E &e){
        if(!prepared)prepareTerrain();
        e.surface=std::move(*prepared);prepared.reset();
        for(auto &edge:graph.edges)road::Graph::serial(std::max(edge.uid,edge.origin));
        e.editor={};e.editor.graph=std::move(graph);e.zones=std::move(zones);e.district=std::move(district);
        e.trafficSim=std::move(trafficSim);e.population=std::move(population);e.industry=std::move(industry);
        e.networks=std::move(networks);e.response=std::move(response);e.growth=std::move(growth);
        e.economy=std::move(economy);e.target=e.camera=target;e.clock=clock;e.climate=std::move(climate);e.networks.surface=&e.surface;e.editor.services=e.networks.autoMask;e.clock.hour=e.population.solarHour();
        e.growth.transit.surface=&e.surface;
        if(e.economy.begun){
            e.economy.attach(e.population,e.district);e.industry.attach(e.surface,e.population,e.district);
            e.growth.attach(e.civicWorld());
        }
    }
    bool valid()const{
        const auto &c=climate;
        if(population.carry<0||population.carry>=1||!region.valid()||c.lockedSeason< -1||c.lockedSeason>3||(c.lockedTemp!=99&&(c.lockedTemp< -50||c.lockedTemp>55)))return false;
        if(population.speed!=1&&population.speed!=2&&population.speed!=3&&population.speed!=5&&population.speed!=10)return false;
        for(auto [k,n]:industry.fieldSize)if(n<=0||n>100000)return false;
        for(auto [k,n]:industry.passes)if(n<0||n>200000)return false;
        int prev=-1;
        for(auto [key,h]:patch){
            if(key<=prev||key>=513*513||h<.35f||h>1000)return false;
            prev=key;
        }
        if(unsigned(c.frequency)>5||c.severity<1||c.severity>3||c.seasonDays<0||c.seasonDays>365||
            c.forceSky< -1||c.forceSky>=16||unsigned(c.now.sky)>=16||unsigned(c.now.season)>=4||
            c.warned< -1||c.warned>=metro::Tsunami||c.event.type< -1||c.event.type>=metro::Tsunami||
            c.now.daylight<1||c.now.daylight>23||unsigned(economy.mode)>3||population.minute<0||played<0)return false;
        for(int v:c.visuals)if(v<0||v>100)return false;
        for(auto &kv:c.fleet)if(kv.second.truck.model<32||kv.second.truck.model>38||unsigned(kv.second.truck.stage)>civic::Returning)return false;
        for(auto &kv:c.history)if(unsigned(kv.type)>=metro::Tsunami)return false;
        for(auto &kv:district.lots){
            auto &b=kv.second;
            if(unsigned(b.kind)>=city::Count||b.design.project>=metro::Count||b.design.project< -1||
                b.design.plant>=utility::Count||b.design.civic>=civic::count||unsigned(b.meter.fault)>3)return false;
        }
        for(auto &kv:response.calls){
            auto &call=kv.second;
            if(kv.first!=call.id||unsigned(call.type)>=civic::Types||unsigned(call.why)>=std::size(civic::reasons)||
               unsigned(call.state)>civic::Failed||call.priority()<1||call.priority()>5)return false;
        }
        for(auto &kv:response.units)if(unsigned(kv.second.stage)>civic::Returning||unsigned(kv.second.model)>=32||unsigned(kv.second.task)>=civic::Tasks)return false;
        for(auto &kv:response.posts)if(unsigned(kv.second.type)>=civic::count)return false;
        for(auto &kv:growth.transit.lines)if(kv.second.stops.empty()||unsigned(kv.second.mode)>6)return false;
        auto &net=trafficSim.net;
        if(net.nodes.size()!=graph.nodes.size()||net.byEdge.size()!=graph.edges.size()||
           trafficSim.nearLane.size()!=net.lanes.size())return false;
        for(auto &p:graph.programs){
            auto &q=p.second;
            if(unsigned(q.mode)>6||unsigned(q.kind)>5||q.green<3||q.cross<3||q.guard<0||q.yellow<0||q.walkTime<0)return false;
        }
        for(auto &e:graph.edges)if(size_t(e.type)>=std::size(road::types)||e.path.size()<2||
            size_t(e.from)>=graph.nodes.size()||size_t(e.to)>=graph.nodes.size())return false;
        for(size_t j=0;j<graph.nodes.size();++j)for(int i:graph.nodes[j].edges){
            if(size_t(i)>=graph.edges.size())return false;
            auto &edge=graph.edges[i];if(size_t(edge.from)!=j&&size_t(edge.to)!=j)return false;
        }
        for(auto &kv:net.lookup)if(size_t(kv.second)>=graph.edges.size())return false;
        for(auto &edge:net.byEdge)for(int i:edge)if(size_t(i)>=net.lanes.size())return false;
        for(auto &l:net.lanes){
            if(l.p.size()!=l.ds.size()||l.p.empty())return false;
            if(size_t(l.from)>=net.nodes.size()||size_t(l.to)>=net.nodes.size()||size_t(l.edge)>=graph.edges.size()||unsigned(l.phase)>1)return false;
            for(auto i:l.next)if(size_t(i)>=net.lanes.size()||net.lanes[i].from!=l.to||net.lanes[i].foot!=l.foot)return false;
            for(auto i:l.adjacent)if(size_t(i)>=net.lanes.size()||net.lanes[i].edge!=l.edge)return false;
        }
        for(auto &v:trafficSim.agents){
            if(unsigned(v.step)>traffic::Done||v.previous>=int(net.lanes.size())||v.contraflow>=int(net.lanes.size()))return false;
            if(v.step!=traffic::Done&&v.step!=traffic::Parked&&!v.doorstep()&&v.hop>=v.route.size())return false;
            for(int i:v.route)if(size_t(i)>=net.lanes.size())return false;
            if(v.step==traffic::Turning&&v.next()<0)return false;
        }
        return true;
    }
};
inline uint32_t checksum(const uint8_t *data,size_t n){
    uint32_t crc=~0u;
    static const auto lut=[](){std::array<uint32_t,256> t{};for(unsigned i=0;i<256;i++){
        unsigned a=i;for(int b=0;b<8;b++)a=(a>>1)^((a&1)?0xedb88320u:0);t[i]=a;
    }return t;}();
    for(size_t i=0;i<n;++i)crc=lut[(data[i]^crc)&255]^(crc>>8);
    return ~crc;
}
inline Bytes encode(State &s){
    require(s.valid());Archive a;a.out.resize(16);s.visit(a);s.play.visit(a);
    memcpy(a.out.data(),"CA19",4);uint64_t size=a.out.size();uint32_t crc=checksum(a.out.data()+16,size-16);
    memcpy(a.out.data()+4,&size,8);memcpy(a.out.data()+12,&crc,4);return std::move(a.out);
}
inline bool intact(const void *p,size_t n){
    if(n<16||!p||(memcmp(p,"CA16",4)&&memcmp(p,"CA17",4)&&memcmp(p,"CA18",4)&&memcmp(p,"CA19",4)))return false;
    auto b=(const uint8_t*)p;uint64_t size;uint32_t crc;
    memcpy(&size,b+4,8);memcpy(&crc,b+12,4);return size==n&&crc==checksum(b+16,n-16);
}
inline std::unique_ptr<State> decode(const void *p,size_t n){
    try{
        if(!intact(p,n))return {};
        Archive a;a.input=(const uint8_t*)p+16;a.left=n-16;
        auto s=std::make_unique<State>();s->visit(a,!memcmp(p,"CA16",4));if(!memcmp(p,"CA19",4))s->play.visit(a);
        else s->play.total=s->played;
        require(!a.left&&s->valid()&&s->play.valid());
        if(!memcmp(p,"CA17",4)&&s->climate.lockedTemp==-40&&s->region.temperature>=-5&&s->climate.forceSky<0)
            s->climate.lockedTemp=99;
        // GPU batches belong to the previous scene. The serialized dirty set
        // only described changes since that scene's last frame.
        auto &d=s->district;
        d.tiles.clear();d.dirty.clear();
        for(auto &entry:d.lots){
            entry.second.normalizeDemand();
            auto it=s->growth.sites.find(entry.first);
            if(it!=s->growth.sites.end()){
                int &issue=it->second.problem;
                if(issue>=0&&issue<=2&&entry.second.meter.ratio(issue)>=.999f)issue=-1;
            }
            int tile=entry.second.tile();
            d.tiles[tile].insert(entry.first);
            d.dirty.insert(tile);
        }
        return s;
    }catch(const std::exception&){return {};}
}
}
