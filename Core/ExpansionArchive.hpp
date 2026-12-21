#pragma once
#include "Directory.hpp"
#include <type_traits>
namespace ca::metro {
// A section of a city archive. Finance, lots, people, goods, utility cells and road
// agents belong to their original sections. Never run construction or debit on load.
struct IO {
    istream *in;
    ostream *out;
    bool ok=true;
    template<class T> void scalar(T &v){
        if(!ok)return;
        if constexpr(is_same_v<T,string>){
            if(in){if(!(*in>>quoted(v))||v.size()>32768)ok=false;}else *out<<quoted(v)<<' ';
        }else if constexpr(is_same_v<T,uint8_t>||is_enum_v<T>){
            int n=int(v);if(in){if(!(*in>>n)||n<0||n>255)ok=false;else v=T(n);}else *out<<n<<' ';
        }else{
            if(in){if(!(*in>>v))ok=false;}else *out<<v<<' ';
        }
    }
    template<class... T> void operator()(T&... v){(scalar(v),...);}
    void point(V &v){(*this)(v.x,v.y,v.z);}
    int size(size_t n,int limit=1000000){
        int count=int(n);scalar(count);
        if(!ok||count<0||count>limit){ok=false;return 0;}return count;
    }
    void path(Trace &r){
        int count=size(r.p.size(),131072);
        for(int i=0;i<count;i++){V q{};if(in){point(q);r.add(q);}else point(r.p[i]);}
        if(count<2)ok=false;
    }
    template<class T,class F> void sequence(T &v,F fn,int limit=1000000){
        int n=size(v.size(),limit);if(in)v.resize(n);
        for(auto &item:v){if(!ok)break;fn(item);}
    }
    template<class K,class T,class F> void table(map<K,T> &m,F fn){
        int n=size(m.size());
        if(in)for(int i=0;i<n&&ok;i++){K k{};scalar(k);if(m.count(k)){ok=false;return;}fn(k,m[k]);}
        else for(auto &v:m){auto k=v.first;scalar(k);fn(k,v.second);}
    }
};
inline bool fields(IO io,Expansion &x,World w){
    int minute=w.now(),level=w.e.level,count=w.p.activeCount,version=15;
    string tag="CA-EXPANSION";auto &tr=x.transit;
    io(tag,version,minute,count,level);
    if(!io.ok||tag!="CA-EXPANSION"||(version!=12&&version!=13&&version!=14&&version!=15)||minute!=w.now()||count!=w.p.activeCount||level<1||level>15)return false;
    auto funds=array<int,31>{};copy_n(w.e.fund,31,funds.begin());
    for(int i=0;i<(version>=15?31:29);i++){auto &n=funds[i];io(n);if(n<0||n>150)return false;}
    io(x.last,x.graduates,x.missed,x.enrolled,x.delivered,x.mailTime,x.operations,x.tariff,x.online,x.netUse,x.publish);
    if(version>=15){
        io(x.notifications,x.unread);
        if(x.notifications<0||x.notifications>7||x.unread<0||x.unread>200)return false;
        io(x.autoFiber,x.autoHeat,x.heatTariff,x.temperature,x.heatOutput,x.heatUsed,x.heatLoss,x.heatDemand,x.heatCost,x.missingInternet);
        for(auto &n:x.subscribers)io(n);
        io.sequence(x.heatRuns,[&](auto &v){io.point(v.first);io.point(v.second);});
    }
    for(auto &n:x.served)io(n);
    for(auto &n:x.demand)io(n);
    io.table(x.sites,[&](Key k,Place &a){
        if(!w.p.places.count(k))io.ok=false;
        int t=project(w,k);io(t,a.signal,a.students,a.visits,a.load,a.mail,a.speed,a.reach,a.land,a.noise,a.air,a.problem,a.since,a.score,a.head,a.cover);
        if(version>=15){
            io(a.mobile,a.wired,a.warmth,a.heat,a.fuel);
            for(auto &n:a.coverage)io(n);
            if(a.warmth<0||a.warmth>100||a.mobile<0||a.mobile>5||!isfinite(a.heat))io.ok=false;
        }
        if(t!=project(w,k)||a.problem>=22)io.ok=false;
    });
    io.sequence(x.land.trees,[&](Sapling &a){
        io.point(a.p);io(a.kind,a.size,a.yaw);
        if(io.in)++x.land.foliage[utility::cell(a.p)];
    });
    io.table(x.land.areas,[&](Key k,Area &a){
        io(a.hectares,a.richness);
        io.sequence(a.points,[&](V &v){io.point(v);},96);
        io.sequence(a.cells,[&](V &v){io.point(v);},20000);
        if(a.points.size()<3||!w.d.lots.count(k))io.ok=false;
    });
    io.sequence(x.land.fiber,[&](auto &f){io.point(f.first);io.point(f.second);});
    io.table(tr.strips,[&](Key k,Strip &v){v.hub=k;io.point(v.a);io.point(v.b);io.point(v.apron);});
    io(tr.nextLine,tr.nextCar,tr.epoch,tr.lastTick);
    if(version>=13){
        io(tr.cabFare,tr.cabTrips,tr.cabIncome,tr.cabCosts,tr.announced);
        io.sequence(tr.days,[&](Transit::Day &day){io(day.day);for(auto &n:day.board)io(n);},366);
        if(tr.cabFare<0)io.ok=false;
    }
    io.table(tr.lines,[&](int k,Line &l){
        io(l.id,l.mode,l.color,l.count,l.interval,l.fare,l.period,l.variant,l.last,l.enabled,l.shared,l.name,l.trips,l.riders,l.freight,l.transfers,l.wait,l.minutes,l.earned,l.expense);
        if(version>=15)io(l.streetRail);
        if(version>=14)io(l.disruption);
        if(version>=13)io(l.order,l.passengersAtStops,l.stopsVisited,l.missed,l.power,l.litres);
        io.sequence(l.stops,[&](Key &v){io(v);if(!w.p.places.count(v))io.ok=false;},48);
        io.sequence(l.bends,[&](V &v){io.point(v);},48);
        io.sequence(l.legs,[&](Trace &r){
            io.path(r);
            if(version>=13)io.sequence(r.crossings,[&](auto &v){io(v.first,v.second);if(v.second<0)io.ok=false;},131072);
        },48);
        if(k!=l.id||l.stops.size()!=l.legs.size()||l.stops.size()<3||l.interval<=0||l.count<1||l.count>20||l.variant>7||l.variant<0||l.period<0||l.period>4||l.mode<0||l.mode>6||l.color<0||l.color>6||l.fare<0)io.ok=false;
    });
    unordered_set<Id> aboard;
    io.sequence(tr.cars,[&](Vehicle &v){
        io(v.id,v.line,v.leg,v.hold,v.distance,v.prior,v.good,v.cargo,v.recipient);
        if(version>=14)io(v.speed,v.queued);
        io.sequence(v.passengers,[&](Id &id){io(id);if(!w.p.alive(id)||!aboard.insert(id).second)io.ok=false;},4096);
        if(!tr.lines.count(v.line)||v.leg<0||v.leg>=int(tr.lines.at(v.line).legs.size())||v.good>=trade::Count||v.cargo<0||(v.cargo&&v.good<0)||v.speed<0||v.speed>300)io.ok=false;
    });
    auto rider=[&](Id id,Rider &a){
        io(a.target,a.stop,a.since,a.vehicle,a.boarded,a.purpose);
        io.sequence(a.legs,[&](auto &v){io(v.first,v.second,v.from);if(!tr.lines.count(v.first))io.ok=false;},3);
        if(!w.p.alive(id)||a.legs.empty()||bool(aboard.count(id))!=bool(a.vehicle))io.ok=false;
        if(io.in&&!a.vehicle)tr.waiting[a.stop]++;
    };
    int size=io.size(tr.riders.size());
    if(io.in)for(int i=0;i<size&&io.ok;i++){Id id=0;io(id);rider(id,tr.riders[id]);}
    else for(auto &it:tr.riders){Id id=it.first;io(id);rider(id,it.second);}
    io.sequence(x.post,[&](Letter &p){io(p.office,p.from,p.to,p.sender,p.recipient,p.kind,p.start,p.step,p.hold,p.distance);io.path(p.route);if(p.step<0||p.step>2)io.ok=false;});
    io.sequence(x.feed,[&](Message &m){
        io(m.author,m.site,m.when,m.topic,m.likes,m.text,m.done);
        io.sequence(m.replies,[&](auto &r){io(r.first,r.second);},4096);
    },200);
    for(auto data:{&x.history,&x.archive})io.sequence(*data,[&](Point &p){io(p.minute);for(auto &v:p.value)io(v);},800);
    // Defer all writes to the parent until every record and terminator passed.
    vector<life::Citizen> people;
    vector<life::Family> homes;
    if(io.in){people=w.p.people;homes=w.p.families;}
    auto &residents=io.in?people:w.p.people;auto &families=io.in?homes:w.p.families;
    if(io.size(residents.size())!=int(residents.size()))return false;
    for(auto &p:residents){
        Id id=p.id;io(id,p.schoolKey,p.study,p.lastVisit,p.comfort,p.specialty,p.education,p.inTransit);
        for(auto &v:p.demand)io(v);
        if(id!=p.id||p.education>6||bool(tr.riders.count(id))!=p.inTransit)return false;
    }
    if(io.size(families.size())!=int(families.size()))return false;
    for(auto &h:families)io(h.electric,h.fuel,h.condition);
    // Restore only stationary private cars. The parent owns moving cars and reservations.
    auto stationary=[](const traffic::Agent &v){
        return v.family&&v.step==traffic::Parked&&!v.returning&&!v.driverOf;
    };
    float credit=w.p.admissionCredit;int cab=w.p.taxiArrivals,car=w.p.carArrivals;
    vector<traffic::Agent> parked,displaced;
    uint32_t serial=w.sim.serial;
    if(version>=14){
        io(credit,cab,car);
        if(credit<0||credit>4||cab<0||car<0)return false;
        unordered_set<uint32_t> ids;
        unordered_set<int> taken;
        if(io.in){
            for(auto &v:w.sim.agents)if(!stationary(v))ids.insert(v.id);
            for(size_t j=0;j<w.sim.net.spaces.size();++j)
                if(ids.count(w.sim.net.spaces[j].owner)&&w.sim.net.spaces[j].owner)taken.insert(int(j));
        }else{
            for(auto &v:w.sim.agents)if(stationary(v))parked.push_back(v);
            displaced=w.sim.displaced;
        }
        for(auto ptr:{&parked,&displaced})io.sequence(*ptr,[&](traffic::Agent &v){
            io(v.id,v.family,v.person,v.kind,v.travelled,v.goal.site);
            io.point(v.p);io.point(v.heading);
            if(!io.in)return;
            if(!v.id||!ids.insert(v.id).second||!v.family||v.family>=families.size()||
               v.kind<0||v.kind>traffic::Bike||v.travelled<0||v.id==UINT32_MAX){io.ok=false;return;}
            serial=max(serial,v.id);v.step=traffic::Parked;
            if(ptr==&displaced)return;
            int k=w.sim.findSlot(v.p,v.goal.site);
            if(k<0||!taken.insert(k).second){io.ok=false;return;}
            auto &slot=w.sim.net.spaces[k];
            v.goal=slot.entry;v.p=slot.p;v.route={v.goal.track};
        },200000);
    }
    money::Council pending;
    if(version>=15){
        auto &c=io.in?pending:w.e.council;
        io(c.next,c.rules,c.advanced,c.towFee,c.parkingFee,c.recipients,c.poor,c.support,c.policyCost);
        for(auto &n:c.brackets)io(n);
        for(auto &n:c.extra)io(n);
        for(auto &n:c.relief)io(n);
        for(auto &n:c.benefits)io(n);
        for(auto &n:c.taxes)io(n);
        if(c.next<1||c.next>1000000||c.rules>>money::lawCount||(c.on(1)&&c.on(2)))return false;
        io.table(c.areas,[&](int id,money::Borough &d){
            io(d.name,d.type,d.color,d.tax,d.rules,d.revenue);
            if(id<1||id>=c.next||d.type<0||d.type>=9||d.color<0||d.color>=6||d.tax<0||d.tax>200||d.rules>>money::lawCount){io.ok=false;return;}
            int n=io.size(d.cells.size(),16384);
            if(io.in)for(int j=0;j<n&&io.ok;j++){
                int cell=0;io(cell);
                if(cell<0||cell>=16384||!c.owners.emplace(cell,id).second){io.ok=false;return;}
                d.cells.insert(cell);
            }else for(int cell:d.cells)io(cell);
        });
        io.sequence(c.decisions,[&](auto &v){
            io(v.minute,v.area,v.rule,v.enabled);
            if(v.rule<1||v.rule>money::lawCount)io.ok=false;
        },256);
    }
    string end="END";io(end);
    if(!io.ok||end!="END")return false;
    if(io.in){
        if(version>=14){
            auto &sim=w.sim;
            sim.serial=serial;sim.displaced.swap(displaced);
            auto &v=sim.agents;
            for(auto &a:v)if(stationary(a)&&a.goal.space>=0)sim.net.spaces[a.goal.space].owner=0;
            v.erase(remove_if(v.begin(),v.end(),stationary),v.end());
            for(auto &a:parked){
                sim.net.spaces[a.goal.space].owner=a.id;
                v.push_back(std::move(a));
            }
            sim.index();w.p.admissionCredit=credit;w.p.taxiArrivals=cab;w.p.carArrivals=car;
        }
        pending.index(w.d);w.e.council=std::move(pending);
        w.e.level=level;copy(funds.begin(),funds.end(),w.e.fund);
        w.p.people.swap(people);w.p.families.swap(homes);
    }
    return true;
}
inline string save(Expansion &x,World w){
    ostringstream stream;stream.imbue(locale::classic());stream<<setprecision(9);
    return fields({nullptr,&stream},x,w)?stream.str():string{};
}
inline bool restore(Expansion &x,World w,const string &text){
    istringstream stream(text);stream.imbue(locale::classic());Expansion candidate;
    if(!fields({&stream,nullptr},candidate,w))return false;
    for(auto &it:candidate.sites)w.d.lots.at(it.first).internet=it.second.signal;
    x=std::move(candidate);x.attach(w);x.facilities(w);return true;
}
// Caller owns the recovery copy and the original city. Migration never
// overwrites a nonempty backup or applies the section to another parent.
inline bool migrate14(Expansion &x,World w,const string &source,string &backup){
    if(source.compare(0,18,"\"CA-EXPANSION\" 14 ")!=0||!backup.empty())return false;
    backup=source;
    return restore(x,w,backup);
}
}
