#pragma once
#include "CivicView.hpp"
#include <string>
namespace ca::metro {
using life::Key;
using life::Id;
using civic::World;
using road::flat;
using traffic::Trace;
constexpr int speeds[]={12,14,16,23,32,8,90};
constexpr int seats[]={40,75,4,150,210,90,120};
constexpr const char *modes[]={"Автобус","Трамвай","Такси","Метро","Поезд","Судно","Самолёт"};
constexpr V colors[]={{.12f,.63f,.99f},{1,.27f,.1f},{.98f,.77f,.06f},{.49f,.31f,.96f},{.15f,.76f,.46f},{.12f,.84f,.87f},{.93f,.41f,.68f}};
inline int project(World w,Key k){
    auto it=w.d.lots.find(k);return it==w.d.lots.end()?-1:it->second.design.project;
}
inline V gate(World w,Key k){return w.p.places.at(k).p;}
inline bool usable(World w,Key k){
    if(!w.p.places.count(k)||!w.d.lots.count(k))return false;
    auto &a=w.p.places.at(k);auto &b=w.d.lots.at(k);
    return a.edge>=0&&!a.closed&&(!a.jobs||!a.workers.empty())&&b.meter.reliability>.12f&&b.meter.enabled;
}
inline Trace street(World w,const Surface &s,Key a,Key b,int permit=0){
    Trace out;
    if(!w.p.places.count(a)||!w.p.places.count(b))return out;
    life::Journey j;auto &net=w.sim.net;
    auto &start=w.p.places.at(a);auto &end=w.p.places.at(b);
    if(!permit)j=w.p.routes.best(net,start,end,false);
    else for(auto from:start.doors)if(!net.lanes[from.track].foot)
        for(auto to:end.doors)if(!net.lanes[to.track].foot){
            auto path=net.route(from,to,permit);if(path.empty())continue;
            float cost=0;
            for(int i:path){
                auto &lane=net.lanes[i];
                float len=(i==to.track?to.d:lane.length())-(i==from.track?from.d:0);
                cost+=len*(lane.reserved?.36f:1.f)*(1+net.load[i]);
            }
            if(cost<j.seconds)j={from,to,std::move(path),cost};
        }
    if(!j)return out;
    out.add(gate(w,a));
    for(size_t t=0;t<j.path.size();t++){
        auto &l=w.sim.net.lanes[j.path[t]];
        float from=t?0:j.from.d,to=t+1==j.path.size()?j.to.d:l.length();
        out.add(l.pos(from));
        for(size_t i=0;i<l.p.size();i++)if(l.ds[i]>from&&l.ds[i]<to)out.add(l.p[i]);
        out.add(l.pos(to));
        if(t+1<j.path.size()){
            out.crossings.emplace_back(out.length(),float(j.path[t]));
            auto turn=w.sim.net.turn(j.path[t],j.path[t+1],s);
            for(V q:turn.p)out.add(q);
        }
    }
    out.add(gate(w,b));return out;
}
inline bool berth(const Surface &s,V &p){
    float best=92;V hit{};
    for(int j=0;j<32;j++){
        float a=j*pi/16;
        for(float d=0;d<best;d+=4){
            V q=p+V{cosf(a),0,sinf(a)}*d;
            if(s.ground(q.x,q.z)<-1.6f){best=d;hit=q;break;}
        }
    }
    if(best>=92)return false;
    p={hit.x,.3f,hit.z};return true;
}
struct Strip {Key hub=0;V a{},b{},apron{};};
constexpr const char *buses[]={"Микроавтобус","Стандартный","Малый","Большой","Сочленённый","Двухэтажный","Электробус","Междугородний"};
constexpr const char *trams[]={"Малый","Стандартный","Длинный","Многосекционный","Низкопольный"};
struct Line {
    int id=0,mode=0,color=0,count=1,interval=20,fare=15,period=0,variant=1,last=-5000;
    bool enabled=true,shared=false,streetRail=false;
    string disruption;
    string name;
    vector<Key> stops; // depot, service stops, implicit return to depot
    vector<Trace> legs;
    vector<V> bends;
    int trips=0,riders=0,freight=0,transfers=0,wait=0,minutes=0;
    long long earned=0,expense=0;
    Id order=0;
    int passengersAtStops=0,stopsVisited=0,missed=0;
    double power=0,litres=0;
    int capacity()const{
        constexpr int bus[]={14,40,26,70,100,86,52,48},tram[]={45,75,120,165,98};
        return mode==0?bus[variant%8]:mode==1?tram[variant%5]:mode==2?4:seats[mode]*(variant+1)/2;
    }
    const char *model()const{return mode==0?buses[variant%8]:mode==1?trams[variant%5]:modes[mode];}
    float length()const{float n=0;for(auto &path:legs)n+=path.length();return n;}
    float speed()const{
        if(mode==0){constexpr int kmh[]={48,42,44,40,38,38,45,68};return kmh[variant%8]/3.6f;}
        return speeds[mode]*(.8f+.2f*variant);
    }
    void reverseStops(){
        if(stops.size()<3||stops.size()*2-2>48)return;
        bends.clear();
        for(int i=int(stops.size())-2;i>0;--i)stops.push_back(stops[i]);
    }
    bool scheduled(int t)const{return enabled&&(period==0||(period==3&&t/1440%7>=5)||(period==4&&t/1440%7<5)||((t%1440>=360&&t%1440<1320)?1:2)==period);}
};
struct RideLeg {int first;Key second,from;};
struct Rider {
    Key target=0,stop=0;
    int since=0,vehicle=0,boarded=0;
    life::Activity purpose=life::Home;
    vector<RideLeg> legs;
};
struct Vehicle {
    int id=0,line=0,leg=0,hold=0;
    float distance=0,prior=0;
    vector<Id> passengers;
    int good=-1,cargo=0;
    Key recipient=0;
    float speed=0;
    bool queued=false;
    const char *phase(const Line &l)const{
        if(queued)return "Ждёт освобождения участка";
        if(hold)return l.mode==6?"Наземное обслуживание":l.mode==5?"У причала":"На остановке";
        if(l.mode==6){
            auto &r=l.legs[leg];
            if(r.ds.size()==10){
                const char *steps[]={"К перрону","Руление","Разбег","Набор высоты","В полёте","Снижение","Пробег","К перрону","К терминалу"};
                size_t i=1;while(i<9&&distance>=r.ds[i])++i;return steps[i-1];
            }
        }
        return speed<.01f?"Ожидание":"В пути";
    }
};
struct Transit {
    bool groundAir=false,groundSea=false;float roadWeather=1;
    map<int,Line> lines;
    map<Key,Strip> strips;
    vector<Vehicle> cars;
    unordered_map<Id,Rider> riders;
    map<Key,int> waiting;
    int nextLine=1,nextCar=1,lastTick=-1,epoch=-1;
    const Surface *surface=nullptr;
    vector<Key> taxis;
    int corridor=1,span=7,chartMode=0;
    int cabFare=28,cabTrips=0,announced=0;
    long long cabIncome=0,cabCosts=0;
    struct Day {int day=0;array<int,7> board{};};
    deque<Day> days;
    bool feeder=false;
    string error;
    double routeMs=0;
    bool build(Line &l,World w,const Surface &s){
        auto begin=chrono::steady_clock::now();
        auto fail=[&](const char *why){error=why;return false;};
        if(l.mode<0||l.mode>6||l.stops.size()<3||l.stops.size()>48)return fail("Нужны депо и минимум две остановки");
        vector<Trace> paths;
        for(size_t i=0;i<l.stops.size();++i){
            Key a=l.stops[i],b=l.stops[(i+1)%l.stops.size()];
            int k=project(w,a);
            if(a==b||!w.p.places.count(a)||!w.p.places.count(b)||((!l.order||!i)&&(!matches(k,l.mode)||
               (!i?!depot(k):!station(k)))))return fail("Проверьте тип, готовность и порядок объектов");
            V x=gate(w,a),y=gate(w,b);Trace r;
            if(l.mode==0||l.mode==2||(l.mode==1&&l.shared)||(l.mode==4&&l.streetRail)){
                r=street(w,s,a,b,l.mode==0?1:l.mode==1?2:l.mode==4?3:0);
                if((l.mode==1||l.mode==4)&&!r.length())return fail("Соедините остановки улицами с рельсами");
            }
            else if(l.mode==5){
                if(!berth(s,x)||!berth(s,y))return fail("Нужна глубокая вода в пределах 92 м");
                auto water=[&](V u,V v){
                    int n=max(1,int(ceil(flat(v-u)/3)));
                    for(int t=0;t<=n;t++){
                        V q=u+(v-u)*(float(t)/n);
                        if(s.ground(q.x,q.z)>-.7f)return false;
                        r.add(q);
                    }
                    return true;
                };
                if(!water(x,y)){
                    r={};V u=x;
                    int n=max(2,int(fabsf(y.z-x.z)/5));
                    for(int t=0;t<=n;t++){
                        float z=x.z+(y.z-x.z)*float(t)/n;V v{Surface::river(z),.3f,z};
                        if(!water(u,v))return fail("Нет судоходного пути");
                        u=v;
                    }
                    if(!water(u,y))return fail("Причал отделён сушей");
                }
            }else if(l.mode==6){
                if(!strips.count(a)||!strips.count(b))return fail("Задайте ВПП и перрон для каждого узла");
                auto &u=strips.at(a);auto &v=strips.at(b);
                auto high=[](V q){return V{q.x,530,q.z};};
                r.add(x);r.add(u.apron);r.add(u.a);r.add(u.b);
                r.add(high(u.b+unit(u.b-u.a)*370));r.add(high(v.a-unit(v.b-v.a)*370));
                r.add(v.a);r.add(v.b);r.add(v.apron);r.add(y);
            }else{
                auto height=[&](int t){return t==Elevated?9.f:t==SurfaceStop?0.f:l.mode==3?-13.f:l.mode==4&&l.shared?8.f:0.f;};
                V c=i<l.bends.size()&&flat(l.bends[i])>.1f?l.bends[i]:(x+y)*.5f;
                int n=max(3,int((flat(c-x)+flat(y-c))/5));
                for(int j=0;j<=n;j++){
                    float t=float(j)/n;
                    V q=x*((1-t)*(1-t))+c*(2*t*(1-t))+y*(t*t);
                    float h=s.ground(q.x,q.z),z=mix(height(k),height(project(w,b)),t);
                    q.y=(z<0?h:max(0.f,h))+z+.17f;
                    if(h<0&&z==0)q.y=5;
                    r.add(q);
                }
            }
            if(r.length()<3)return fail("Нет связного маршрута между остановками");
            paths.push_back(std::move(r));
        }
        l.legs=std::move(paths);error.clear();l.disruption.clear();
        routeMs+=chrono::duration<double,milli>(chrono::steady_clock::now()-begin).count();
        return true;
    }
    bool serves(Key key)const{
        for(auto &entry:lines){
            auto &stops=entry.second.stops;
            if(find(stops.begin(),stops.end(),key)!=stops.end())return true;
        }
        return false;
    }
    long long price(const Line &l)const{
        if(l.mode!=1&&l.mode!=3&&l.mode!=4)return 0;
        auto found=lines.find(l.id);
        // Keep track already paid for when editing fares, fleet or timetable.
        long long cost=0;
        for(size_t i=0;i<l.legs.size();i++){
            const auto &path=l.legs[i];
            bool reused=false;
            if(found!=lines.end()&&found->second.mode==l.mode){
                auto &old=found->second;
                for(size_t j=0;j<old.stops.size();++j){
                    if(l.stops[i]!=old.stops[j]||l.stops[(i+1)%l.stops.size()]!=old.stops[(j+1)%old.stops.size()])continue;
                    auto &prev=old.legs[j];
                    if(prev.p.size()==path.p.size()&&equal(path.p.begin(),path.p.end(),prev.p.begin(),[](V a,V b){
                        return flat(a-b)<.01f&&fabsf(a.y-b.y)<.01f;
                    })){reused=true;break;}
                }
            }
            if(!reused)cost+=int(path.length())*(l.mode==3?94:27);
        }
        return cost;
    }
    bool commit(Line l,World w,const Surface &s){
        if(!build(l,w,s))return false;
        if(l.interval<1||l.count<1||l.count>20||l.variant<0||l.variant>7||l.fare<0||l.period<0||l.period>4){
            error="Проверьте параметры рейса";return false;
        }
        int k=project(w,l.stops[0]);
        if(k==ElectricGarage)l.variant=6;
        if(l.mode==0&&l.variant==6&&k!=ElectricGarage){error="Для электробуса нужно зарядное депо";return false;}
        int size=0;for(auto &it:lines)if(it.first!=l.id&&it.second.stops.front()==l.stops.front())size+=it.second.count;
        if(l.count+size>list[k].capacity){error="Не хватает мест в депо";return false;}
        if(l.id&&busy(l.id)){error="Отключите линию и дождитесь возврата машин";return false;}
        long long cost=price(l);
        if(!w.e.afford(cost)){error="Не хватает денег на пути";return false;}
        w.e.transfer(w.e.cash,w.e.external,cost,money::Road,l.stops.front());
        if(!l.id)l.id=nextLine++;
        if(l.name.empty())l.name=string(modes[l.mode])+" №"+to_string(l.id);
        lines[l.id]=std::move(l);return true;
    }
    bool busy(int id)const{
        for(auto &c:cars)if(c.line==id)return true;
        for(auto &it:riders)for(auto &leg:it.second.legs)if(leg.first==id)return true;
        return false;
    }
    static bool electric(const Line &l,int depotType){
        return l.mode==1||l.mode==3||l.mode==4||depotType==ElectricGarage||depotType==CabEV;
    }
    static float energy(const Line &l){return l.length()*.001f*(l.mode==3||l.mode==4?6.f:l.mode==1?3.f:l.mode==2?.21f:1.45f);}
    const char *blocked(const Line &l,World w)const{
        if(!l.enabled)return "Отключена";
        if(!l.disruption.empty())return l.disruption.c_str();
        if(!l.scheduled(w.now()))return "Вне расписания";
        if(!w.e.fund[budgets[Bus+l.mode]])return "Нет финансирования";
        for(auto k:l.stops){
            if(!w.d.lots.count(k)||!w.p.places.count(k)||w.p.places.at(k).edge<0)return "Нет подъезда к остановке";
            auto &a=w.p.places.at(k);auto &m=w.d.lots.at(k).meter;
            if(!l.order||k==l.stops.front()){
                if(a.jobs&&a.workers.empty())return "Нет работников";
                if(m.ratio(0)<.1f)return "Нет электричества";
                if(!usable(w,k))return "Недоступны вода, стоки или объект";
            }
        }
        auto depotType=project(w,l.stops.front());
        if(electric(l,depotType)&&w.d.lots.at(l.stops.front()).meter.charge<energy(l))return "Зарядка · недостаточно энергии";
        return nullptr;
    }
    bool active(const Line &l,World w)const{
        return !blocked(l,w);
    }
    bool walk(World w,life::Citizen &p,Key to,life::Activity goal,V eye){
        if(p.where==to&&!p.moving){p.doing=goal;return true;}
        feeder=w.p.onlyWalk=true;bool ok=w.p.start(p,to,goal,w.sim,eye);feeder=w.p.onlyWalk=false;return ok;
    }
    bool choose(World w,life::Citizen &p,Key to,life::Activity purpose,V eye){
        if(feeder||(lines.empty()&&taxis.empty())||riders.count(p.id)||p.family>=w.e.budgets.size())return false;
        auto &a=w.p.places.at(p.where);auto &b=w.p.places.at(to);
        if(flat(a.p-b.p)<85)return false;
        auto begin=chrono::steady_clock::now();
        struct Choice {float score=1e8f;Key start=0;vector<RideLeg> legs;};
        map<Key,Choice> best;
        auto walkCost=[&](Key x,Key y)->float{
            if(x==y)return 0;
            if(flat(gate(w,x)-gate(w,y))>170)return 1e9f;
            return w.p.routes.best(w.sim.net,w.p.places.at(x),w.p.places.at(y),true).seconds;
        };
        vector<Line*> available;
        for(auto &it:lines)if(!it.second.order&&active(it.second,w)){
            auto &l=it.second;available.push_back(&l);
            for(size_t i=1;i<l.stops.size();i++){
                Key k=l.stops[i];float cost=walkCost(p.where,k);
                if(cost<best[k].score)best[k]={cost,k,{}};
            }
        }
        // Relax ordered stops. A transfer requires a reachable pedestrian link.
        for(int pass=0;pass<3;++pass){
            auto prior=best;
            for(auto l:available)for(size_t i=1;i+1<l->stops.size();i++){
                Key k=l->stops[i];Choice src;
                for(auto &entry:prior){
                    if((entry.second.legs.empty()&&entry.first!=k)||entry.second.score>=src.score)continue;
                    float cost=entry.second.score+walkCost(entry.first,k);
                    if(cost<src.score){src=entry.second;src.score=cost;}
                }
                if(!src.start||waiting[k]>=list[project(w,k)].capacity)continue;
                float t=src.score+l->interval*.25f+l->fare*.38f+waiting[k]*.5f;
                for(size_t j=i+1;j<l->stops.size();j++){
                    t+=l->legs[j-1].length()/l->speed()+2;
                    auto &dst=best[l->stops[j]];
                    if(t>=dst.score)continue;
                    if(l->stops[j]==k)continue;
                    dst=src;dst.score=t;dst.legs.push_back({l->id,l->stops[j],k});
                }
            }
        }
        float score=w.p.routes.best(w.sim.net,a,b,true).seconds;
        if(w.p.families[p.family].cars)score=min(score,flat(a.p-b.p)/9+64);
        Choice out;
        for(auto &it:best)if(!it.second.legs.empty()){
            float t=it.second.score+walkCost(it.first,to);if(t<score){score=t;out=it.second;}
        }
        if(surface&&!taxis.empty()&&p.age>=16&&w.e.fund[budgets[Taxi]]){
            int fare=cabFare+int(flat(a.p-b.p)*cabFare/750.f);
            Key base=0;float bestTime=score;
            if(w.e.budgets[p.family].cash>=fare)for(Key k:taxis){
                if(!usable(w,k)||k==p.where||k==to)continue;
                int count=0;for(auto &entry:lines)if(entry.second.stops.front()==k)count+=entry.second.count;
                if(count>=min(list[project(w,k)].capacity,int(w.p.places.at(k).workers.size())*2))continue;
                float time=(flat(gate(w,k)-a.p)+flat(a.p-b.p))/13+fare*.55f+9;
                if(time<bestTime){base=k;bestTime=time;}
            }
            if(base){
                Line cab;cab.mode=2;cab.order=p.id;cab.stops={base,p.where,to};cab.fare=fare;cab.color=2;
                if(build(cab,w,*surface)&&active(cab,w)){
                    cab.id=nextLine++;out.start=p.where;out.legs={{cab.id,to,p.where}};
                    lines.emplace(cab.id,std::move(cab));
                }
            }
        }
        routeMs+=chrono::duration<double,milli>(chrono::steady_clock::now()-begin).count();
        if(out.legs.empty())return false;
        int amount=0;for(auto leg:out.legs){
            auto &line=lines.at(leg.first);amount+=line.order?line.fare:w.e.council.fare(line.fare,p.age>=65||p.schoolKey);
        }
        if(w.e.budgets[p.family].cash<amount||!walk(w,p,out.start,life::Visit,eye)){
            int id=out.legs.front().first;
            if(lines.at(id).order==p.id)lines.erase(id);
            return false;
        }
        p.inTransit=true;riders[p.id]={to,out.start,w.now(),0,0,purpose,out.legs};++waiting[out.start];
        return true;
    }

