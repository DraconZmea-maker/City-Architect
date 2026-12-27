#pragma once
#include "Simulation.hpp"
#include <string>

namespace ca::life {
using Id=uint32_t;
using Key=uint64_t;
using traffic::Simulation;
using traffic::Port;
using traffic::Network;
using road::flat;
using city::Site;
using city::District;
// Days since Monday, 5 January 2026. A separate light offset never changes this clock.
struct Date {int year,month,day;};
inline bool leap(int y){return y%4==0&&(y%100!=0||y%400==0);}
inline int days(int y){return 365+leap(y);}
inline Date calendar(int offset){
    int y=2026,d=4+offset,m=0;
    while(d<0)d+=days(--y);
    while(d>=days(y))d-=days(y++);
    int lengths[]={31,28+int(leap(y)),31,30,31,30,31,31,30,31,30,31};
    while(d>=lengths[m])d-=lengths[m++];
    return {y,m+1,d+1};
}
inline int ageAt(int birth,int day){
    Date today=calendar(day),b=calendar(birth);
    return today.year-b.year-(today.month*100+today.day<b.month*100+b.day);
}
inline int range(int age){return age<3?0:age<13?1:age<18?2:age<30?3:age<65?4:5;}
enum Activity:uint8_t {Home,Sleep,Job,Groceries,Dining,Stroll,Visit,Rest,Relocate,Arrive,Depart};
inline constexpr const char *activity[]={"Дома","Сон","Работа","За покупками","В кафе","Прогулка","В гостях","Отдых","Переезд","Заселение","Выезд"};
enum Status:uint8_t {Solo,Married,Child,Sharing,Widowed};
inline constexpr const char *status[]={"Без пары","В браке","В семье родителей","С соседями","Вдовство"};
inline constexpr const char *school[]={"Без образования","Начальное","Среднее","Профессиональное","Высшее","Специализированное высшее","Научная квалификация"};
enum Need {Housing,Employment,Food,Leisure,Safety,Health,Learning,Access,Comfort,NeedCount};
enum Mode:uint8_t {Walking,Car,Cab,Transit};
struct Citizen {
    Key home=0,work=0,where=0,target=0,schoolKey=0;bool inTransit=false;
    int study=0,lastVisit=-1,comfort=0;
    uint8_t specialty=0;
    array<uint8_t,28> demand{};
    Id id=0,family=0,relative=0,surname=0;
    Id caseID=0;int care=0;Key institution=0;
    int birth=0,started=0,until=0,lastDay=-1,lastOut=-1,lastSearch=-1,income=0;
    uint16_t travel=0;
    uint8_t age=0,education=0,health=100,happy=75;
    bool female=false,moving=false,hasCar=false,delayed=false,rode=false;
    Status relation=Solo;
    Mode preferred=Walking,mode=Walking;
    Activity doing=Home,goal=Home;
    array<uint8_t,NeedCount> needs{};
    bool eligible()const{return age>=18&&age<65;}
    string name()const{
        static const char *men[]={"Антон","Марк","Иван","Павел","Денис","Лев","Артур","Роман","Юрий","Максим","Эмиль","Илья","Тимур","Алексей","Михаил","Никита"};
        static const char *women[]={"Анна","Дарья","Мария","Кира","Полина","Вера","Ольга","Елена","София","Лидия","Лилия","Яна","Виктория","Нина","Ирина","Алиса"};
        static const char *last[]={"Крылов","Титов","Орлов","Петров","Лебедев","Карпов","Жуков","Белов","Макаров","Сергеев","Громов","Зайцев","Иванов","Андреев","Быков","Мельников","Волков","Павлов","Котов","Соколов","Борисов","Поляков","Смирнов","Васильев"};
        auto index=scramble(id)%16;
        return string(female?women[index]:men[index])+" "+last[scramble(surname)%24]+(female?"а":"");
    }
};
struct Family {
    Key home=0;
    Id id=0;
    array<Id,6> members{};
    int count=0,cars=0,away=0,income=0,expenses=0,rooms=1,welfare=75;
    int settled=0,lastBirth=-2000,stress=0;
    bool couple=false,electric=false;int fuel=100,condition=100;
};
struct Address {
    V p{};
    int utilityStress=0,illnessRisk=0,sanitation=0;
    int reserved=0,waiting=0;
    int edge=-1,capacity=0,apartments=0,jobs=0,occupied=0,sector=0,qualification=0;
    bool cafe=false,closed=false;int rent=0;
    vector<Id> families,workers;
    vector<Port> doors;
    Port gate,landing;
    Port carGate;
    int freeBeds()const{return int(families.size())+waiting<apartments?capacity-occupied-reserved:0;}
};
struct Snapshot {
    int count=0,families=0,average=0,happy=0,workers=0,jobless=0,vacancies=0,homes=0,beds=0;
    int capacity=0,reserved=0,reachable=0;
    int in=0,out=0,born=0,died=0,delta=0;
    array<int,6> ages{};
    int unemployment()const{return 100*jobless/max(1,workers+jobless);}
};
struct Journey {
    Port from,to;
    vector<int> path;
    float seconds=1e9f;
    explicit operator bool()const{return !path.empty();}
};
struct RouteIndex {
    unordered_map<uint64_t,vector<int>> cache;
    vector<int> source;
    int epoch=-1;
    void rebuild(const Network &net){
        cache.clear();source.assign(net.lanes.size(),-1);
        deque<int> q;
        for(int i=0;i<int(source.size());i++){
            if(!net.lanes[i].reserved&&!net.lanes[i].foot&&any_of(net.inbound.begin(),net.inbound.end(),[&](Port p){return p.track==i;})){
                q.push_back(i);source[i]=i;
            }
        }
        while(!q.empty()){
            int i=q.front();q.pop_front();
            for(int k:net.lanes[i].next)if(!net.lanes[k].reserved&&source[k]<0){source[k]=source[i];q.push_back(k);}
        }
    }
    Journey plan(const Network &net,Port a,Port b){
        if(a.track<0||b.track<0||(a.track==b.track&&b.d<=a.d+3))return {};
        uint64_t key=uint64_t(a.track)<<32|uint32_t(b.track);
        auto it=cache.find(key);
        if(it==cache.end()){
            if(cache.size()>=4096)cache.clear();
            it=cache.emplace(key,net.route(a,b)).first;
        }
        auto &route=it->second;if(route.empty())return {};
        float seconds=0;
        for(int i:route){
            auto &l=net.lanes[i];
            float length=(i==b.track?b.d:l.length())-(i==a.track?a.d:0);
            seconds+=length*(1+net.load[i]*4)/l.limit;
            if(i!=b.track)seconds+=l.rule==road::Rule::Signal?9:3;
        }
        return {a,b,route,seconds};
    }
    Journey best(const Network &net,const Address &a,const Address &b,bool foot){
        Journey result;
        for(auto x:a.doors)if(net.lanes[x.track].foot==foot)
            for(auto y:b.doors)if(net.lanes[y.track].foot==foot){
                auto test=plan(net,x,y);
                if(test.seconds<result.seconds)result=std::move(test);
            }
        return result;
    }
};
struct Distant {
    Id person;
    Journey route;
    int end;
    bool foot;
};
struct Population {
    vector<Citizen> people{Citizen{}};
    vector<Family> families{Family{}};
    unordered_map<Key,Address> places;
    // Rebuilt by the dispatcher from live calls, including after a restore.
    unordered_set<Key> burning,unsafeHomes;
    float walkPenalty=1;
    unordered_map<Key,Key> refuge;
    bool evacuate(Citizen &p,Simulation &sim){
        if(!burning.count(p.where)||!places.count(p.where)||p.inTransit||p.moving||p.caseID)return false;
        auto &origin=places.at(p.where);
        Key target=refuge[p.where];
        if(!places.count(target)||burning.count(target)||places.at(target).closed){
            vector<pair<float,Key>> safe;
            for(auto &entry:places){
                auto &a=entry.second;if(a.closed||a.doors.empty()||burning.count(entry.first))continue;
                float dist=flat(a.p-origin.p);if(dist>=40&&dist<650)safe.emplace_back(dist,entry.first);
            }
            sort(safe.begin(),safe.end());target=0;
            for(auto &v:safe)if(routes.best(sim.net,origin,places.at(v.second),true)){
                target=v.second;break;
            }
            refuge[p.where]=target;
        }
        if(!target)return false;
        auto path=routes.best(sim.net,origin,places.at(target),true);
        if(!path){refuge.erase(p.where);return false;}
        if(!sim.launch(path.from,path.to,0,0,p.id,&path.path))return false;
        p.mode=Walking;p.goal=Stroll;p.started=minute;p.delayed=false;p.target=target;p.moving=true;
        return true;
    }
    vector<Key> homes,shops,employers,streets;
    unordered_map<int,vector<Key>> opportunities;
    vector<vector<int>> parking;
    vector<Distant> distant;
    int distantCars=0,distantWalks=0;
    struct Receipt {Id buyer;Key place;Activity purpose;bool car;};
    vector<Receipt> receipts;
    bool economic=false;
    int attractionBias=0;
    array<int,6> marketBias{};
    function<bool(Id)> affordable;
    function<void(Id,bool)> purchaseReceipt;
    static constexpr Id purchaseTag=0x40000000u;
    RouteIndex routes;
    Snapshot stats;
    deque<Snapshot> history;
    array<int,11> completed{};
    array<vector<Id>,12> schedule;
    int servicePenalty=0;
    uint64_t generation=~uint64_t(0),topology=~uint64_t(0);
    int minute=510,speed=1,baseline=0,lastArrival=480,arrived=0,departed=0,births=0,deaths=0;
    int activeCount=0,lastCensus=-1;
    size_t admission=0;
    float admissionCredit=1;
    int taxiArrivals=0,carArrivals=0;
    int migration=100,arrivedFamilies=0,canceled=0;
    bool arrivalsEnabled=true,expanded=false,onlyWalk=false;
    function<bool(Citizen&,Key,Activity,V)> ride;
    function<bool(Citizen&,Simulation&,V)> outing;
    const char *migrationState="Проверка жилья",*lastCancel="Нет";
    struct Loss {Id person;Key where;};
    vector<Loss> losses;
    double carry=0;
    Id single=0;
    // Only the lead member needs a vehicle for the household's arrival.
    Id travellingAs(Id id)const{
        auto &p=people[id];auto &h=families[p.family];
        return p.moving&&(p.goal==Arrive||p.goal==Depart)&&h.count?h.members[0]:id;
    }
    double elapsed(double dt,bool running)const{return running?dt*speed:0;}
    int day()const{return minute/1440;}
    int hour()const{return minute%1440;}
    double solarHour(double ahead=0)const{return fmod((hour()+carry+2*ahead)/60.,24.);}
    void setTime(int minutes){minute=day()*1440+clamp(minutes,0,1439);carry=0;}
    bool alive(Id id)const{return id&&id<people.size()&&people[id].id;}
    static int tile(V p){return zone::bucket(p,256);}
    static void remove(vector<Id> &v,Id id){v.erase(std::remove(v.begin(),v.end(),id),v.end());}
    static int pct(int n){return clamp(n,0,100);}
    void settle(Family &h,Key home){
        auto &a=places.at(home);
        h.home=home;h.settled=day();a.families.push_back(h.id);a.occupied+=h.count;
        for(int i=0;i<h.count;i++)people[h.members[i]].home=home;
    }
    void release(Family &h){
        if(!places.count(h.home))return;
        auto &a=places.at(h.home);remove(a.families,h.id);a.occupied-=h.count;
    }
    void quit(Citizen &p){
        if(p.work&&places.count(p.work))remove(places.at(p.work).workers,p.id);
        p.work=0;p.income=0;
    }
    void stop(Citizen &p,Simulation &sim){
        sim.cancel(p.id);p.rode=false;
        if(p.hasCar){--families[p.family].away;p.hasCar=false;}
        p.moving=false;p.target=0;p.where=p.home;p.doing=p.goal=Home;
    }
    bool exitCity(Family &h,Simulation &sim){
        if(!h.count||!places.count(h.home))return false;
        auto &a=places.at(h.home);Id driver=h.members[0];
        auto departing=[&](bool drive){
            for(int i=0;i<h.count;i++){
                auto &q=people[h.members[i]];q.moving=true;q.started=minute;
                q.mode=drive?Car:Walking;q.goal=Depart;q.target=0;
            }
            return true;
        };
        for(auto &v:sim.agents)if(v.family==h.id&&v.step==traffic::Parked&&!v.returning&&flat(v.p-a.p)<82){
            for(auto x:a.doors)if(!sim.net.lanes[x.track].foot){
                auto &slot=sim.net.spaces[v.goal.space];
                x.space=v.goal.space;x.d=sim.net.lanes[x.track].project(slot.parking?slot.gate:v.p);
                for(auto end:sim.net.outbound){
                    auto trip=routes.plan(sim.net,x,end);
                    if(trip&&sim.depart(v,x,end,std::move(trip.path))){
                        v.person=driver;v.passengers=h.count;return departing(true);
                    }
                }
            }
        }
        for(auto door:a.doors)if(routes.source[door.track]>=0){
            auto in=routes.plan(sim.net,{routes.source[door.track],0},door);if(!in)continue;
            for(auto end:sim.net.outbound)if(!sim.net.lanes[end.track].foot){
                auto out=routes.plan(sim.net,door,end);if(!out)continue;
                if(!sim.launch(in.from,door,h.count>4?traffic::Van:traffic::Taxi,0,driver,&in.path))break;
                auto &cab=sim.agents.back();cab.externalTaxi=true;cab.pickupCount=h.count;
                cab.onward=end;cab.taxiRoute=std::move(out.path);return departing(true);
            }
        }
        return false;
    }
    void leave(Family &h,Simulation &sim){
        release(h);
        auto &held=sim.displaced;
        held.erase(remove_if(held.begin(),held.end(),[&](auto &v){return v.family==h.id;}),held.end());
        for(auto &v:sim.agents)if(v.family==h.id&&v.step==traffic::Parked){
            if(v.goal.space>=0)sim.net.spaces[v.goal.space].owner=0;
            v.step=traffic::Done;
        }
        for(int i=0;i<h.count;i++){
            auto &p=people[h.members[i]];stop(p,sim);quit(p);p.id=0;
            ++departed;--activeCount;
        }
        h.count=0;
    }
    Key vacancy(int n,Key skip=0,const Simulation *entry=nullptr){
        if(homes.empty())return 0;
        Key choice=0;int score=-1000;
        for(int j=0;j<min(24,int(homes.size()));j++){
            Key k=homes[admission++%homes.size()];auto &a=places.at(k);
            if(k==skip||a.sanitation>=30||a.freeBeds()<n||a.gate.track<0)continue;
            if(entry&&!entry->room(a.gate.track,0,4.2f))continue;
            int rank=-min(20,a.freeBeds()-n);
            rank-=a.rent/120;
            if(!a.families.empty())rank+=families[a.families.back()].welfare-75;
            if(rank>score){score=rank;choice=k;}
        }
        ++admission; // rotate equal-ranked homes even when a full scan wraps
        return choice;
    }
    void sync(Simulation &sim,const District &district){
        if(generation==district.generation&&topology==sim.topology)return;
        auto &net=sim.net;
        bool changed=topology!=sim.topology;
        if(changed){
            routes.rebuild(net);
            for(auto &r:distant)if(alive(r.person))stop(people[r.person],sim);
            distant.clear();distantCars=distantWalks=0;
        }
        generation=district.generation;topology=sim.topology;
        for(auto &pair:boarding)for(auto &v:sim.agents)if(v.id==pair.second.car)v.driverOf=0;
        for(auto &pair:boarding)if(alive(pair.first))stop(people[pair.first],sim);
        boarding.clear();
        homes.clear();shops.clear();employers.clear();streets.clear();opportunities.clear();
        parking.assign(net.byEdge.size(),{});
        for(size_t i=0;i<net.spaces.size();i++)parking[net.lanes[net.spaces[i].entry.track].edge].push_back(int(i));
        unordered_map<Key,Address> next;
        for(auto &item:district.lots){
            const Site &b=item.second;Key k=b.key;
            if((b.phase!=city::Phase::Ready&&!(b.level>1&&places.count(k))))continue;
            int e=net.lookup.count(b.roadUID)?net.lookup.at(b.roadUID):-1;
            Address a;a.p=b.streetGate;a.edge=e;a.capacity=b.units(true);a.jobs=b.units(false);
            a.apartments=a.capacity?(b.home()?1:(a.capacity+2)/3):0;
            a.sector=b.shop()?3:city::market(b.use);a.cafe=b.kind==city::Cafe||b.kind==city::Restaurant;
            a.qualification=expanded&&b.design.project>=0?(metro::list[b.design.project].group==metro::School||metro::list[b.design.project].group==metro::Compute?3:1):b.design.civic>=0?(expanded?2:0):b.office()?2:b.industrial()?1:0;
            float best=1e9;
            if(e>=0)for(int i:net.byEdge[e]){
                auto &l=net.lanes[i];if(l.length()<10)continue;
                Port port{i,clamp(l.project(a.p),3.6f,l.length()-3.6f),k};
                a.doors.push_back(port);
                if(routes.source[i]<0)continue;
                Port entry{routes.source[i],0};
                if(entry.track==i&&port.d<=4)continue;
                // The directed flood has already proved reachability for every door.
                float rank=flat(net.lanes[entry.track].pos(0)-a.p)/l.limit;
                if(!l.foot&&!l.reserved&&rank<best){a.carGate=entry;a.gate=entry;a.landing=port;best=rank;}
            }
            if(places.count(k)){
                auto &old=places.at(k);
                a.sanitation=old.sanitation;a.utilityStress=old.utilityStress;a.illnessRisk=old.illnessRisk;a.rent=old.rent;a.closed=old.closed;a.jobs=min(a.jobs,old.jobs);
                a.reserved=old.reserved;a.waiting=old.waiting;a.occupied=old.occupied;a.families=std::move(old.families);a.workers=std::move(old.workers);
            }
            if(a.capacity)homes.push_back(k);
            if(b.shop()&&(b.design.project<0||trade::edible(metro::list[b.design.project].good))&&!a.doors.empty())shops.push_back(k);
            if(a.jobs&&!a.doors.empty()){employers.push_back(k);opportunities[tile(a.p)].push_back(k);}
            streets.push_back(k);next.emplace(k,std::move(a));
        }
        places.swap(next);
        for(auto it=pending.begin();it!=pending.end();){
            if(!places.count(it->second.key)){sim.cancel(it->first);it=pending.erase(it);++canceled;lastCancel="Дом снесён";}
            else if(places.at(it->second.key).gate.track<0){auto id=it++->first;admit(id,false,-1,sim);lastCancel="Отключён въезд";}
            else ++it;
        }
        // Only disturbed occupants need reassignment on demolition or disconnection.
        for(auto &item:next){
            auto &a=item.second;
            if(places.count(item.first))continue;
            for(Id id:a.workers)quit(people[id]);
            for(Id id:a.families){
                auto &h=families[id];Key k=vacancy(h.count);
                if(k){settle(h,k);for(int j=0;j<h.count;j++)stop(people[h.members[j]],sim);}
                else leave(h,sim);
            }
        }
        if(changed||any_of(next.begin(),next.end(),[&](auto &it){return !places.count(it.first);})){
            for(auto &p:people)if(p.id){
                if(p.work&&!places.count(p.work))quit(p);
                if((p.where&&!places.count(p.where))||(p.target&&!places.count(p.target)))stop(p,sim);
            }
        }
        lastCensus=-1;
    }
    bool connected(const Citizen &p,Key key,const Network &net){
        if(p.home==key)return true;
        auto &a=places.at(p.home);auto &b=places.at(key);
        for(bool foot:{true,false})if((foot||families[p.family].cars)&&routes.best(net,a,b,foot)&&routes.best(net,b,a,foot))return true;
        return false;
    }
    void findJob(Citizen &p,const Network &net){
        if(!p.eligible()||p.work||employers.empty())return;
        auto &a=places.at(p.home);
        auto local=opportunities.find(tile(a.p));
        Key best=0;float cost=1e9;
        for(int pass=0;pass<2&&!best;pass++){
            if(pass==0&&local==opportunities.end())continue;
            auto &v=pass?employers:local->second;
            size_t start=scramble(p.id+minute)%v.size();
            for(size_t i=0;i<min<size_t>(12,v.size());i++){
                Key k=v[(start+i)%v.size()];auto &b=places.at(k);
                if(b.closed||b.qualification>p.education||int(b.workers.size())>=b.jobs)continue;
                float rank=flat(a.p-b.p)+35*(p.education-b.qualification)+80*float(b.workers.size())/b.jobs;
                if(rank<cost&&connected(p,k,net)){best=k;cost=rank;}
            }
        }
        if(best){p.work=best;places.at(best).workers.push_back(p.id);p.income=economic?0:1+p.education;}
    }
    Id create(Family &h,int age,bool female,Status statusCode){
        Citizen p;p.id=Id(people.size());p.family=h.id;p.relation=statusCode;p.female=female;p.surname=statusCode==Sharing?p.id:h.id;
        Id seed=scramble(p.id);p.birth=day()-int(age*365.2425)-(age?int(seed%350):0);
        p.age=ageAt(p.birth,day());p.education=age<15?0:age<19?1:1+(seed>>8)%3;
        p.home=p.where=h.home;p.preferred=age>=18&&seed%3?Car:Walking;
        p.health=100-min(45,age/3+int(seed%8));p.needs.fill(100);
        h.members[h.count++]=p.id;people.push_back(p);++activeCount;
        schedule[p.id%schedule.size()].push_back(p.id);return p.id;
    }
    struct Incoming {Key key;int kind,size;Id seed,car;int started=0,progress=0;float distance=0;};
    unordered_map<Id,Incoming> pending;
    Id ticket=0x80000000u;
    struct Boarding {Id car;Port exit,target;vector<int> path;};
    unordered_map<Id,Boarding> boarding;
    Journey toBay(Simulation &sim,Port origin,const Address &b){
        Journey best;if(b.edge<0)return best;
        float score=1e9;
        for(int i:parking[b.edge]){
            auto &bay=sim.net.spaces[i];float dist=flat(bay.p-b.p);
            if(bay.owner||bay.dock||dist>80)continue;
            auto tryEntry=[&](Port entry){
                auto j=routes.plan(sim.net,origin,entry);
                if(j&&dist+j.seconds<score){score=dist+j.seconds;best=std::move(j);}
            };
            tryEntry(bay.entry);
            // A driveway on an undivided two-way street also permits a left turn.
            if(!bay.curb&&bay.entry.track>=0){
                auto &lane=sim.net.lanes[bay.entry.track];
                if(lane.edge==b.edge&&fabsf(lane.offset)<2.5f)
                    for(auto track:sim.net.byEdge[b.edge]){
                        auto &opposite=sim.net.lanes[track];
                        if(opposite.foot||opposite.reserved||opposite.from!=lane.to||fabsf(opposite.offset)>=2.5f)continue;
                        Port entry=bay.entry;entry.track=track;
                        entry.d=opposite.project(bay.parking?bay.gate:bay.p);
                        if(entry.d>5&&opposite.length()-entry.d>5)tryEntry(entry);
                    }
            }
        }
        return best;
    }
    bool walkLink(Simulation &sim,Id id,int edge,V from,V to,Key origin=0,Key destination=0){
        if(edge<0||flat(from-to)<=3)return false;
        for(int k:sim.net.byEdge[edge]){
            auto &l=sim.net.lanes[k];if(!l.foot)continue;
            Port a{k,l.project(from),origin},b{k,l.project(to),destination};
            if(b.d>a.d+3&&sim.launch(a,b,0,0,id)){++sim.walkTrips;return true;}
        }
        return false;
    }
    void immigrate(Simulation &sim){
        // Expire stalled reservations independently of normal traffic delays.
        if(minute%15==0&&!pending.empty()){
            for(auto &v:sim.agents)if(v.step!=traffic::Done&&v.step!=traffic::Parked&&pending.count(v.person)){
                auto &r=pending.at(v.person);
                if(fabsf(v.travelled-r.distance)>.5f){r.progress=minute;r.distance=v.travelled;}
            }
            vector<Id> expired;
            for(auto &it:pending)if(minute-it.second.progress>=240||minute-it.second.started>=20160)expired.push_back(it.first);
            for(auto id:expired){admit(id,false,-1,sim);lastCancel="Нет продвижения или истёк срок";}
        }
        if(!arrivalsEnabled||migration<=0){migrationState="Прибытие отключено";return;}
        if(homes.empty()){migrationState="Нет готового жилья";return;}
        if(!stats.homes){migrationState=pending.empty()?"Нет свободных квартир":"Квартиры забронированы";return;}
        if(!stats.reachable){migrationState="Нет пути от границы";return;}
        if(hour()<300||hour()>1380){migrationState="Ночной перерыв";return;}
        int delay=clamp(7+attractionBias+servicePenalty/9-stats.happy/24-min(2,stats.vacancies)-min(1,int(shops.size())),2,24);
        admissionCredit=min(4.f,admissionCredit+2.f*clamp(migration,0,500)/(100.f*delay));
        if(admissionCredit<1){
            migrationState=delay>=10?"Сдерживают тарифы, налоги или ЖКХ":"Идёт заселение";return;
        }
        for(int batch=0;batch<4&&admissionCredit>=1;++batch){
        // Advance the seed on failures as well. A blocked entrance or
        // unsuitable parking bay must not freeze every subsequent family.
        Id head=ticket++;Id seed=scramble(head*31);
        int kind=int(seed%6);int size[]={1,2,3,5,1,2};
        Key k=vacancy(size[kind],0,&sim);
        if(!k){kind=0;k=vacancy(1,0,&sim);}
        if(!k){migrationState="Ожидание свободного въезда или квартиры";return;}
        auto &a=places.at(k);bool autoTrip=false;
        if(seed%4&&a.carGate.track>=0){
            auto journey=toBay(sim,a.carGate,a);
            constexpr int models[]={traffic::Compact,traffic::Hatch,traffic::Sedan,traffic::SUV,traffic::Wagon};
            int model=size[kind]>=4?traffic::Wagon:models[(seed/8)%5];
            if(journey)autoTrip=sim.launch(a.carGate,journey.to,model,0,head,&journey.path);
        }
        if(!autoTrip){
            bool found=false;
            for(auto door:a.doors)if(routes.source[door.track]>=0){
                auto j=routes.plan(sim.net,{routes.source[door.track],0},door);
                if(!j||!sim.launch(j.from,j.to,size[kind]>4?traffic::Van:traffic::Taxi,0,head,&j.path))continue;
                auto &cab=sim.agents.back();cab.externalTaxi=true;
                for(auto end:sim.net.outbound)if(!sim.net.lanes[end.track].foot){
                    auto back=routes.plan(sim.net,door,end);if(!back)continue;
                    cab.onward=end;cab.taxiRoute=std::move(back.path);break;
                }
                found=true;break;
            }
            if(!found){migrationState="Въезд занят или нет автомобильного пути";continue;}
        }
        admissionCredit-=1;
        migrationState="Семьи в пути";lastArrival=minute;a.reserved+=size[kind];++a.waiting;
        sim.agents.back().passengers=size[kind];
        pending[head]={k,kind,size[kind],seed,autoTrip?sim.agents.back().id:0,minute,minute};
        }
    }
    void admit(Id head,bool ok,int space,Simulation &sim){
        auto it=pending.find(head);if(it==pending.end())return;
        auto [k,kind,n,seed,car,started,progress,distance]=it->second;
        if(!places.count(k)){pending.erase(it);sim.cancel(head);return;}
        auto &a=places.at(k);
        if(ok&&space>=0&&space<int(sim.net.spaces.size())&&walkLink(sim,head,a.edge,sim.net.spaces[space].p,a.p,0,k))return;
        pending.erase(it);a.reserved-=n;--a.waiting;
        if(!ok||a.doors.empty()||a.capacity-a.occupied<n||int(a.families.size())>=a.apartments){sim.cancel(head);++canceled;lastCancel="Потерян маршрут или квартира";return;}
        Id id=Id(families.size());
        Family family;family.id=id;family.home=k;family.couple=kind>=1&&kind<=3;
        family.cars=car?1:0;
        families.push_back(family);auto &h=families.back();
        for(int j=0;j<n;j++){
            int age=j>=2?4+int((seed+j*5)%13):kind==4?66+int(seed%17):kind==0||kind==5?19+int((seed+j)%33):32+int(seed%15)-j*2;
            Id member=create(h,age,j==1||((j!=0||!h.couple)&&scramble(seed+j)%2),
                             j>=2?Child:h.couple?Married:kind==5?Sharing:Solo);
            auto &p=people[member];p.lastDay=day();
            p.where=k;++completed[Arrive];
        }
        if(car)++carArrivals;else ++taxiArrivals;
        settle(h,k);arrived+=h.count;++arrivedFamilies;
        if(car)for(auto &v:sim.agents)if(v.id==car){v.person=h.members[0];v.family=id;v.passengers=0;}
    }
    int vehicle(const Citizen &p)const{
        const int models[]={traffic::Compact,traffic::Sedan,traffic::Hatch,traffic::Wagon,traffic::SUV,traffic::Pickup,traffic::Bike};
        return models[scramble(p.family)%7];
    }
    bool start(Citizen &p,Key dest,Activity goal,Simulation &sim,V eye){
        if(!places.count(dest)||!places.count(p.where)||p.moving||burning.count(dest))return false;
        if(dest==p.where){
            p.doing=p.goal=goal;p.until=minute+65;++completed[goal];
            if(economic&&(goal==Dining||goal==Groceries))receipts.push_back({p.id,dest,goal,false});
            return true;
        }
        auto &net=sim.net;auto &a=places.at(p.where);auto &b=places.at(dest);
        Family &h=families[p.family];
        auto walk=routes.best(net,a,b,true);
        if(a.edge<0||b.edge<0)return false;
        if(ride&&ride(p,dest,goal,eye))return true;
        if(!onlyWalk&&p.age>=18&&h.fuel>0&&h.condition>0&&h.cars>h.away&&goal!=Stroll){
            for(auto &park:sim.agents){
                if(park.family!=h.id||park.step!=traffic::Parked||park.returning||park.driverOf||flat(park.p-a.p)>82)continue;
                Journey drive;Port exit;
                for(auto x:a.doors)if(!net.lanes[x.track].foot){
                    auto &slot=net.spaces[park.goal.space];
                    x.d=net.lanes[x.track].project(slot.parking?slot.gate:park.p);x.space=park.goal.space;
                    auto plan=toBay(sim,x,b);
                    if(plan.seconds<drive.seconds){drive=std::move(plan);exit=x;}
                }
                if(!drive||drive.seconds+(p.preferred==Car?18:90)>walk.seconds*walkPenalty)continue;
                Id car=park.id;V pos=park.p;park.driverOf=p.id;
                bool boardingNow=walkLink(sim,p.id,a.edge,a.p,pos,p.where,0);
                if(boardingNow)boarding[p.id]={car,exit,drive.to,std::move(drive.path)};
                else{
                    if(!sim.depart(park,exit,drive.to,std::move(drive.path))){park.driverOf=0;continue;}
                    park.person=p.id;park.passengers=1;park.driverOf=0;
                }
                p.mode=boardingNow?Walking:Car;p.hasCar=true;++h.away;
                p.goal=goal;p.started=minute;p.delayed=false;p.target=dest;p.moving=true;return true;
            }
        }
        if(!walk)return false;
        if(dest!=p.home&&!routes.best(net,b,places.at(p.home),true))return false;
        if((flat(eye-a.p)>650&&flat(eye-b.p)>650&&sim.agents.size()>220)||sim.agents.size()>=1200){
            int finish=minute+max(1,int(ceilf(walk.seconds*2)));
            distant.push_back({p.id,std::move(walk),finish,true});
        }else if(!sim.launch(walk.from,walk.to,0,0,p.id,&walk.path))return false;
        p.mode=Walking;p.goal=goal;p.started=minute;p.delayed=false;
        p.target=dest;p.moving=true;
        return true;
    }
    void finish(Id id,bool ok,int space,Simulation &sim){
        if(id>=0x80000000u){admit(id,ok,space,sim);return;}
        if(id>=purchaseTag){
            Id family=id-purchaseTag;
            bool valid=ok&&space>=0&&family<families.size()&&families[family].count>0;
            if(valid){
                auto &h=families[family];++h.cars;
                for(auto &v:sim.agents)if(v.person==id){
                    v.person=h.members[0];v.family=family;v.passengers=0;
                }
            }else sim.cancel(id);
            if(purchaseReceipt)purchaseReceipt(family,valid);
            return;
        }
        if(!alive(id))return;
        auto &p=people[id];
        if(!p.moving)return;
        if(p.goal==Depart){
            auto &h=families[p.family];
            if(ok)leave(h,sim);
            else for(int i=0;i<h.count;i++)stop(people[h.members[i]],sim);
            return;
        }
        if(boarding.count(id)){
            auto job=std::move(boarding.at(id));boarding.erase(id);
            for(auto &v:sim.agents)if(v.id==job.car){
                v.driverOf=0;
                if(ok&&sim.depart(v,job.exit,job.target,std::move(job.path))){
                    v.person=id;v.passengers=1;p.mode=Car;return;
                }
            }
            stop(p,sim);return;
        }
        if(!ok||!places.count(p.target)){stop(p,sim);return;}
        if(space>=0&&space<int(sim.net.spaces.size())){
            auto &b=places.at(p.target);
            if(p.hasCar){--families[p.family].away;p.hasCar=false;p.rode=true;}
            for(auto &v:sim.agents)if(v.person==id&&v.step==traffic::Parked)v.passengers=0;
            if(walkLink(sim,id,b.edge,sim.net.spaces[space].p,b.p,0,p.target)){p.mode=Walking;return;}
        }
        p.moving=false;p.where=p.target;p.target=0;p.doing=p.goal;
        p.travel=uint16_t(min(1440,minute-p.started));++completed[p.doing];
        p.until=minute+35+int(scramble(id+day())%68);
        bool drove=p.hasCar||p.rode;p.rode=false;if(p.hasCar){--families[p.family].away;p.hasCar=false;}
        if(expanded&&drove){auto &h=families[p.family];h.fuel=max(0,h.fuel-3);h.condition=max(0,h.condition-1);}
        if(economic){
            if(p.doing==Groceries||p.doing==Dining||drove||p.mode==Car)
                receipts.push_back({id,p.where,p.doing,drove||p.mode==Car});
        }else if(p.doing==Groceries||p.doing==Dining)p.needs[Food]=100;
    }
    void aggregate(Simulation &sim){
        distantCars=distantWalks=0;
        fill(sim.background.begin(),sim.background.end(),0.f);
        for(size_t k=0;k<distant.size();){
            auto &r=distant[k];
            if(!alive(r.person)||!people[r.person].moving||minute>=r.end){
                if(alive(r.person)&&people[r.person].moving)finish(r.person,true,-1,sim);
                if(k+1<distant.size())r=std::move(distant.back());
                distant.pop_back();continue;
            }
            if(r.foot)++distantWalks;
            else{
                ++distantCars;
                auto &p=people[r.person];auto &path=r.route.path;
                size_t hop=path.size()*size_t(minute-p.started)/size_t(max(1,r.end-p.started));
                int i=path[min(path.size()-1,hop)];
                sim.background[i]+=(traffic::body(vehicle(p))+2.4f)/max(5.f,sim.net.lanes[i].length());
            }
            ++k;
        }
    }
    void needs(Citizen &p){
        auto &a=places.at(p.home);
        auto &v=p.needs;
        v[Housing]=100;v[Employment]=p.eligible()&&!p.work?35:100;
        v[Comfort]=uint8_t(pct(110-20*a.occupied/max(1,a.capacity)));
        v[Health]=p.health;
        v[Access]=uint8_t(pct((a.gate.track>=0?100:70)-min(50,p.travel/5)-(p.delayed?22:0)));
        v[Leisure]=p.doing==Sleep||p.doing==Rest||p.doing==Stroll||p.doing==Visit?100:max(30,v[Leisure]-1);
        if(economic){
            v[Food]=uint8_t(max(0,int(v[Food])-1));
            if(v[Food]<25&&minute%60<12&&p.health>20)--p.health;
            v[Health]=p.health;
        }else if(shops.empty())v[Food]=70;
        else if(p.doing!=Groceries&&p.doing!=Dining)v[Food]=max(18,v[Food]-1);
        // Safety, education and future utility/service hooks stay neutral.
        p.happy=uint8_t(pct((v[Housing]+2*v[Employment]+v[Food]+v[Leisure]+v[Access]*2+v[Comfort]+v[Health])/9+p.comfort-families[p.family].stress-places.at(p.home).utilityStress-a.sanitation));
    }
    void household(Family &h){
        int total=0;h.income=0;
        for(int i=0;i<h.count;i++){
            auto &member=people[h.members[i]];total+=member.happy;h.income+=member.income;
        }
        h.welfare=total/max(1,h.count);h.rooms=(h.count+1)/2;
    }
    void death(Citizen &p,Simulation &sim){
        auto &h=families[p.family];auto &a=places.at(h.home);
        losses.push_back({p.id,p.where?p.where:p.home});
        stop(p,sim);quit(p);--a.occupied;--activeCount;++deaths;
        if(p.relation==Married){
            h.couple=false;
            for(int i=0;i<h.count;i++)if(people[h.members[i]].relation==Married)people[h.members[i]].relation=Widowed;
        }
        for(int i=0;i<h.count;i++)if(h.members[i]==p.id){h.members[i]=h.members[--h.count];break;}
        if(!h.count){
            remove(a.families,h.id);
            for(auto &v:sim.agents)if(v.family==h.id&&v.step==traffic::Parked){
                if(v.goal.space>=0)sim.net.spaces[v.goal.space].owner=0;
                v.step=traffic::Done;
            }
            sim.displaced.erase(remove_if(sim.displaced.begin(),sim.displaced.end(),[&](auto &v){return v.family==h.id;}),sim.displaced.end());
        }else for(auto &v:sim.agents)if(v.family==h.id&&v.step==traffic::Parked&&v.person==p.id)v.person=h.members[0];
        p.id=0;
    }
    void daily(Id id,Simulation &sim){
        Citizen &p=people[id];p.lastDay=day();
        int age=ageAt(p.birth,day());Id seed=scramble(id*193+day()*13u);
        if(age!=p.age){
            p.age=uint8_t(age);
            if(!expanded&&age==15)p.education=1;
            if(!expanded&&(age==19||age==23))p.education=uint8_t(min(3,p.education+int(seed%3!=0)));
            if(age==65)quit(p);
            p.health=uint8_t(max(20,100-age/3-int(seed%8)-places.at(p.home).illnessRisk));
        }
        if(p.caseID)return;
        if(p.moving&&(p.goal==Arrive||p.goal==Depart))return;
        if(age>=105||(age>69&&int(seed%36500)<age-69)){death(p,sim);return;}
        if(p.moving||p.where!=p.home)return;
        auto &h=families[p.family];auto &a=places.at(h.home);
        if(age>=19&&p.relation==Child&&h.count>1&&seed%50==0){
            Key k=vacancy(1,h.home);
            if(k){
                for(int j=0;j<h.count;j++)if(h.members[j]==id){h.members[j]=h.members[--h.count];break;}
                p.relative=h.members[0];people[p.relative].relative=id;
                --a.occupied;Family next;next.id=Id(families.size());next.members[0]=id;next.count=1;
                p.family=next.id;p.relation=Solo;p.where=k;quit(p);
                families.push_back(next);settle(families.back(),k);return;
            }
        }
        if(age>=21&&age<55&&h.count==1&&seed%60==0){
            if(alive(single)&&single!=id&&families[people[single].family].count==1&&a.capacity>a.occupied){
                auto &other=people[single];auto &old=families[other.family];
                if(!other.moving&&other.where==other.home&&other.relation==Solo&&other.family!=p.family&&
                   abs(int(other.age)-age)<16&&connected(other,p.home,sim.net)){
                    release(old);old.count=0;quit(other);other.family=h.id;other.home=other.where=p.home;
                    h.members[h.count++]=single;h.couple=true;++a.occupied;
                    for(auto &v:sim.agents)if(v.family==old.id)v.family=h.id;
                    for(auto &v:sim.displaced)if(v.family==old.id)v.family=h.id;
                    other.relation=p.relation=Married;h.cars+=old.cars;old.cars=0;single=0;return;
                }
            }
            if(p.relation==Solo)single=id;
        }
        if(h.couple&&p.female&&p.relation==Married&&age>=21&&age<=42&&h.count<6&&
           a.capacity>a.occupied&&day()-h.lastBirth>360&&seed%1800==0){
            ++a.occupied;h.lastBirth=day();++births;
            create(h,0,(seed>>8)%2,Child);return;
        }
        if(h.members[0]!=id||day()-h.settled<7)return;
        household(h);
        if(h.stress<32&&(h.welfare>=77||int(seed%500)>=77-h.welfare))return;
        for(int j=0;j<h.count;j++){
            auto &q=people[h.members[j]];if(q.caseID||q.moving||q.where!=q.home)return;
        }
        Key k=vacancy(h.count,h.home);
        if(!k||seed%4==0||(h.stress>=32&&places.at(k).rent>=a.rent)){exitCity(h,sim);return;}
        release(h);settle(h,k);
        for(int j=0;j<h.count;j++){
            auto &q=people[h.members[j]];quit(q);q.where=k;q.doing=Relocate;
        }
    }
    void routine(Id id,Simulation &sim,V eye){
        if(!alive(id))return;
        if(people[id].lastDay!=day())daily(id,sim);
        if(!alive(id))return;
        auto &p=people[id];
        if(p.caseID||p.inTransit)return;
        if(p.moving){if(minute-p.started>90)p.delayed=true;return;}
        if(!burning.empty()&&burning.count(p.where)){evacuate(p,sim);return;}
        if(unsafeHomes.count(p.home)&&p.where!=p.home&&p.goal==Stroll)return;
        if(p.where&&!places.count(p.where)){stop(p,sim);return;}
        if(!p.work&&p.eligible()&&minute-p.lastSearch>=60){
            p.lastSearch=minute;findJob(p,sim.net);
        }
        needs(p);
        if(families[p.family].members[0]==p.id)household(families[p.family]);
        Id seed=scramble(id*17+day());int t=hour();bool weekend=day()%7>=5;
        int startTime=400+int(scramble(id)%140),endTime=startTime+500+int(seed%60);
        bool shift=p.work&&!weekend&&t>=startTime&&t<endTime;
        if(p.schoolKey&&!weekend&&t>=455&&t<855&&places.count(p.schoolKey)){
            if(p.where==p.schoolKey){p.until=minute+12;return;}
            if(p.where==p.home&&start(p,p.schoolKey,Visit,sim,eye))return;
        }
        if(shift&&p.where==p.work){p.doing=Job;return;}
        if(p.where!=p.home){
            if(p.doing==Job||minute>=p.until||t>=1340||t<350)start(p,p.home,Home,sim,eye);
            return;
        }
        if(shift){start(p,p.work,Job,sim,eye);return;}
        if(outing&&t>=900&&t<1200&&p.lastVisit!=day()&&outing(p,sim,eye)){p.lastVisit=day();return;}
        bool child=p.age<18,elder=p.age>=65;
        if(t<(child?420:elder?335:365)+int(id%60)+(weekend?55:0)||t>=(child?1230:elder?1260:1330)+int(id%60)){
            p.doing=Sleep;return;
        }
        if(p.age<3){p.doing=Rest;return;}
        int outing=weekend?560:child?870:elder?495:p.work?endTime+12:565;
        outing+=int(seed%(weekend?480:child?210:p.work?110:360));
        p.doing=t>1190||elder?Rest:Home;
        if(t<outing||t>=1290||p.lastOut==day())return;
        Key dest=0;Activity goal=Stroll;
        if(p.relative&&alive(p.relative)&&seed%4==1){dest=people[p.relative].home;goal=Visit;}
        else if(!shops.empty()&&!child&&(!affordable||affordable(id))&&(p.needs[Food]<65||seed%3)){
            for(size_t j=0;j<min<size_t>(8,shops.size());j++){
                Key k=shops[(seed+j)%shops.size()];
                if(!places.at(k).closed){dest=k;goal=places.at(dest).cafe?Dining:Groceries;break;}
            }
        }else if(!streets.empty())dest=streets[(seed+minute/12)%streets.size()];
        if(dest&&(dest!=p.home||goal==Dining||goal==Groceries)&&start(p,dest,goal,sim,eye))p.lastOut=day();
    }
    void census(District &district){
        Snapshot s;s.in=arrived;s.out=departed;s.born=births;s.died=deaths;
        int years=0,joy=0,hunger=0;
        array<int,6> free{};
        for(auto &p:people)if(p.id){
            ++s.count;++s.ages[range(p.age)];years+=p.age;joy+=p.happy;
            if(p.work)++s.workers;else if(p.eligible())++s.jobless;
            hunger+=100-p.needs[Food];
        }
        for(auto &item:places){
            auto &a=item.second;
            s.families+=int(a.families.size());
            int rooms=max(0,min(a.apartments-int(a.families.size())-a.waiting,a.capacity-a.occupied-a.reserved));
            s.capacity+=a.capacity;s.reserved+=a.waiting;if(a.gate.track>=0&&a.sanitation<30)s.reachable+=rooms;
            s.homes+=rooms;s.beds+=a.freeBeds();
            int vacancies=a.jobs-int(a.workers.size());s.vacancies+=vacancies;
            free[a.sector]+=vacancies;
        }
        int n=max(1,s.count);s.average=years/n;s.happy=joy/n;
        s.delta=s.count-baseline;stats=s;
        int housing=92-servicePenalty+min(20,s.vacancies)-min(110,340*s.beds/(n+19))-s.unemployment()/5;
        int work=18+min(68,2*s.jobless)+min(14,s.count/10);
        auto &d=district.pressure;
        d={pct(housing),pct(housing-8+min(12,s.count/8)),pct(housing-21+min(26,s.count/10)),
           pct(work+(shops.empty()?42:hunger/n)-400*free[3]/(n+16)),
           pct(work-400*free[4]/(n+16)),pct(work-400*free[5]/(n+16))};
        for(int i=0;i<6;i++)d[i]=pct(d[i]+marketBias[i]);
        lastCensus=minute;
    }
    void advance(Simulation &sim,District &district,double dt,V eye){
        sync(sim,district);
        for(auto e:sim.events)finish(e.person,e.success,e.space,sim);
        sim.events.clear();
        if(lastCensus<0)census(district);
        carry+=dt*2;
        while(carry>=1){
            carry-=1;++minute;
            if(hour()==0)baseline=activeCount;
            if(routes.epoch!=minute/60){routes.epoch=minute/60;routes.cache.clear();}
            aggregate(sim);immigrate(sim);
            auto &bucket=schedule[minute%schedule.size()];
            size_t n=bucket.size();
            for(size_t i=0;i<n;i++)routine(bucket[i],sim,eye);
            if(minute-lastCensus>=6||minute%60==0||stats.count!=activeCount)census(district);
            if(minute%60==0){history.push_back(stats);if(history.size()>96)history.pop_front();}
        }
    }
    V location(Id id,const Simulation &sim)const{
        if(!alive(id))return {};
        id=travellingAs(id);
        for(auto &a:sim.agents)if(a.person==id&&a.step!=traffic::Parked&&a.step!=traffic::Done)return a.p;
        auto &p=people[id];
        for(auto &r:distant)if(r.person==id){
            float fraction=clamp(float(minute-p.started)/max(1,r.end-p.started),0.f,.9999f);
            float index=fraction*r.route.path.size();int hop=int(index);
            auto &l=sim.net.lanes[r.route.path[hop]];
            return l.pos(mix(hop?0:r.route.from.d,hop+1==int(r.route.path.size())?r.route.to.d:l.length(),index-hop));
        }
        auto it=places.find(p.where?p.where:p.home);return it==places.end()?V{}:it->second.p;
    }
};
}
