#pragma once
#include "UtilityView.hpp"
#include <chrono>
#include <map>
namespace ca::civic {
using life::Key;
using life::Id;
using traffic::Port;
using traffic::Agent;
using road::flat;
using Clock=chrono::steady_clock;
enum Type {Crash,Breakdown,HouseFire,FactoryFire,CarFire,Sickness,Injury,Crime,Industrial,Death,UtilityFault,Trash,Repair,Beat,Rebuild,Types};
enum Task {Law,Aid,Fight,Help,Tow,Collect,Memorial,Fix,Tasks};
enum State {Waiting,Assigned,OnSite,Transport,Processing,Closed,Failed};
enum Stage {Idle,Outbound,Working,Hauling,Returning};
constexpr const char *titles[]={"ДТП","Поломка","Пожар дома","Пожар предприятия","Возгорание машины","Заболевание","Травма","Преступление","Авария на производстве","Похоронный вызов","Авария ЖКХ","Вывоз отходов","Ремонт дороги","Патруль","Восстановление"};
constexpr const char *crimes[]={"Кража","Грабёж","Вандализм","Нарушение порядка","Преступление против личности","Экономическое преступление","Угон"};
constexpr const char *illness[]={"Лёгкое заболевание","Инфекция","Хроническое состояние","Возрастное заболевание","Загрязнение","Качество воды","Травма"};
constexpr const char *states[]={"Ожидает экипаж","В пути","На месте","Перевозка","Обслуживание","Завершено","Не обслужено"};
constexpr const char *stages[]={"На базе","К вызову","На месте","Перевозка","На базу"};
constexpr const char *reasons[]={"","Нет свободного экипажа","Нет маршрута","Нет свободных мест","Нужны медматериалы","Ожидание воды","Недостаточно средств","Объект недоступен","Экипаж занят","Нет электропитания","Нет пожарной части","Нет работников","Нет автомобильного доступа","Отключено финансирование","Не хватает пожарных машин","Недостаточное давление"};
constexpr const char *maps[]={"Обычный вид","Доступность полиции","Преступность","Доступность врачей","Здоровье","Пожарная охрана","Риск пожара","Спасатели","Активные вызовы","Состояние дорог","ДТП","Похоронные службы","Отходы","Санитария","Гидранты с водой","Активные пожары"};
struct Post {
    int type=0,fleet=0,limit=0,staff=0,available=0,used=0,reserved=0,served=0,visits=0;
    float efficiency=0,battery=0,carry=0,residue=0;
    long long cost=0;
};
struct Unit {
    Id id=0,call=0,agent=0;
    Key base=0,target=0;
    int slot=0,model=0,task=0,stage=Idle,started=0,due=0,load=0;
    float condition=100,water=0;
};
constexpr const char *priorityNames[]={"Низкий","Обычный","Повышенный","Высокий","Критический"};
constexpr const char *tasks[]={"Полиция","Скорая","Пожарные","Спасатели","Эвакуация","Мусоровоз","Бюро","Дорожники"};
constexpr const char *faults[]={"Диагностика","Аккумулятор","Колесо","Нет топлива","Нужна эвакуация"};
struct Incident {
    vector<Id> crews;
    int manualPriority=0,injured=0,fault=0;
    bool triaged=false;
    int priority()const{
        if(manualPriority)return manualPriority;
        if(type==Beat)return 1;
        if(fire>85||severity==3)return 5;
        if(fire>0||injured||type==Industrial)return 4;
        if(type==Crash||type==Injury||severity==2)return 3;
        return type==Trash||type==Repair?1:2;
    }
    bool belongs(int tab)const{
        switch(tab){
            case 1:return need[Aid]||type==Sickness||type==Injury;
            case 2:return need[Law]||need[Tow]||type==Breakdown||type==Crash||type==CarFire;
            case 3:return need[Help]||need[Fix]||need[Memorial];
            case 4:return need[Fight]||out>=0;
            case 5:return need[Collect];
            default:return true;
        }
    }
    Id id=0,person=0,vehicle=0;
    Key site=0,road=0;
    V pos{};
    Key clinic=0;Id walker=0;
    int type=0,severity=1,time=0,state=Waiting,why=0,first=-1,end=0,detail=0;
    int need[Tasks]{},assigned[Tasks]{},done[Tasks]{};
    int arrived=0,responders=0;
    float fire=0;
    float waterUsed=0;
    int attack=-1,out=-1,fireArrival=-1;
    float area()const{return fire*(type==CarFire?.16f:type==FactoryFire?2.f:1.f);}
    bool spread=false;
    const char *name()const{return type==FactoryFire&&!site?"Лесной пожар":type==Crime?crimes[detail]:type==Sickness?illness[detail]:titles[type];}
    bool live()const{return state<Closed;}
    bool complete()const{for(int j=0;j<Tasks;++j)if(done[j]<need[j])return false;return true;}
};
struct Stay {Id call;Key post;int task,until;bool sentenced=false;};
struct Premises {float hydrant=0,waste=0;int crime=0,risk=0,damage=0,category=0;};
struct Stats {int posted=0,completed=0,arrivals=0;long long response=0;};
struct World {
    life::Population &p;city::District &d;traffic::Simulation &sim;money::Economy &e;trade::Industry &market;road::Graph &g;
    int now()const{return p.minute;}
    Agent *agent(Id id)const{for(auto &a:sim.agents)if(a.id==id&&a.step!=traffic::Done)return &a;return nullptr;}
};
struct Dispatch {
    int extinguished=0,fireTrips=0,towed=0,repaired=0;
    Id focus=0,follow=0;
    int unitLayer=0;
    bool automatic=true;
    long long attackMinutes=0,fireTravel=0,towMinutes=0;
    map<Key,int> hydrants; // 0 off, 1 surface, 2 underground. Default on urban frontages.
    int hydrant(World w,Key k)const{
        auto i=hydrants.find(k);if(i!=hydrants.end())return i->second;
        auto it=w.sim.net.lookup.find(w.d.lots.at(k).roadUID);
        return it!=w.sim.net.lookup.end()&&w.g.edges[it->second].type<=3?1:0;
    }
    bool pressure(World w,Key k)const{
        if(!k||!w.d.lots.count(k))return false;
        auto &m=w.d.lots.at(k).meter;
        return hydrant(w,k)&&m.got[1]>0&&m.pressure>=3;
    }
    map<Key,Post> posts;
    map<Id,Unit> units;
    map<Id,Incident> calls;
    deque<Incident> journal;
    vector<Stay> stays;
    unordered_map<Key,Premises> land;
    unordered_map<Key,float> pavement;
    array<Stats,Types> stats{};
    int faultRate=100;
    int intensity=100,patrol=65,volume=55,sounds=40,layer=0,last=-1,painted=-1;
    bool effects=true,animations=true,visible=true;
    Id serial=0,vehicle=0,rng=71711;
    uint64_t generation=~0ull,topology=~0ull;
    double dispatchMs=0,routeMs=0;
    int pick(int n){rng=scramble(rng+1);return int(rng%max(1,n));}
    bool chance(int risk,int denominator){return intensity&&pick(denominator*100)<risk*intensity;}
    Id report(World w,int type,Key k,int level,Id person=0,Id vehicleID=0,Key road=0){
        if(type<0||type>=Types||level<1||level>3)return 0;
        if(vehicleID){
            for(auto &it:calls)if(it.second.live()&&it.second.vehicle==vehicleID)return it.first;
            auto *v=w.agent(vehicleID);if(!v)return 0;
            if(!road&&!v->route.empty())road=w.g.edges[w.sim.net.lanes[v->track()].edge].uid;
            if(w.p.alive(person)&&w.p.people[person].caseID)person=0;
        }
        if(!w.p.places.count(k)&&!road)return 0;
        if(person&&w.p.alive(person)&&w.p.people[person].caseID)return 0;
        for(auto &it:calls)if(!vehicleID&&it.second.live()&&it.second.type==type&&it.second.site==k&&it.second.road==road&&
            it.second.person==person&&type!=Death)return 0;
        auto &c=calls[++serial];c.id=serial;c.site=k;c.time=w.now();c.type=type;c.road=road;c.severity=level;c.person=person;c.vehicle=vehicleID;
        if(k)c.pos=w.p.places.at(k).p;
        if(road&&w.sim.net.lookup.count(road))c.pos=w.g.edges[w.sim.net.lookup.at(road)].at(0.5f*(w.g.edges[w.sim.net.lookup.at(road)].path.size()-1));
        if(auto v=w.agent(vehicleID)){v->disabled=true;v->speed=0;c.pos=v->p;}
        if(type==Crime&&person&&w.p.alive(person)){auto &q=w.p.people[person];q.caseID=c.id;q.care=0;}
        if(type==Crime){c.need[Law]=1;c.detail=pick(7);land[k].crime+=10;}
        if(type==Industrial||type==UtilityFault||type==Crash)c.need[Help]=level>=2||type!=Crash;
        if(type==Crime||type==Beat||type==Crash)c.need[Law]=1;
        if(type==Crash||type==CarFire||type==Breakdown)c.need[Tow]=1;
        if(type==Sickness||type==Injury||type==Industrial||(type==Crash&&level>=2)){
            c.need[Aid]=1;c.detail=type==Sickness?pick(6):6;
            if(person&&w.p.alive(person)){
                auto &q=w.p.people[person];q.caseID=c.id;q.care=1;q.health=uint8_t(max(1,q.health-9*level));
                if(type==Sickness)c.detail=w.p.places.at(k).illnessRisk>10?4+pick(2):q.age>=65?3:pick(3);
            }
        }
        if(type==HouseFire||type==FactoryFire||type==CarFire||(type==Crash&&level==3)){
            c.fire=24.f*level;c.need[Fight]=level==3?2:1;
            if(level==3)c.need[Help]=1;
        }
        if(type==Crash||type==FactoryFire||type==HouseFire||type==CarFire){
            c.need[Aid]=1;c.injured=type==Crash&&level>=2?1:0;
        }
        if(type==Breakdown)c.fault=level>=2?4:pick(4);
        if(type==Trash)c.need[Collect]=1;
        if(type==Death)c.need[Memorial]=1;
        if(type==Repair||type==Rebuild)c.need[Fix]=1;
        ++stats[type].posted;painted=-1;
        return serial;
    }
    void close(Incident &c,int now,bool ok=true){
        if(!c.live())return;
        c.state=ok?Closed:Failed;c.end=now;
        if(ok){++stats[c.type].completed;c.why=0;}
    }
    void release(World w,Incident &c,bool healed){
        if(w.p.alive(c.person)){
            auto &q=w.p.people[c.person];
            if(q.caseID==c.id){q.caseID=0;q.institution=0;q.care=0;q.where=q.home;
                if(healed)q.health=uint8_t(min(100,int(q.health)+30));}
        }
    }
    void sync(World w){
        if(generation==w.d.generation&&topology==w.sim.topology)return;
        generation=w.d.generation;topology=w.sim.topology;painted=-1;
        for(auto it=posts.begin();it!=posts.end();){
            if(w.p.places.count(it->first)&&w.d.lots.at(it->first).design.civic==it->second.type){++it;continue;}
            for(auto &u:units)if(u.second.base==it->first)u.second.base=0;
            it=posts.erase(it);
        }
        for(auto &it:w.p.places){
            auto &b=w.d.lots.at(it.first);int t=b.design.civic;
            if(t<0||posts.count(it.first))continue;
            auto &f=posts[it.first];auto &v=catalog[t];f.type=t;f.limit=f.fleet=v.fleet;
            for(int i=0;i<f.fleet;++i){
                auto &u=units[++vehicle];u.id=vehicle;u.base=it.first;u.slot=i;u.model=model(t,i);if(v.branch==Fire)u.water=tank(u.model);
            }
        }
        for(auto it=land.begin();it!=land.end();)if(!w.p.places.count(it->first))it=land.erase(it);else ++it;
        for(auto &s:w.g.edges)pavement.try_emplace(s.uid,100);
        for(auto it=pavement.begin();it!=pavement.end();)if(!w.sim.net.lookup.count(it->first))it=pavement.erase(it);else ++it;
    }
    void provision(World w,Key k,Post &f,bool hourly){
        auto &v=catalog[f.type];auto &b=w.d.lots.at(k);auto &a=w.p.places.at(k);
        auto &m=b.meter;auto &firm=w.e.firms.at(k);
        int employees=0,trained=0;
        for(Id id:a.workers){
            const auto &q=w.p.people[id];
            if(q.caseID)continue;
            ++employees;
            if(v.branch==Medicine||v.branch==Medic)trained+=q.specialty==metro::Medical||q.education>=5;
            else if(v.branch==Police||v.branch==Prison)trained+=q.specialty==metro::Academy||q.education>=5;
            else trained+=q.education>=3;
        }
        float budget=w.e.fund[budgetIndex(f)]*m.funding*.0001f;
        f.staff=min(employees,int(ceilf(v.jobs*min(1.f,budget))));
        float power=m.ratio(0);
        if(hourly&&v.branch<=Rescue&&power>=.99f&&budget>0&&f.battery<3&&w.e.spend(15,money::PublicCare,k)){f.battery+=1;f.cost+=15;}
        if(power<.5f&&f.battery>=1){power=.7f;if(hourly)f.battery-=1;}
        f.efficiency=m.enabled&&b.roadUID&&f.staff?min(1.f,budget*min(1.f,.5f+float(f.staff)/v.jobs)*power*(.35f+.65f*min(m.ratio(1),m.ratio(2)))):0;
        // Engines carry their own pump and water. A dry station can dispatch,
        // but cannot replenish a tank until supply returns.
        if(v.branch==Fire&&m.enabled&&b.roadUID&&f.staff&&power>0)
            f.efficiency=min(1.5f,budget*(.55f+.45f*float(f.staff)/v.jobs)*power);
        if(w.p.expanded&&employees)f.efficiency*=.75f+.25f*trained/employees;
        f.available=min({f.limit,f.staff,int(ceilf(f.efficiency*f.fleet))});
        if(!hourly||!m.enabled)return;
        f.carry+=w.e.quote(b).upkeep/720.f+f.available*budget*2;
        long long amount=(long long)f.carry;
        if(w.e.spend(amount,money::PublicCare,k)){f.carry-=amount;f.cost+=amount;}else f.available=0;
        if(v.branch==Medicine||v.branch==Medic){
            for(int g:{trade::MedicineBox,trade::Bandages,trade::MedKit}){
                if(firm.goods.available(g)+firm.goods.incoming[g]>=3)continue;
                auto top=max(0LL,6000-firm.cash);
                if(w.e.afford(top)){w.e.transfer(w.e.cash,firm.cash,top,money::Reserve,k);f.cost+=top;}
                if(w.market.request(k,g,6,w.e,w.p,w.sim))break;
            }
        }
        if((v.role==Sorting||v.role==Recycle||v.role==Burn)&&f.used>0&&f.efficiency>0){
            int qty=min(f.used,int(v.rate*10*f.efficiency));
            if(v.role!=Burn){
                int yield=min(firm.goods.free(),qty/(w.e.council.on(12,k)?3:4));
                firm.goods.qty[trade::Plastic]+=yield;f.residue+=qty-yield*(w.e.council.on(12,k)?3:4);
                if(yield&&w.market.quota[trade::Plastic]>0&&!w.market.busy.count(k)){
                    int n=min(yield,8);auto o=w.market.quote(k,0,trade::Plastic,n,w.e,w.p,w.sim);
                    if(o.route)w.market.dispatch(o,trade::Plastic,n,w.e,w.p,w.sim);
                }
            }else{
                f.residue+=qty*.15f;
                m.stock=min(3600.f,m.stock+qty*14.f);
            }
            f.used-=qty;
        }
    }
    static int budgetIndex(const Post &f){return budget(f.type);}
    life::Address address(World w,Key k,V point,Key road=0)const{
        life::Address a;a.p=point;
        if(k&&w.p.places.count(k)){a.doors=w.p.places.at(k).doors;return a;}
        auto &net=w.sim.net;
        if(road&&net.lookup.count(road))for(int i:net.byEdge[net.lookup.at(road)]){
            auto &l=net.lanes[i];if(!l.foot&&l.length()>10)a.doors.push_back({i,clamp(l.project(point),4.f,l.length()-4)});
        }
        return a;
    }
    life::Journey route(World w,Key start,V pos,Key end,V dest,Key fromRoad=0,Key toRoad=0){
        auto t=Clock::now();
        auto a=address(w,start,pos,fromRoad),b=address(w,end,dest,toRoad);
        auto j=w.p.routes.best(w.sim.net,a,b,false);
        routeMs+=chrono::duration<double,milli>(Clock::now()-t).count();return j;
    }
    static bool suitable(int task,int role){
        switch(task){
            case Law:return role==Patrol||role==Highway;
            case Aid:return role==Ambulance||role==Hospital||role==Clinic;
            case Fight:return role==Engine;
            case Help:return role==Salvage;
            case Tow:return role==Towing||role==Pound;
            case Memorial:return role==Bureau||role==Morgue||role==Grave||role==Furnace;
            case Fix:return role==Workshop;
            default:return role>=Collection;
        }
    }
    static bool receiver(int task,int role,int severity){
        if(task==Aid)return role==Hospital||(severity==1&&role==Clinic);
        if(task==Law)return role==Guard||role==Patrol;
        if(task==Collect)return role>=Collection;
        if(task==Tow)return role==Pound||role==Towing;
        return role==Grave||role==Furnace;
    }
    bool drive(World w,Unit &u,const life::Journey &j,V end,int stage,bool urgent){
        if(!j)return false;
        auto &sim=w.sim;auto &l=sim.net.lanes[j.from.track];
        auto a=w.agent(u.agent);
        Port exit=j.from;
        if(a)exit.d=clamp(l.project(a->p),2.f,l.length()-2);
        if(!sim.room(exit.track,exit.d,7,u.agent))return false;
        if(j.to.track==exit.track&&j.to.d<=exit.d+.3f)return false;
        for(auto &other:sim.agents)if(other.unit!=u.id&&other.step==traffic::Leaving&&other.track()==exit.track&&fabsf(other.goal.d-exit.d)<10)return false;
        V start=a?a->p:w.d.lots.at(u.base).local(4,.12f,-7);
        if(!a){
            if(sim.occupied(start,3.8f))return false;
            sim.agents.emplace_back();a=&sim.agents.back();a->id=++sim.serial;a->unit=u.id;u.agent=a->id;
            a->kind=u.model<3?(u.model==1?traffic::SUV:traffic::Sedan):
                (u.model>=9&&u.model<=15)||u.model==18||u.model==20||u.model>=22?traffic::Lorry:traffic::Van;
            a->special=u.model;
        }
        a->p=start;a->previous=-1;a->route=j.path;a->hop=0;a->goal=exit;a->onward=j.to;
        a->standby=false;a->returning=true;a->urgent=urgent;a->wait=0;a->pullOff=end;
        a->heading=l.axis(exit.d);a->apron(l.pos(exit.d),traffic::Leaving,l);
        u.stage=stage;u.started=w.now();u.due=w.now()+int(j.seconds*2)+12;
        return true;
    }
    V curb(World w,const life::Journey &j,int offset){
        auto &l=w.sim.net.lanes[j.to.track];V p=l.pos(j.to.d),axis=l.axis(j.to.d);
        for(int i=0;i<9;i++){
            int index=(offset+i)%9;
            float shift=(index%2?1.f:-1.f)*((index+1)/2)*8.4f;
            V stop=p+road::side(axis)*3.1f+axis*shift+V{0,.17f,0};
            bool free=true;
            for(auto &a:w.sim.agents)if(a.unit&&a.step!=traffic::Done&&(flat(a.pullOff-stop)<7.8f||flat(a.p-stop)<7.8f)){free=false;break;}
            if(free)return stop;
        }
        return p+road::side(axis)*3.1f;
    }
    bool divert(World w,Incident &c){
        auto &net=w.sim.net;
        for(auto &entry:units){
            auto &u=entry.second;if(u.stage!=Outbound||!calls.count(u.call)||calls.at(u.call).type!=Beat)continue;
            Agent *a=w.agent(u.agent);if(!a||a->step!=traffic::Travel||a->previous>=0)continue;
            life::Address start;start.doors.push_back({a->track(),a->distance});
            auto j=w.p.routes.best(net,start,address(w,c.site,c.pos,c.road),false);
            if(!j)continue;
            if(c.vehicle)j.to.d=max(2.f,j.to.d-12);
            if(j.from.track==j.to.track&&j.to.d<=a->distance+2)continue;
            close(calls.at(u.call),w.now(),false);
            a->goal=j.to;a->pullOff=curb(w,j,0);a->route=std::move(j.path);a->hop=0;a->urgent=true;
            u.call=c.id;u.target=c.site;u.due=w.now()+int(j.seconds*2)+12;
            c.crews.push_back(u.id);++c.assigned[Law];++c.responders;c.state=Assigned;c.why=0;return true;
        }
        return false;
    }
    void assign(World w,Incident &c,int task,Id forced=0){
        if(!forced&&task==Law&&c.type!=Beat&&divert(w,c))return;
        if(!forced&&task==Aid&&c.type==Sickness&&c.severity==1&&w.p.alive(c.person)){
            life::Journey bestWalk;Key dest=0;
            for(auto &it:posts){
                auto &f=it.second;auto &v=catalog[f.type];
                if(v.role!=Clinic||f.efficiency<=0||f.used+f.reserved>=v.places)continue;
                auto trip=w.p.routes.best(w.sim.net,w.p.places.at(c.site),w.p.places.at(it.first),true);
                if(trip&&trip.seconds<min(300.f,bestWalk.seconds)){bestWalk=std::move(trip);dest=it.first;}
            }
            if(dest&&w.sim.launch(bestWalk.from,bestWalk.to,0,0,c.person,&bestWalk.path)){
                c.walker=w.sim.agents.back().id;c.clinic=dest;c.state=Transport;c.why=0;
                ++posts.at(dest).reserved;++c.assigned[Aid];
                w.p.people[c.person].institution=dest;return;
            }
        }
        float score=1.e20f;Unit *winner=nullptr;life::Journey best;
        c.why=task==Fight?10:1;
        if(task==Fight&&c.site&&!w.d.lots.at(c.site).roadUID){c.why=12;return;}
        for(auto &it:posts){
            auto &f=it.second;auto &v=catalog[f.type];
            if(!suitable(task,v.role))continue;
            if(task==Fight&&c.why==10){
                auto &b=w.d.lots.at(it.first);
                c.why=!b.roadUID?12:!w.e.fund[budgetIndex(f)]||!b.meter.funding?13:!f.staff?11:!b.meter.ratio(0)&&!f.battery?9:1;
            }
            if(!f.available)continue;
            if(repairDepot(f.type)){
                if(c.type!=UtilityFault)continue;
                int channel=w.d.lots.at(c.site).meter.fault;
                if(f.type>=depotStart+2&&channel!=f.type-depotStart-1)continue;
            }
            Unit *idle=nullptr;int busy=0;
            for(auto &entry:units){
                auto &u=entry.second;if((forced&&u.id!=forced)||u.base!=it.first||u.slot>=f.available)continue;
                if(u.stage!=Idle){++busy;continue;}
                if(u.condition<15)continue;
                if(task==Fight&&u.water<min(1.5f,.06f+c.fire*.035f)&&!pressure(w,c.site)){
                    c.why=c.site&&w.d.lots.at(c.site).meter.got[1]>0?15:5;continue;
                }
                auto fit=[&](const Unit &v){
                    if(task==Tow)return int(c.type==Breakdown?v.model==31:c.severity==3?v.model==30:v.model==15);
                    if(task!=Fight)return 0;
                    bool high=c.site&&w.d.lots.at(c.site).floors()>9;
                    return int(high?(v.model==10||v.model==25):c.type==FactoryFire?(v.model==26||v.model==27):v.model==9||v.model==11);
                };
                if(!idle||fit(u)>fit(*idle)||(task==Fight&&fit(u)==fit(*idle)&&u.water>idle->water))idle=&u;
            }
            if(!idle)continue;


            if(task==Aid&&v.role==Clinic&&c.severity>1)continue;
            auto trip=route(w,it.first,{},c.site,c.pos,0,c.road);
            if(!trip){c.why=2;continue;}
            float rank=trip.seconds+busy*35.f/f.available+(1-f.efficiency)*50;
            if(task==Tow&&c.type==Breakdown&&c.fault<4&&idle->model==31)rank*=.35f;
            if(repairDepot(f.type))rank*=.55f;
            if(v.role==Highway&&c.type==Crash)rank*=.65f;
            if(rank<score){score=rank;winner=idle;best=std::move(trip);}
        }
        if(!winner)return;
        auto &u=*winner;bool urgent=task<=Help&&c.type!=Beat;
        auto &lane=w.sim.net.lanes[best.to.track];
        if(c.vehicle)best.to.d=max(2.f,best.to.d-12.f-min(3,c.responders)*9.f);
        auto stop=curb(w,best,c.responders);
        best.to.d=clamp(lane.project(stop),2.f,lane.length()-2);
        if(best.from.track==best.to.track&&best.to.d<=best.from.d+1){c.why=2;return;}
        if(!drive(w,u,best,stop,Outbound,urgent)){c.why=8;return;}
        u.call=c.id;u.task=task;u.target=c.site;c.crews.push_back(u.id);
        w.agent(u.agent)->priority=c.priority();
        ++c.assigned[task];++c.responders;c.state=Assigned;c.why=0;
    }
    bool request(World w,Id id,int task,Id forced=0){
        auto it=calls.find(id);if(it==calls.end())return false;
        auto &c=it->second;
        if(!c.live()||task<0||task>=Tasks||!c.need[task])return false;
        if(task!=Fight&&task!=Help&&task!=Law&&c.assigned[task]+c.done[task]>=c.need[task])return false;
        if(c.assigned[task]>=3||c.done[task]>=c.need[task])return false;
        if((task==Fight&&(c.fire<=0||c.assigned[Fight]>=3))||
           (task==Tow&&c.need[Tow]<=c.assigned[Tow]+c.done[Tow]))return false;
        int n=c.assigned[task];assign(w,c,task,forced);
        if(n==c.assigned[task])return false;
        c.need[task]=max(c.need[task],c.assigned[task]+c.done[task]);return true;
    }
#include "Commands.inc"
    void complete(World w,Incident &c,int task){
        ++c.done[task];--c.assigned[task];
        if(c.complete())close(c,w.now());
    }
    void home(World w,Unit &u,Key from,V pos,Key road){
        if(!posts.count(u.base))return;
        if(from==u.base){
            if(auto a=w.agent(u.agent))a->step=traffic::Done;
            u.stage=Idle;u.agent=u.call=0;u.load=0;u.target=u.base;return;
        }
        auto trip=route(w,from,pos,u.base,{},road);
        u.target=u.base;u.stage=Returning;u.call=0;
        if(!trip||!drive(w,u,trip,w.d.lots.at(u.base).local(4,.12f,-7),Returning,false)){
            u.due=w.now()+5;
        }
    }
    bool transport(World w,Unit &u,Incident &c){
        Key dest=0;life::Journey best;float score=1.e20f;int qty=max(1,u.load);
        for(auto &it:posts){
            auto &f=it.second;auto &v=catalog[f.type];
            if(!receiver(u.task,v.role,c.severity)||f.efficiency<=0||f.used+f.reserved+qty>v.places)continue;
            auto trip=route(w,c.site,c.pos,it.first,{},c.road);
            float rank=trip.seconds+30.f*f.used/v.places;
            if((u.task==Law&&v.role!=Guard)||(u.task==Tow&&v.role!=Pound)||(u.task==Collect&&v.role==Collection))rank+=900;
            if(trip&&rank<score){dest=it.first;score=rank;best=std::move(trip);}
        }
        if(!dest){c.why=3;return false;}
        if(!drive(w,u,best,w.d.lots.at(dest).local(4,.12f,-7),Hauling,u.task==Aid&&c.severity>1)){c.why=8;return false;}
        auto &post=posts.at(dest);post.reserved+=qty;u.target=dest;c.state=Transport;c.why=0;
        if(u.task==Tow){
            if(auto a=w.agent(c.vehicle)){
                if(a->family&&a->family<w.e.budgets.size()){
                    auto &h=w.e.budgets[a->family];long long fee=min(max(0LL,h.cash),1LL*w.e.council.towFee);
                    w.e.transfer(h.cash,w.e.cash,fee,money::Sale,c.id);h.travel+=fee;
                }
                if(a->freight)w.sim.deliveries.push_back({a->freight,false});
                if(a->person&&a->step!=traffic::Parked)w.sim.events.push_back({a->person,false,-1});
                if(a->goal.space>=0)w.sim.net.spaces[a->goal.space].owner=0;
                a->person=0;a->step=traffic::Done;
            }
            w.agent(u.agent)->loaded=true;
        }
        if((u.task==Law||u.task==Aid)&&w.p.alive(c.person)){
            auto &q=w.p.people[c.person];q.caseID=c.id;q.care=u.task==Aid?2:4;q.institution=dest;
        }
        return true;
    }
    void discharge(World w){
        for(size_t i=0;i<stays.size();){
            auto &s=stays[i];if(!calls.count(s.call)){stays[i]=stays.back();stays.pop_back();continue;}
            auto &c=calls.at(s.call);
            if(!posts.count(s.post)){
                release(w,c,false);close(c,w.now(),false);
            }else{
                auto &f=posts.at(s.post);
                if(w.now()<s.until||f.efficiency<=0){++i;continue;}
                if(s.task==Law&&!s.sentenced&&c.severity>1&&pick(100)<65){
                    s.sentenced=true;s.until=w.now()+1440*c.severity;
                    if(w.p.alive(c.person))w.p.people[c.person].care=5;
                    ++i;continue;
                }
                if(s.task==Aid){
                    auto &g=w.e.firms.at(s.post).goods;
                    if(!g.available(trade::MedicineBox)||!g.available(trade::Bandages)||!g.available(trade::MedKit)){
                        c.why=4;s.until=w.now()+15;++i;continue;
                    }
                    g.consume(trade::MedicineBox,1);g.consume(trade::Bandages,1);
                    if(!(f.visits++%6))g.consume(trade::MedKit,1);
                }
                if(catalog[f.type].role!=Grave)--f.used;
                release(w,c,s.task==Aid);complete(w,c,s.task);++f.served;
            }
            stays[i]=stays.back();stays.pop_back();
        }
    }
    bool nextBin(World w,Unit &u,Incident &c){
        if(u.load>=60)return false;
        for(auto &it:calls){
            auto &other=it.second;
            if(other.type!=Trash||other.id==c.id||other.state!=Waiting||flat(other.pos-c.pos)>420)continue;
            auto trip=route(w,c.site,c.pos,other.site,{});
            if(!trip||!drive(w,u,trip,curb(w,trip,0),Outbound,false))continue;
            ++other.assigned[Collect];++other.responders;other.state=Assigned;u.call=other.id;u.target=other.site;
            // Group pickup records stay open until the same vehicle unloads.
            pickups[u.id].push_back(c.id);c.state=Transport;return true;
        }
        return false;
    }
    map<Id,vector<Id>> pickups;
    void work(World w,Unit &u,Incident &c){
        auto &f=posts.at(u.base);auto &spec=catalog[f.type];
        if(u.task==Fight&&c.fire<=0){
            if(w.now()<c.out+3)return;
            complete(w,c,Fight);++f.served;home(w,u,c.site,c.pos,c.road);return;
        }
        if(f.efficiency<=0){
            c.why=f.staff?9:11;
            if(u.task==Fight){--c.assigned[Fight];home(w,u,c.site,c.pos,c.road);}
            return;
        }
        if(u.task==Fight&&c.fire>0){
            if(w.now()<u.due)return;
            bool hydrant=pressure(w,c.site)&&land[c.site].hydrant>=.06f;
            if(u.water<.05999f&&!hydrant){
                c.why=5;--c.assigned[Fight];home(w,u,c.site,c.pos,c.road);return;
            }
            if(hydrant)land[c.site].hydrant-=.06f;else u.water=max(0.f,u.water-.06f);
            if(c.attack<0)c.attack=w.now();
            c.waterUsed+=.06f;
            float boost=(u.model==26||u.model==27)&&c.type==FactoryFire?1.55f:
                (u.model==10||u.model==25)&&c.site&&w.d.lots.at(c.site).floors()>9?1.5f:1.f;
            c.fire=max(0.f,c.fire-(1.4f+spec.rate)*f.efficiency*boost*(w.e.council.on(45,c.site)?1.25f:1.f));
            if(!c.fire){
                c.out=w.now();++extinguished;attackMinutes+=1+c.out-c.attack;
                // Unfilled reinforcement requests are not completion prerequisites.
                c.need[Fight]=c.done[Fight]+c.assigned[Fight];c.why=0;painted=-1;
                if(c.type==HouseFire||c.type==FactoryFire)c.need[Help]=c.assigned[Help]+c.done[Help];
            }
            return;
        }
        if(w.now()<u.due)return;
        if(u.task==Fix&&c.type==Rebuild){
            for(auto &it:calls)if(it.second.site==c.site&&it.second.fire>0)return;
        }
        if(u.task==Aid&&!c.injured&&(c.type==Crash||c.type==HouseFire||c.type==FactoryFire||c.type==CarFire)){
            c.triaged=true;complete(w,c,Aid);++f.served;home(w,u,c.site,c.pos,c.road);return;
        }
        if(u.task==Tow&&c.type==Breakdown&&c.fault<4&&u.model==31){
            if(auto *v=w.agent(c.vehicle);v&&v->step==traffic::Travel&&w.e.spend(45,money::Repairs,c.id)){
                v->disabled=false;v->speed=0;v->wait=0;++repaired;
                complete(w,c,Tow);++f.served;home(w,u,c.site,c.pos,c.road);return;
            }
            c.fault=4;
        }
        if(u.task==Tow&&(c.fire>0||(c.injured&&!c.triaged)||c.done[Help]<c.need[Help]||c.done[Law]<c.need[Law]))return;
        if(u.task==Fix){
            if(c.type==Repair){
                if(w.e.expanded&&!w.e.fund[34]){c.why=13;return;}
                auto &v=pavement[c.road];v=min(100.f,v+spec.rate*f.efficiency*(w.e.expanded?w.e.fund[34]*.01f:1.f));
                if(v<99)return;
            }else{
                auto &b=w.d.lots.at(c.site);int &damage=land[c.site].damage;
                if(damage>0){
                    if((w.e.expanded&&!w.e.fund[35])||!w.e.spend(90,money::Repairs,c.site)){c.why=6;return;}
                    damage=max(0,damage-2);b.condition=min(100,b.condition+2);return;
                }
            }
        }
        if(u.task==Collect){
            auto &waste=land[c.site].waste;
            int n=min(60-u.load,int(waste));waste-=n;u.load+=n;
            if(nextBin(w,u,c))return;
        }
        if(u.task==Aid)c.triaged=true;
        if(u.task==Aid||u.task==Memorial||u.task==Tow||u.task==Collect||
           (u.task==Law&&c.type==Crime&&c.person&&w.p.alive(c.person)&&w.now()-c.time<420/c.severity)){
            transport(w,u,c);return;
        }
        if(u.task==Law&&c.type==Crime)release(w,c,false);
        if(u.task==Law&&c.site)land[c.site].crime=max(0,land[c.site].crime-8);
        if(u.task==Help&&c.type==UtilityFault){
            auto &m=w.d.lots.at(c.site).meter;
            if(!w.e.spend(125,money::Repairs,c.site))return;
            m.wear=95;m.fault=0;
        }
        complete(w,c,u.task);++f.served;
        home(w,u,c.site,c.pos,c.road);
    }
    void advance(World w,Unit &u){
        if(!u.base||u.stage==Idle)return;
        auto a=w.agent(u.agent);
        if(u.stage==Returning){
            if(!a){u.stage=Idle;u.agent=0;return;}
            if(!a->standby)return;
            if(flat(a->p-w.d.lots.at(u.base).local(4,.12f,-7))<2){home(w,u,u.base,{},0);return;}
            if(w.now()>=u.due){
                auto &l=w.sim.net.lanes[a->track()];home(w,u,0,a->p,w.g.edges[l.edge].uid);
            }
            return;
        }
        if(!calls.count(u.call)){
            if(!a){u.stage=Idle;u.agent=u.call=0;}
            else if(a->standby){auto &l=w.sim.net.lanes[a->track()];home(w,u,0,a->p,w.g.edges[l.edge].uid);}
            return;
        }
        auto &c=calls.at(u.call);
        if(!a||!c.live()||(u.stage==Hauling&&!posts.count(u.target))){
            if(u.stage==Hauling&&posts.count(u.target))posts.at(u.target).reserved-=max(1,u.load);
            if(a)home(w,u,c.site,c.pos,c.road);else{u.stage=Idle;u.call=u.agent=0;}
            if(c.live()){--c.assigned[u.task];c.why=2;c.state=Waiting;}
            return;
        }
        if(!a->standby)return;
        a->urgent=false;
        if(flat(a->p-a->pullOff)>1){
            auto &l=w.sim.net.lanes[a->track()];
            auto j=route(w,0,a->p,u.target,{},w.g.edges[l.edge].uid,u.stage==Outbound?c.road:0);
            if(!j||!drive(w,u,j,a->pullOff,u.stage,a->urgent))c.why=2;
            return;
        }
        auto &f=posts.at(u.base);
        if(u.stage==Outbound){
            ++c.arrived;c.state=OnSite;u.stage=Working;
            if(u.task==Fight&&c.fireArrival<0){
                c.fireArrival=w.now();fireTravel+=w.now()-c.time;++fireTrips;
            }
            if(c.first<0){c.first=w.now();auto &s=stats[c.type];s.response+=c.first-c.time;++s.arrivals;}
            u.due=w.now()+(u.task==Fight?(w.e.council.on(42,c.site)?1:2):int((3+2*c.severity)/max(.2f,f.efficiency)));u.condition=max(0.f,u.condition-.8f);
        }else if(u.stage==Working)work(w,u,c);
        else if(u.stage==Hauling){
            if(u.task==Tow){++towed;towMinutes+=w.now()-c.time;}
            auto &dest=posts.at(u.target);int qty=max(1,u.load);
            dest.reserved-=qty;dest.used+=qty;c.state=Processing;c.why=0;
            if(u.task==Collect){
                for(auto id:pickups[u.id])if(calls.count(id))complete(w,calls.at(id),Collect);
                pickups.erase(u.id);complete(w,c,Collect);++dest.served;
            }else{
                int duration=u.task==Aid?60*c.severity:u.task==Law?240:u.task==Memorial?90:120;
                if(w.p.alive(c.person)&&(u.task==Aid||u.task==Law)){
                    auto &q=w.p.people[c.person];q.where=u.target;q.care=u.task==Aid?3:4;
                }
                stays.push_back({c.id,u.target,u.task,w.now()+int(duration/max(.15f,dest.efficiency))});
            }
            a->loaded=false;u.load=0;home(w,u,u.target,{},0);
        }
    }
    void risks(World w){
        for(auto &it:w.p.places){
            Key k=it.first;auto &a=it.second;auto &s=w.d.lots.at(k);auto &l=land[k];
            int workers=int(a.workers.size()),people=a.occupied+workers;
            l.category=s.design.civic>=0&&catalog[s.design.civic].branch==Medicine?2:utility::sink(s.design.plant)?3:s.industrial()?1:0;
            l.waste+=a.occupied*(w.e.council.on(11,k)?.044f:.055f)+workers*(s.shop()?.065f:.026f)+(w.market.operating.count(k)?1.8f:0)+
                   (l.category==3?s.meter.rate*.01f:0)+(l.category==2?posts.at(k).used*.15f:0);
            if(l.waste>=16)report(w,Trash,k,l.waste>=48?2:1);
            a.sanitation=min(35,int(max(0.f,l.waste-22)*.45f)+l.damage/5);
            l.risk=min(100,2+max(0,95-s.condition)/4+int(s.meter.age/5000)+int(s.industrial())*6+int(w.market.operating.count(k))*4+a.utilityStress/6);
            if(w.e.council.on(41,k))l.risk=l.risk*4/5;
            if(w.e.council.on(43,k))l.risk=max(1,l.risk-max(0,95-s.condition)/6);
            if(w.e.council.on(44,k)&&s.industrial())l.risk/=2;
            if(l.damage>0){
                if(l.damage>=60)s.meter.reliability=0;
                bool burning=false;for(auto &entry:calls)if(entry.second.site==k&&entry.second.fire>0)burning=true;
                if(!burning)report(w,Rebuild,k,1);
            }
            if(s.meter.fault)report(w,UtilityFault,k,2);
            if(!intensity)continue;
            if(people&&chance(l.risk,110000))report(w,s.units(true)?HouseFire:FactoryFire,k,1+pick(3));
            if(!s.meter.fault&&faultRate&&chance(faultRate*(s.meter.wear<55?50:1),4000000)){
                s.meter.fault=s.design.plant>=0?1+utility::group(s.design.plant):1+pick(3);
                s.normalizeDemand();
                if(s.meter.fault)report(w,UtilityFault,k,2);
            }
            if(a.families.empty())continue;
            auto &h=w.p.families[a.families[pick(int(a.families.size()))]];
            if(!h.count)continue;
            Id id=h.members[pick(h.count)];auto &q=w.p.people[id];
            if(q.caseID||q.moving||q.where!=k)continue;
            int poor=h.income<h.expenses?20:0;
            int strain=12+w.p.stats.unemployment()/2+poor+max(0,80-int(q.happy))+a.utilityStress+(l.crime/2);
            if(chance(min(3000,a.occupied*strain),1800000)){
                report(w,Crime,k,1+pick(3),q.age>=18?id:0);
            }else if(chance(min(4000,a.occupied*(8+a.illnessRisk+a.sanitation+max(0,85-int(q.health))+q.age/6)),450000)){
                report(w,Sickness,k,1+pick(3),id);
            }
        }
        // Risks are sampled per operating hour, independently of camera / LOD.
        for(auto k:w.market.operating)if(chance(1,2700)&&w.p.places.count(k))report(w,Industrial,k,2);
        for(auto &v:w.sim.agents){
            if(w.e.council.on(10)&&v.step==traffic::Parked&&v.family&&!v.unit&&!v.disabled&&v.goal.space>=0&&v.goal.space<int(w.sim.net.spaces.size())){
                auto &bay=w.sim.net.spaces[v.goal.space];
                if(bay.curb&&bay.entry.track>=0){
                    auto &lane=w.sim.net.lanes[bay.entry.track];float at=lane.project(v.p);
                    if(min(at,lane.length()-at)<7)report(w,Breakdown,0,1,0,v.id,w.g.edges[lane.edge].uid);
                }
            }
            if(v.foot||v.unit||v.disabled||v.step!=traffic::Travel||v.speed<2)continue;
            auto &l=w.sim.net.lanes[v.track()];auto id=w.g.edges[l.edge].uid;
            int risk=int((100-l.condition)*.5f+w.sim.net.heat[l.edge]*27+v.speed+2*w.sim.net.nodes[l.to].arms.size());
            risk+=int((1-l.hazard)*110);
            if(!chance(risk,230000))continue;
            int type=pick(12);report(w,type==0?CarFire:type<5?Breakdown:Crash,0,1+pick(3),w.p.alive(v.person)?v.person:0,v.id,id);
        }
        for(int i=0;i<int(w.g.edges.size());i++){
            auto &r=w.g.edges[i];if(r.type==road::walk)continue;
            auto &v=pavement[r.uid];
            int heavy=0;
            for(int lane:w.sim.net.byEdge[i])for(int j:w.sim.nearLane[lane])heavy+=w.sim.agents[j].kind==traffic::Lorry;
            v=max(10.f,v-(.008f+.12f*w.sim.net.heat[i]+heavy*.015f)*(1.6f-w.e.fund[16]*.006f));
            if(v<60)report(w,Repair,0,1,0,0,r.uid);
        }
        if(patrol>0&&pick(100)<patrol&&!w.p.streets.empty()){
            int best=-1;Key key=0;
            for(int j=0;j<10;j++){
                Key k=w.p.streets[pick(int(w.p.streets.size()))];
                if(!posts.count(k)&&land[k].crime>best){best=land[k].crime;key=k;}
            }
            for(auto &it:units)if(it.second.base&&it.second.stage==Idle&&catalog[posts.at(it.second.base).type].branch==Police&&key){
                report(w,Beat,key,1);break;
            }
        }
    }
    void progress(World w,Incident &c){
        if(!c.live())return;
        if((c.site&&!w.p.places.count(c.site))||(c.road&&!w.sim.net.lookup.count(c.road))){
            if(c.walker&&posts.count(c.clinic))--posts.at(c.clinic).reserved;
            if(c.state==Processing)for(auto &stay:stays)if(stay.call==c.id)return;
            c.why=7;release(w,c,false);close(c,w.now(),false);return;
        }
        if(c.walker&&!w.agent(c.walker)){
            c.walker=0;
            if(posts.count(c.clinic))--posts.at(c.clinic).reserved;
            if(!posts.count(c.clinic)||!w.p.alive(c.person)||w.p.places.at(c.clinic).doors.empty()){
                --c.assigned[Aid];c.state=Waiting;c.why=2;c.clinic=0;return;
            }
            ++posts.at(c.clinic).used;c.first=w.now();c.state=Processing;
            auto &q=w.p.people[c.person];q.care=3;q.where=c.clinic;
            stays.push_back({c.id,c.clinic,Aid,w.now()+45});
        }
        if(c.need[Aid]&&!c.injured&&!c.done[Aid]&&!c.assigned[Aid]&&
           ((c.type==Crash&&c.done[Law])||((c.type==HouseFire||c.type==FactoryFire||c.type==CarFire)&&c.out>=0))){
            c.triaged=true;c.done[Aid]=1;
            if(c.complete()){close(c,w.now());return;}
        }
        if(c.fire>0){
            if(c.site){
                auto &m=w.d.lots.at(c.site).meter;
                if(pressure(w,c.site))land[c.site].hydrant=min(1.f,land[c.site].hydrant+m.got[1]/60.f);
            }
            c.fire=min(140.f,c.fire+(c.fireArrival<0?.19f:.095f));
            if(c.fire>88)c.need[Fight]=max(c.need[Fight],2);
            if(c.fire>120)c.need[Fight]=max(c.need[Fight],3);
            if(c.site&&w.now()%8==0){
                auto &b=w.d.lots.at(c.site);int &damage=land[c.site].damage;
                damage=min(100,damage+1);b.condition=max(0,b.condition-1);
                if(c.fire>88&&!c.spread&&chance(1,c.fireArrival<0?16:64)){
                    for(auto &it:w.p.places)if(it.first!=c.site&&flat(it.second.p-c.pos)<(w.d.lots.at(it.first).industrial()?39:29)){
                        report(w,w.d.lots.at(it.first).industrial()?FactoryFire:HouseFire,it.first,1);c.spread=true;break;
                    }
                }
            }
        }
        if(c.type==Sickness&&c.state==Waiting&&w.p.alive(c.person)){
            auto &q=w.p.people[c.person];
            if(c.severity==1&&w.now()-c.time>=480){release(w,c,true);close(c,w.now());}
            else if(c.severity>=2&&w.now()%120==0){
                q.health=max(1,int(q.health)-c.severity);
                if(q.health<=5&&w.now()-c.time>1440&&chance(1,8)){
                    release(w,c,false);w.p.death(q,w.sim);close(c,w.now(),false);
                }
            }
        }
        if(c.type==Crime&&c.state==Waiting&&w.now()-c.time>720){
            release(w,c,false);close(c,w.now(),false);
        }
        if(c.type==Death&&c.site&&w.now()-c.time>180)w.p.places.at(c.site).sanitation=max(12,w.p.places.at(c.site).sanitation);
        if(c.type==Beat&&c.state==Waiting&&w.now()-c.time>60)close(c,w.now(),false);
    }
    void tick(World w){
        if(!w.e.begun)return;
        sync(w);
        if(last==w.now())return;
        last=w.now();bool hourly=last%60==0;
        for(auto &entry:w.p.losses)if(w.p.places.count(entry.where))report(w,Death,entry.where,2,entry.person);
        w.p.losses.clear();
        for(auto &pair:posts)provision(w,pair.first,pair.second,hourly);
        // Reconcile physical obstructions, including restored and externally disabled cars.
        for(auto &v:w.sim.agents)if(v.disabled&&!v.unit&&!v.foot&&v.step!=traffic::Done)
            report(w,Crash,0,1,v.person,v.id);
        if(hourly)risks(w);
        discharge(w);
        for(auto &pair:calls)progress(w,pair.second);
        for(auto it=units.begin();it!=units.end();){
            auto &u=it->second;
            if(!u.base){
                if(auto a=w.agent(u.agent))a->step=traffic::Done;
                if(u.call&&calls.count(u.call)){
                    auto &c=calls.at(u.call);--c.assigned[u.task];c.state=Waiting;
                    if(u.stage==Hauling&&posts.count(u.target))posts.at(u.target).reserved-=max(1,u.load);
                }
                it=units.erase(it);continue;
            }
            if(u.stage==Idle){
                auto &b=w.d.lots.at(u.base);
                if(catalog[posts.at(u.base).type].branch==Fire&&b.meter.got[1]>0)
                    u.water=min(tank(u.model),u.water+b.meter.got[1]/(60.f*max(1,posts.at(u.base).fleet)));
                if(hourly&&u.condition<85&&w.e.spend(120,money::Repairs,u.base))u.condition=min(100.f,u.condition+12);
            }else advance(w,u);
            ++it;
        }
        for(auto it=calls.begin();it!=calls.end();){
            auto &c=it->second;
            if(!c.live()){
                journal.push_front(c);if(journal.size()>400)journal.pop_back();
                it=calls.erase(it);
            }else ++it;
        }
        w.p.burning=w.p.unsafeHomes;
        for(auto &it:calls){
            auto &c=it.second;
            if(c.fire>0&&c.site&&(c.type==HouseFire||c.type==FactoryFire))w.p.burning.insert(c.site);
        }
        if(w.p.burning.empty())w.p.refuge.clear();
        auto begin=Clock::now();
        vector<Incident*> queue;
        for(auto &it:calls){
            auto &c=it.second;
            for(int j=0;j<Tasks;j++)if(c.done[j]+c.assigned[j]<c.need[j]){queue.push_back(&c);break;}
        }
        stable_sort(queue.begin(),queue.end(),[&](auto a,auto b){
            auto priority=[&](auto c){return c->type==Beat?-1:c->priority()*600+min(599,last-c->time);};
            return priority(a)>priority(b);
        });
        int attempts=0;
        if(automatic)for(auto c:queue){
            if(c->why&&((last+c->id)%5))continue;
            for(int j=0;j<Tasks;j++)if(c->done[j]+c->assigned[j]<c->need[j]){assign(w,*c,j);++attempts;}
            if(attempts>=16)break;
        }
        dispatchMs+=chrono::duration<double,milli>(Clock::now()-begin).count();
        if(hourly||!calls.empty()||last%5==0){
            for(auto &l:w.sim.net.lanes)if(!l.foot)l.condition=pavement[w.g.edges[l.edge].uid];
            for(auto &pair:calls){
                auto &c=pair.second;if(!c.road||!w.sim.net.lookup.count(c.road))continue;
                if(c.vehicle){
                    auto *a=w.agent(c.vehicle);if(a&&a->disabled)w.sim.net.lanes[a->track()].condition=0;
                }else if(c.type==Repair)for(int i:w.sim.net.byEdge[w.sim.net.lookup.at(c.road)])
                    if(!w.sim.net.lanes[i].foot)w.sim.net.lanes[i].condition=min(w.sim.net.lanes[i].condition,35.f);
            }
            w.e.tune(w.sim);
        }
        if(last%15==0)painted=-1;
    }
};
}