    // Transfer through existing docks, stock reservations, truck orders and escrow.
    // Only send cargo to a different mode that has an onward stop and lower stock.
    void forwardCargo(World w,const Line &arrived,Key hub,int good,int amount){
        if(!w.market.docks.count(hub)||w.market.busy.count(hub)||!w.p.places.count(hub))return;
        auto &src=w.e.firms.at(hub).goods;
        for(auto &entry:lines){
            auto &other=entry.second;
            if(other.mode<4||other.mode==arrived.mode||!other.enabled||!other.disruption.empty())continue;
            for(size_t j=1;j+1<other.stops.size();++j){
                Key next=other.stops[j],end=other.stops[j+1];
                if(!freightHub(project(w,next))||!freightHub(project(w,end))||!w.e.firms.count(next)||
                   !w.e.firms.count(end)||!w.p.places.count(next)||!w.market.docks.count(next)||
                   flat(gate(w,hub)-gate(w,next))>450)continue;
                auto &stock=w.e.firms.at(next).goods;
                auto &last=w.e.firms.at(end).goods;
                if(!trade::accepts(stock.recipe,good)||!trade::accepts(last.recipe,good))continue;
                int n=min({amount,stock.free(),(src.available(good)-stock.available(good)-stock.incoming[good])/2,12});
                if(n<=0||last.available(good)>=stock.available(good)+n)continue;
                auto quote=w.market.quote(hub,next,good,n,w.e,w.p,w.sim);
                if(w.market.dispatch(quote,good,n,w.e,w.p,w.sim))return;
            }
        }
    }
    void stopAt(World w,Line &l,Vehicle &v,V eye){
        Key k=l.stops[v.leg];
        auto &pop=w.p;
        for(auto it=v.passengers.begin();it!=v.passengers.end();){
            Id id=*it;
            if(!pop.alive(id)||!riders.count(id)){it=v.passengers.erase(it);continue;}
            auto &r=riders.at(id);
            if(r.legs.front().second!=k){++it;continue;}
            it=v.passengers.erase(it);
            auto &p=pop.people[id];p.where=k;p.moving=false;p.target=0;
            l.minutes+=w.now()-r.boarded;
            r.legs.erase(r.legs.begin());r.vehicle=0;r.since=w.now();
            if(r.legs.empty()){
                Key dest=r.target;auto goal=r.purpose;p.inTransit=false;riders.erase(id);
                walk(w,p,dest,goal,eye);
            }else{
                r.stop=r.legs.front().from;
                if(walk(w,p,r.stop,life::Visit,eye)){++waiting[r.stop];++l.transfers;}
                else{p.inTransit=false;riders.erase(id);}
            }
        }
        if(!v.leg)return;
        if(v.cargo&&k==v.recipient&&w.e.firms.count(k)){
            auto &f=w.e.firms.at(k).goods;f.incoming[v.good]-=v.cargo;f.qty[v.good]+=v.cargo;
            l.freight+=v.cargo;
            // Settle only cargo actually unloaded at an operating border terminal.
            V pos=gate(w,k);
            if(surface&&l.enabled&&l.disruption.empty()&&freightHub(project(w,k))&&
               max(abs(pos.x),abs(pos.z))>=surface->region.extent-148&&usable(w,k)){
                int g=v.good,n=min(v.cargo,w.market.quota[g]);
                auto &firm=w.e.firms.at(k);
                Money price=n*trade::base(g)*3/2,fee=n*(l.mode==4?3:l.mode==5?2:8);
                if(n>0&&price>fee&&f.consume(g,n)){
                    w.e.transfer(w.e.external,firm.cash,price,money::Export,k);
                    w.e.transfer(firm.cash,w.e.external,fee,money::Fuel,k);
                    firm.current.sales+=price;firm.current.supplies+=fee;
                    w.e.taxDue(firm.cash,w.e.sector(w.d.lots.at(k)),price,k,firm.current.tax);
                    w.market.quota[g]-=n;w.market.totals.exports[g]+=n;w.market.totals.revenue+=price;
                    v.cargo-=n;
                }
            }
            if(v.cargo)forwardCargo(w,l,k,v.good,v.cargo);
            v.cargo=0;
        }
        if(l.mode>=4&&!v.cargo&&v.leg+1<int(l.stops.size())&&w.e.firms.count(k)){
            Key dest=l.stops[v.leg+1];
            if(freightHub(project(w,k))&&freightHub(project(w,dest))&&w.e.firms.count(dest)){
                auto &from=w.e.firms.at(k).goods,&to=w.e.firms.at(dest).goods;
                for(int g=0;g<trade::Count;g++){
                    if(!trade::accepts(to.recipe,g))continue;
                    int n=min({from.available(g)-to.available(g),to.free(),l.capacity()/4})/2;
                    if(n<=0||!to.hold(g,n))continue;
                    if(!from.consume(g,n)){to.incoming[g]-=n;continue;}
                    v.good=g;v.cargo=n;v.recipient=dest;break;
                }
            }
        }
        if(!waiting[k]){l.passengersAtStops+=int(v.passengers.size());++l.stopsVisited;return;}
        for(auto &entry:riders){
            auto &r=entry.second;Id id=entry.first;
            if(r.vehicle||r.stop!=k||r.legs[0].first!=l.id||!pop.alive(id))continue;
            auto &p=pop.people[id];
            if(p.moving||p.where!=k||p.caseID||p.family>=w.e.budgets.size())continue;
            auto &h=w.e.budgets.at(p.family);
            int fare=l.order?l.fare:w.e.council.fare(l.fare,p.age>=65||p.schoolKey);
            if(h.cash<fare||int(v.passengers.size())>=l.capacity())continue;
            if(l.order&&id!=l.order)continue;
            w.e.transfer(h.cash,w.e.cash,fare,money::Sale,k);h.travel+=fare;
            if(days.empty()||days.back().day!=w.p.day())days.push_back({w.p.day()});
            while(days.size()>366)days.pop_front();
            ++days.back().board[l.mode];
            if(l.order)cabIncome+=l.fare;
            l.earned+=fare;++l.riders;l.wait+=w.now()-r.since;
            --waiting[k];r.vehicle=v.id;r.boarded=w.now();v.passengers.push_back(id);
            p.mode=l.mode==2?life::Cab:life::Transit;p.moving=true;p.started=w.now();p.target=r.legs.front().second;
        }
        l.passengersAtStops+=int(v.passengers.size());++l.stopsVisited;
        if(int(v.passengers.size())>=l.capacity()&&waiting[k]>0)++l.missed;
    }
    void tick(World w,const Surface &s,V eye){
        surface=&s;
        if(w.now()==lastTick)return;
        lastTick=w.now();
        if(epoch!=int(w.sim.topology)){
            epoch=int(w.sim.topology);
            for(auto &it:lines){
                auto &line=it.second;
                if(!build(line,w,s))line.disruption=error;
                else line.disruption.clear();
            }
        }
        for(auto it=riders.begin();it!=riders.end();){
            auto &r=it->second;
            auto &p=w.p;
            if(!p.alive(it->first)||p.people[it->first].caseID||(!r.vehicle&&(!p.places.count(r.stop)||w.now()-r.since>360))){
                if(!r.vehicle&&waiting[r.stop]>0)--waiting[r.stop];
                if(p.alive(it->first))p.people[it->first].inTransit=false;
                it=riders.erase(it);continue;
            }
            auto &q=p.people[it->first];
            if(!r.vehicle&&!q.moving&&q.where==r.stop)q.until=w.now()+45;
            ++it;
        }
        for(auto it=lines.begin();it!=lines.end();){
            auto &l=it->second;
            if(l.order&&!busy(l.id)){cabTrips+=l.riders;it=lines.erase(it);}
            else ++it;
        }
        if(w.now()%15==1||lastTick==0){
            for(auto &it:w.d.lots){
                int type=it.second.design.project;
                if(type>=0&&depot(type))it.second.meter.traction=type==CabEV?36:0;
            }
            for(auto &it:lines){
                auto &l=it.second;Key k=l.stops.front();
                if(!l.enabled||!w.d.lots.count(k)||!electric(l,project(w,k)))continue;
                auto &m=w.d.lots.at(k).meter;
                m.traction+=min(250.f*l.count,max(12.f,energy(l)*60/l.interval*1.25f));
            }
        }
        map<Key,int> runway;
        auto airport=[&](const Line &l,const Vehicle &v,float advance)->Key{
            if(l.mode!=6)return 0;
            auto &r=l.legs[v.leg];
            float out=r.ds.size()==10?r.ds[3]:85,in=r.ds.size()==10?r.ds[6]:r.length()-85;
            if(v.hold||v.distance<out+10)return l.stops[v.leg];
            if(v.distance+advance>=in-35)return l.stops[(v.leg+1)%l.stops.size()];
            return 0;
        };
        map<int,int> busyCount;map<pair<Key,Key>,int> blocks;
        for(auto &v:cars){
            ++busyCount[v.line];auto &l=lines.at(v.line);
            if(auto key=airport(l,v,0))if(v.distance>0||v.hold)runway.emplace(key,v.id);
            if(v.distance>0)blocks[minmax(l.stops[v.leg],l.stops[(v.leg+1)%l.stops.size()])]=v.id;
        }
        for(auto &it:lines){
            auto &l=it.second;
            if((groundAir&&l.mode==6)||(groundSea&&l.mode==5))continue;
            if((l.order&&l.last>=0)||!active(l,w)||w.now()-l.last<l.interval)continue;
            Key depotKey=l.stops.front();
            int allot=min(l.count,int(w.p.places.at(depotKey).workers.size())*2);
            if(busyCount[l.id]>=min(allot,(l.count*w.e.fund[budgets[Bus+l.mode]]+99)/100))continue;
            if(l.mode==2&&!waiting[l.stops[1]])continue;
            int base=project(w,depotKey);
            float fuel=(l.mode==0||l.mode==2)&&!electric(l,base)?l.length()*.001f*(l.mode==2?.09f:.24f+.002f*l.capacity()):0;
            long long price=0;for(auto &r:l.legs)price+=int(1+r.length()*(l.mode==6?.3f:.04f)*(l.variant+1));
            price+=llround(fuel*56);
            if(!l.order&&w.e.council.on(40))price=price*3/4;
            if(!w.e.afford(price))continue;
            if(l.mode==6){
                Key fuel=0;
                for(auto &site:w.d.lots)if(site.second.design.project==AirFuel&&flat(site.second.center-gate(w,depotKey))<250&&w.e.firms.count(site.first)
                    &&w.e.firms.at(site.first).goods.consume(trade::Fuel,2)){fuel=site.first;break;}
                if(!fuel)continue;
            }
            if(electric(l,base)){
                float used=energy(l);w.d.lots.at(depotKey).meter.charge-=used;l.power+=used;
            }
            l.litres+=fuel;if(l.order)cabCosts+=price;
            w.e.transfer(w.e.cash,w.e.external,price,money::Operation,depotKey);l.expense+=price;
            l.last=w.now();Vehicle v;v.id=nextCar++;v.line=l.id;cars.push_back(v);
        }
        for(auto it=cars.begin();it!=cars.end();){
            auto &v=*it;auto &l=lines.at(v.line);
            v.prior=v.distance;v.queued=false;
            if(!l.disruption.empty()){v.speed=0;++it;continue;}
            if(v.hold>0){--v.hold;++it;continue;}
            Key from=l.stops[v.leg],to=l.stops[(v.leg+1)%l.stops.size()];
            auto block=minmax(from,to);int &owner=blocks[block];
            if(owner&&owner!=v.id){v.speed=0;v.queued=true;++it;continue;}
            if(auto key=airport(l,v,.5f*l.speed())){
                auto &lock=runway[key];
                if(lock&&lock!=v.id){v.queued=true;v.speed=0;++it;continue;}
                lock=v.id;
            }
            owner=v.id;
            auto &path=l.legs[v.leg];float speed=l.speed();if(l.mode<=1&&w.e.council.on(6))speed*=1.15f;
            if((l.mode==1||l.mode==3||l.mode==4)&&(!w.d.lots.count(l.stops.front())||w.d.lots.at(l.stops.front()).meter.ratio(0)<.1f)){
                ++it;continue;
            }
            for(auto crossing:path.crossings)if(crossing.first>=v.distance&&crossing.first-v.distance<speed*.5f+2&&
                crossing.second<w.sim.net.lanes.size()&&!w.sim.green(int(crossing.second)))speed=min(speed,max(0.f,(crossing.first-v.distance-1)*2));
            if(l.mode==6){
                if(path.ds.size()==10){
                    if(v.distance<path.ds[2]||v.distance>=path.ds[7])speed=6;
                    else if(v.distance<path.ds[3])speed=min(speed,9.f+(v.distance-path.ds[2])*.34f);
                    else if(v.distance>=path.ds[6])speed=min(speed,6.f+(path.ds[7]-v.distance)*.37f);
                }else if(v.distance<85||path.length()-v.distance<85)speed=6;
            }
            if(l.mode<=2)speed*=roadWeather;
            if(l.mode==5)speed=min(speed,1.3f+.08f*min(v.distance,path.length()-v.distance));
            if(l.mode<=2){
                V pos=path.pos(v.distance);
                for(auto &a:w.sim.agents)if(!a.foot&&a.step==traffic::Travel&&flat(a.p-pos)<12)speed=min(speed,max(1.f,a.speed));
            }
            if(l.mode!=6)speed=min(speed,sqrtf(max(0.f,3.8f*(path.length()-v.distance)))+.3f);
            v.speed=min(speed,v.speed+(l.mode==6?4.f:l.mode==5?.32f:1.75f));
            v.distance+=.5f*v.speed;
            if(v.distance<path.length()){++it;continue;}
            v.leg=(v.leg+1)%int(l.stops.size());v.prior=v.distance=v.speed=0;v.hold=l.mode==6?24:l.mode==5?12:4;
            stopAt(w,l,v,eye);
            if(!v.leg){++l.trips;it=cars.erase(it);}else ++it;
        }
    }
};
}
