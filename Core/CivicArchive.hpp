#pragma once
#include "Civic.hpp"
#include <sstream>
#include <iomanip>
namespace ca::civic {
// Section of one city, applied only to the same restored people, road and
// trade snapshots. No payments, job creation or agent spawning on restore.
template<class IO> void fields(IO &io,Incident &c){
    io(c.clinic,c.walker,c.id,c.person,c.vehicle,c.site,c.road,c.pos.x,c.pos.y,c.pos.z,c.type,c.severity,c.time,c.state,c.why,c.first,c.end,c.detail,
       c.arrived,c.responders,c.fire,c.spread);
    for(int j=0;j<Tasks;j++)io(c.need[j],c.assigned[j],c.done[j]);
}
template<class IO> void fields(IO &io,Unit &u){
    io(u.id,u.call,u.agent,u.base,u.target,u.slot,u.model,u.task,u.stage,u.started,u.due,u.load,u.condition,u.water);
}
template<class IO> void fields(IO &io,Post &f){
    io(f.type,f.fleet,f.limit,f.staff,f.available,f.used,f.reserved,f.served,f.visits,f.efficiency,f.battery,f.carry,f.residue,f.cost);
}
template<class IO> void config(IO &io,Dispatch &s){
    io(s.serial,s.vehicle,s.last,s.intensity,s.patrol,s.volume,s.sounds,s.visible,s.animations,s.effects,s.rng);
    for(auto &v:s.stats)io(v.posted,v.completed,v.arrivals,v.response);
}
inline string archive(Dispatch &s,World w){
    ostringstream out;out.imbue(locale::classic());out<<setprecision(9);
    auto io=[&](auto ...v){((out<<v<<' '),...);out<<'\n';};
    io("CA-CIVIC",15,w.now(),w.sim.serial,w.p.activeCount,w.p.arrivedFamilies,w.p.canceled,w.p.migration,w.p.arrivalsEnabled);
    config(io,s);for(auto group:funds)io(w.e.fund[group]);
    io(s.posts.size());for(auto &entry:s.posts){
        io(entry.first,w.d.lots.at(entry.first).meter.funding,w.d.lots.at(entry.first).meter.enabled);fields(io,entry.second);
        auto &a=w.p.places.at(entry.first);io(a.workers.size());for(auto id:a.workers)io(id);
        auto &g=w.e.firms.at(entry.first).goods;io(g.qty[trade::MedicineBox],g.qty[trade::Bandages],g.qty[trade::MedKit]);
    }
    io(s.units.size());for(auto &entry:s.units)fields(io,entry.second);
    io(s.calls.size());for(auto &entry:s.calls)fields(io,entry.second);
    io(s.journal.size());for(auto &entry:s.journal)fields(io,entry);
    io(s.stays.size());for(auto &v:s.stays)io(v.call,v.post,v.task,v.until,v.sentenced);
    io(s.land.size());for(auto &v:s.land)io(v.first,v.second.hydrant,v.second.waste,v.second.crime,v.second.risk,v.second.damage,v.second.category);
    io(s.pavement.size());for(auto &v:s.pavement)io(v.first,v.second);
    io(s.pickups.size());for(auto &v:s.pickups){io(v.first,v.second.size());for(auto id:v.second)io(id);}
    for(auto &q:w.p.people)if(q.id&&q.caseID)io(q.id,q.caseID,q.care,q.institution);
    io(0,s.extinguished,s.fireTrips,s.attackMinutes,s.fireTravel,s.towed,s.towMinutes);
    auto extra=[&](auto &c){io(c.waterUsed,c.attack,c.out,c.fireArrival);};
    for(auto &it:s.calls)extra(it.second);
    for(auto &c:s.journal)extra(c);
    io(s.hydrants.size());for(auto &h:s.hydrants)io(h.first,h.second);
    io("END");return out.str();
}
inline bool restore(const string &data,Dispatch &s,World w){
    istringstream in(data);in.imbue(locale::classic());
    auto io=[&](auto &...v){((in>>v),...);};
    Dispatch next;int version=0,minute=0,active=0,arrivals=0,canceled=0,speed=0;
    Id serial=0;string tag;bool enabled=false;
    io(tag,version,minute,serial,active,arrivals,canceled,speed,enabled);
    if(!in||tag!="CA-CIVIC"||(version!=11&&version!=15)||minute!=w.now()||serial!=w.sim.serial||active!=w.p.activeCount)return false;
    config(io,next);int levels[Branches]={};for(auto &v:levels)io(v);
    auto length=[&](){int n=0;if(!(in>>n)||n<0||n>1000000){in.setstate(ios::failbit);return 0;}return n;};
    for(int n=length();n&&in;--n){
        Key k=0;int funding=0;bool on=false;io(k,funding,on);Post f;fields(io,f);
        if(!w.e.firms.count(k)||!w.p.places.count(k)||!w.d.lots.count(k)||f.type<0||f.type>=count)return false;
        auto &b=w.d.lots.at(k);if(b.design.civic!=f.type||b.meter.funding!=funding||b.meter.enabled!=on)return false;
        auto &a=w.p.places.at(k);if(length()!=int(a.workers.size()))return false;
        for(auto id:a.workers){Id other=0;io(other);if(id!=other)return false;}
        auto &g=w.e.firms.at(k).goods;
        for(int i:{trade::MedicineBox,trade::Bandages,trade::MedKit}){int amount=0;io(amount);if(amount!=g.qty[i])return false;}
        next.posts.emplace(k,f);
    }
    for(int n=length();n&&in;--n){
        Unit u;fields(io,u);
        if(!next.posts.count(u.base)||u.model<0||u.model>31||!isfinite(u.water)||u.water<0||u.water>10||u.stage<0||u.stage>Returning||u.task<0||u.task>=Tasks)return false;
        if(u.agent&&(!w.agent(u.agent)||w.agent(u.agent)->unit!=u.id))return false;
        if(!next.units.emplace(u.id,u).second)return false;
    }
    for(int j=0;j<2;j++)for(int n=length();n&&in;--n){
        Incident c;fields(io,c);if(c.type<0||c.type>=Types||c.state<0||c.state>Failed||c.why<0||c.why>15||!isfinite(c.fire)||c.fire<0||c.fire>140||c.detail<0||c.detail>6)return false;
        if(!j)next.calls.emplace(c.id,c);else next.journal.push_back(c);
    }
    for(int n=length();n&&in;--n){
        Stay v{};io(v.call,v.post,v.task,v.until,v.sentenced);
        if(!next.calls.count(v.call)||!next.posts.count(v.post)||v.task<0||v.task>=Tasks)return false;
        next.stays.push_back(v);
    }
    for(int n=length();n&&in;--n){Key k=0;io(k);auto &v=next.land[k];io(v.hydrant,v.waste,v.crime,v.risk,v.damage,v.category);}
    for(int n=length();n&&in;--n){Key k=0;io(k);io(next.pavement[k]);}
    for(int n=length();n&&in;--n){Id k=0;io(k);for(int m=length();m&&in;--m){Id id=0;io(id);next.pickups[k].push_back(id);}}
    auto people=w.p.people;
    for(auto &q:people){q.caseID=q.care=0;q.institution=0;}
    Id id=0;while(in>>id&&id){
        if(!w.p.alive(id))return false;
        auto &q=people[id];io(q.caseID,q.care,q.institution);if(!next.calls.count(q.caseID))return false;
    }
    if(version==15){
        io(next.extinguished,next.fireTrips,next.attackMinutes,next.fireTravel,next.towed,next.towMinutes);
        auto extra=[&](auto &c){io(c.waterUsed,c.attack,c.out,c.fireArrival);};
        for(auto &it:next.calls)extra(it.second);
        for(auto &c:next.journal)extra(c);
        for(int n=length();n&&in;--n){Key k=0;int t=0;io(k,t);if(t<0||t>2)return false;next.hydrants[k]=t;}
    }
    if(!(in>>tag)||tag!="END")return false;
    w.p.people.swap(people);w.p.arrivedFamilies=arrivals;w.p.canceled=canceled;w.p.migration=speed;w.p.arrivalsEnabled=enabled;
    for(int j=0;j<Branches;j++)w.e.fund[funds[j]]=levels[j];
    s=std::move(next);return true;
}
}
