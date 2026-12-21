#pragma once
#include "Utilities.hpp"
namespace ca::utility {
// Section of a project, restored only after the parent road, district,
// treasury and goods snapshots. No cache index or process pointer is stored.
inline string archive(const System &u,const road::Graph &g,const District &d,const Economy &e){
    ostringstream out;out.imbue(locale::classic());out<<setprecision(9);
    auto row=[&](const auto &...v){((out<<v<<' '),...);out<<'\n';};
    row("CA-UTIL",15,u.last,u.buy,u.sell,u.localFirst,u.importLimit,u.exportLimit,u.maintenance,u.importFraction,u.exportFraction);
    for(int c=0;c<3;c++)row(e.fund[c+2],u.subsidy[c],u.tariffs[0][c],u.tariffs[1][c],u.tariffs[2][c],u.tariffs[3][c]);
    for(auto v:u.priority)row(v);
    row(u.autoMask,u.accidentRate,u.automaticDepth,u.depth);
    row(g.edges.size());
    for(auto &r:g.edges)row(r.uid,r.services,r.utilityWear[0],r.utilityWear[1],r.utilityWear[2],r.corridor);
    row(u.runs.size());
    for(auto &r:u.runs)row(r.type,r.depth,r.condition,r.a.x,r.a.y,r.a.z,r.b.x,r.b.y,r.b.z);
    for(auto &v:u.terrain)row(v.air,v.soil,v.river,v.ground,v.aquifer,v.maxVolume);
    row(d.lots.size());
    for(auto &it:d.lots){
        auto &b=it.second;auto &m=b.meter;
        row(b.key,b.roadUID,b.design.plant,b.streetGate.x,b.streetGate.y,b.streetGate.z,b.blackout);
        row(m.quality,m.stored,m.storedQuality,m.pending,m.wear,m.rate,m.stock,m.reliability,m.funding,m.limit,m.age,m.enabled,m.traction,m.charge,m.pressure,m.loss,m.fault,m.visitors);
        for(int i=0;i<3;i++)row(m.need[i],m.got[i],m.arrears[i],m.bill[i]);
    }
    row(u.history.size());
    for(auto &v:u.history){
        row(v.minute,v.nominal,v.available,v.generation,v.bought,v.sold,v.pumped,v.stored,v.quality,v.treated,v.dumped,v.spill,v.sludge,v.income,v.cost);
        for(int i=0;i<3;i++)row(v.demand[i],v.served[i],v.outages[i],v.people[i],v.connected[i],v.overload[i]);
        row(v.population,v.industry,v.loss,v.batteries,v.charged,v.released,v.waterCap,v.sewerCap,v.pressure,v.waterLoss);
        for(auto &cat:v.totals)row(cat[0],cat[1],cat[2]);
        for(auto amount:v.operating)row(amount);
    }
    auto summary=[&](const System::Summary &s){row(s.day,s.steps);for(auto value:s.data)row(value);};
    row(u.daily.size());summary(u.lifetime);
    for(auto &day:u.daily)summary(day);
    row(u.lightPolicy,u.darkStreets.size());
    for(auto uid:u.darkStreets)row(uid);
    row("END");return out.str();
}
inline bool restore(const string &section,System &u,road::Graph &g,District &d,Economy &e){
    // Validate into scratch state so a truncated file cannot partly overwrite the live city.
    istringstream in(section);in.imbue(locale::classic());
    System copy;string tag;int version=0;size_t n=0;
    in>>tag>>version;if(!in||tag!="CA-UTIL"||(version!=10&&version!=13&&version!=14&&version!=15))return false;
    in>>copy.last>>copy.buy>>copy.sell>>copy.localFirst>>copy.importLimit>>copy.exportLimit>>copy.maintenance>>copy.importFraction>>copy.exportFraction;
    int funds[3]{};
    for(int i=0;i<3;i++){
        in>>funds[i]>>copy.subsidy[i];
        if(funds[i]<0||funds[i]>150||copy.subsidy[i]<0||copy.subsidy[i]>80)return false;
        for(auto &v:copy.tariffs){in>>v[i];if(v[i]<0||v[i]>(i?60:12))return false;}
    }
    for(int i=0;i<(version>=13?12:8);i++)in>>copy.priority[i];
    if(version>=13)in>>copy.autoMask>>copy.accidentRate;
    if(version>=14)in>>copy.automaticDepth>>copy.depth;
    if(copy.depth<0||copy.depth>2)return false;
    if(copy.autoMask<0||copy.autoMask>7||copy.accidentRate<0||copy.accidentRate>300)return false;
    in>>n;if(!in||n!=g.edges.size())return false;
    struct Road {unsigned mask;int corridor=0;float wear[3];};
    vector<Road> roads(n);
    for(size_t i=0;i<n;i++){
        Key k=0;auto &r=roads[i];in>>k>>r.mask>>r.wear[0]>>r.wear[1]>>r.wear[2];
        if(version>=13)in>>r.corridor;
        if(r.corridor<0||r.corridor>(version>=15?9:4)||!in||g.edges[i].uid!=k||r.mask>7)return false;
    }
    in>>n;if(!in||n>section.size()/16)return false;
    copy.runs.resize(n);
    for(auto &r:copy.runs){
        in>>r.type>>r.depth>>r.condition>>r.a.x>>r.a.y>>r.a.z>>r.b.x>>r.b.y>>r.b.z;
        if(!in||r.type<0||r.type>=LineCount||r.depth<0||r.depth>2||r.length()>1600||r.length()<2)return false;
    }
    for(auto &v:copy.terrain)in>>v.air>>v.soil>>v.river>>v.ground>>v.aquifer>>v.maxVolume;
    in>>n;if(!in||n!=d.lots.size())return false;
    unordered_map<Key,pair<Meter,bool>> meters;
    for(size_t i=0;i<n;i++){
        Key k=0,road=0;int t=-1;V gate{};bool dark=false;
        in>>k>>road>>t>>gate.x>>gate.y>>gate.z>>dark;
        if(!in||meters.count(k)||!d.lots.count(k))return false;
        auto &b=d.lots.at(k);
        if(t!=b.design.plant||road!=b.roadUID||ca::road::len(gate-b.streetGate)>.01f)return false;
        auto &m=meters[k].first;meters[k].second=dark;
        in>>m.quality>>m.stored>>m.storedQuality>>m.pending>>m.wear>>m.rate>>m.stock>>m.reliability>>m.funding>>m.limit>>m.age>>m.enabled;
        if(version>=13)in>>m.traction>>m.charge>>m.pressure>>m.loss>>m.fault>>m.visitors;
        if(m.fault<0||m.fault>3||m.charge<0||m.stored<0||m.funding<0||m.funding>150||m.limit<0||m.limit>100||m.wear<0||m.wear>100)return false;
        for(int j=0;j<3;j++)in>>m.need[j]>>m.got[j]>>m.arrears[j]>>m.bill[j];
    }
    in>>n;if(!in||n>31*96)return false;
    copy.history.resize(n);
    for(auto &v:copy.history){
        in>>v.minute>>v.nominal>>v.available>>v.generation>>v.bought>>v.sold>>v.pumped>>v.stored>>v.quality>>v.treated>>v.dumped>>v.spill>>v.sludge>>v.income>>v.cost;
        for(int i=0;i<3;i++){
            in>>v.demand[i]>>v.served[i]>>v.outages[i];
            if(version>=13)in>>v.people[i]>>v.connected[i]>>v.overload[i];
        }
        if(version>=13){
            in>>v.population>>v.industry>>v.loss>>v.batteries>>v.charged>>v.released>>v.waterCap>>v.sewerCap>>v.pressure>>v.waterLoss;
            for(auto &cat:v.totals)for(float &value:cat)in>>value;
            for(auto &value:v.operating)in>>value;
        }else{
            copy.lifetime.add(v);
            if(copy.daily.empty()||copy.daily.back().day!=v.minute/1440)copy.daily.emplace_back();
            copy.daily.back().add(v);
        }
    }
    if(version>=13){
        auto summary=[&](System::Summary &s){in>>s.day>>s.steps;for(auto &value:s.data)in>>value;};
        size_t days=0;in>>days;if(!in||days>366)return false;
        copy.daily.resize(days);summary(copy.lifetime);
        for(auto &day:copy.daily)summary(day);
    }
    if(version>=15){
        in>>copy.lightPolicy>>n;
        if(!in||copy.lightPolicy<0||copy.lightPolicy>3||n>1000000)return false;
        for(size_t j=0;j<n;j++){Key id=0;if(!(in>>id)||!copy.darkStreets.insert(id).second)return false;}
    }
    in>>tag;if(!in||tag!="END")return false;
    if(n)copy.stats=copy.history.back();
    for(int j=0;j<3;j++)e.fund[j+2]=funds[j];
    for(size_t i=0;i<roads.size();i++){
        auto &r=g.edges[i];r.services=roads[i].mask;r.corridor=roads[i].corridor;copy_n(roads[i].wear,3,r.utilityWear);
    }
    for(auto &item:meters){
        auto &b=d.lots.at(item.first);b.meter=item.second.first;b.blackout=item.second.second;d.dirty.insert(b.tile());
    }
    u=std::move(copy);return true;
}
}
