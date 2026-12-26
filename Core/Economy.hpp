#pragma once
#include "Population.hpp"
#include "Council.hpp"
namespace ca::money {
using life::Population;
using life::Id;
using life::Key;
using city::Site;
using city::District;
using Money=long long;
enum Difficulty {Easy,Normal,Hard,Free};
enum Reason {Income,Property,Commerce,Industry,Offices,Mixed,Road,Building,Parking,Refund,Maintenance,PublicCare,
             Borrow,Principal,Interest,Grant,Rent,Sale,Wages,Import,Export,Fuel,Capital,Reserve,Purchase,Repairs,Networks,PowerBill,WaterBill,DrainBill,GridBuy,GridSell,Operation,Discount,ReasonCount};
inline constexpr const char *titles[]={"НДФЛ","Жилая недвижимость","Торговля","Промышленность","Офисы","Смешанные здания",
    "Дорожные работы","Застройка","Парковки","Отмена работ","Содержание дорог и света","Городские объекты","Кредит","Основной долг","Проценты",
    "Субсидии","Аренда","Покупки","Зарплата","Закупки","Внешние заказы","Транспорт","Капитал","Семейный резерв","Покупка жилья","Эксплуатация","Инженерные сети","Электричество","Вода","Канализация","Импорт энергии","Экспорт энергии","Обслуживание сетей","Льготы ЖКХ"};
inline constexpr const char *services[]={"Дороги и освещение","Общественный транспорт","Электричество","Водоснабжение","Канализация","Здравоохранение",
    "Полиция","Пожарная охрана","Спасатели","Похоронные службы","Образование","Вывоз мусора","Парки","Социальные программы","Городские здания","Скорая помощь","Дорожные службы","Исправительные учреждения","Почта","Связь","Цифровая инфраструктура","Трамваи","Такси","Метро","Железные дороги","Водный транспорт","Авиация","Спорт","Культура","Отопление","Эвакуация","Зимнее обслуживание","Гражданская оборона","Метеослужбы","Дорожная помощь","Восстановление","Управление движением"};
inline constexpr const char *brackets[]={"Малообеспеченная","Низкий доход","Средний доход","Обеспеченная","Высокий доход"};
inline constexpr const char *roles[]={"Без работы","Продавец","Повар","Оператор","Инженер","Специалист","Аналитик","Кладовщик","Учитель","Программист","Водитель","Врач","Полицейский","Пожарный","Спасатель","Научный сотрудник","Медицинский работник","Техник"};
enum Alert {Broke,Deficit,Due,Unemployment,Failure,Slow,TaxRise,Growth,Underfunded,AlertCount};
inline constexpr const char *messages[]={"Недостаточно средств для строительства","Расходы выше доходов","Завтра платёж по кредиту",
    "Выросла безработица","Предприятие обанкротилось","Спрос на жильё снизился","Налоговые поступления выросли","Население выросло","Снижено финансирование инфраструктуры"};
struct Entry {int minute;Reason reason;Money amount;Key ref;};
struct Note {int minute;Alert code;};
struct Flow {
    Money revenue=0,expense=0,financing=0;
    array<Money,ReasonCount> lines{};
    Money construction()const{return -min(0LL,lines[Road])-min(0LL,lines[Building])-min(0LL,lines[Parking])-min(0LL,lines[Networks]);}
    Money regular()const{return expense-construction();}
    Money result()const{return revenue-expense;}
    Money change()const{return result()+financing;}
    Money taxes()const{Money x=0;for(int i=0;i<6;i++)x+=lines[i];return x;}
    void add(Reason r,Money n){
        lines[r]+=n;
        if(r==Borrow||r==Principal)financing+=n;
        else if(n>0)revenue+=n;else expense-=n;
    }
};
struct Pay {
    Money cash=0,gross=0,withheld=0,spent=0;
    Key employer=0;
    int role=0;
};
struct Household {
    Money cash=0,net=0,rent=0,food=0,goods=0,travel=0,tax=0,support=0;
    int grade=2,arrears=0;
    Key owned=0;
    Money out()const{return rent+food+goods+travel+tax;}
};
struct Accounts {
    Money sales=0,payroll=0,supplies=0,care=0,tax=0,grant=0;
    Money cost()const{return payroll+supplies+care+tax;}
    Money profit()const{return sales+grant-cost();}
};
struct Firm {
    Money cash=0;
    Accounts current,last;
    int losses=0,wins=0,reopen=-1,capacity=0;
    bool failed=false;
    trade::Stock goods;
};
struct Estate {
    Money value=0,rent=0;
    int grade=0,jobless=0,activity=0;
};
struct Stats {
    int green=0,red=0,closed=0;
    Money pay=0,family=0,savings=0,price=0;
};
struct Point {int day;Money cash,net,taxes,debt,wage,revenue=0,expense=0,construction=0;};
struct Loan {
    Money borrowed=0,left=0;
    int opened=0,months=0,rate=0,due=0;
    Money part()const{return min(left,(borrowed+months-1)/months);}
    Money interest()const{return (left*rate+1199)/1200;}
};
struct Quote {Money price=0,upkeep=0;};
struct Treasury {
    Council council;
    Difficulty mode=Normal;
    Money cash=0,external=0,developers=0,initial=0,roads=0,publicCost=0,creditBase=0;
    Money roadRemainder=0,careRemainder=0;
    int now=510,lastHour=8,failed=0,wear=100,layer=0;
    bool begun=false,expanded=false;
    int level=1;
    array<int,15> unlocks{};
    int required(const Site &a)const{
        auto &b=a.design;
        if(b.project>=0)return metro::list[b.project].level;
        if(b.civic>=0)return clamp(civic::catalog[b.civic].price/85000,1,7);
        if(b.plant>=0)return b.plant==utility::Nuclear?9:b.plant<4?3:1;
        if(b.recipe>=0)return b.recipe>=35&&b.recipe<trade::stores?5:1;
        return a.kind==city::GlassTower?9:a.kind==city::Condo?7:a.kind==city::HighFlat?4:a.kind==city::Mall?3:1;
    }
    bool open(int rank)const{return !expanded||unlimited()||rank<=level;}
    void progress(int count){
        if(!expanded){expanded=true;copy_n(metro::thresholds,15,unlocks.begin());}
        while(level<15&&count>=unlocks[level]){
            ++level;
            if(!unlimited())transfer(external,cash,metro::bonus(level),Grant,level);
            notify(Growth);
        }
    }
    int roadLevel(int kind)const{return road::types[kind].express?4:kind==2?3:1;}
    int rates[6]={10,10,10,10,10,10},fund[37]{},aid[4]{};
    int lastNote[AlertCount]{};
    Flow month,today,previous;
    Stats stats;
    deque<Entry> ledger,privateLog;
    deque<Note> notes;
    deque<Money> reversals;
    vector<Loan> loans;
    deque<Point> points;
    unordered_set<Key> bays;
    size_t roadCount=0;
    int day()const{return now/1440;}
    bool unlimited()const{return mode==Free;}
    int factor()const{return mode==Easy?70:mode==Hard?135:100;}
    bool afford(Money n)const{return n<=0||unlimited()||cash>=n;}
    void begin(Difficulty choice){
        if(begun)return;
        mode=choice;begun=true;
        cash=initial=mode==Easy?5000000:mode==Hard?500000:1000000;
        fill_n(fund,37,100);fill_n(lastNote,AlertCount,-10000);
        transfer(external,developers,25000000,Capital);
    }
    void notify(Alert code){
        if(now-lastNote[code]<(code==Broke?1:1440))return;
        notes.push_front({now,code});lastNote[code]=now;if(notes.size()>96)notes.pop_back();
    }
    // A signed city entry and two equal opposite balance changes, in whole rubles.
    void transfer(Money &from,Money &to,Money n,Reason why,Key ref=0){
        if(n<=0||&from==&to)return;
        from-=n;to+=n;
        bool city=&from==&cash||&to==&cash;
        Money amount=&from==&cash?-n:n;
        if(city){month.add(why,amount);today.add(why,amount);}
        auto &journal=city?ledger:privateLog;
        if(city&&!journal.empty()&&journal.front().minute==now&&journal.front().reason==why&&
           (why<=Mixed||why==Grant||why==Rent)){
            journal.front().amount+=amount;journal.front().ref=0;
        }else journal.push_front({now,why,amount,ref});
        if(journal.size()>(city?2048:512))journal.pop_back();
    }
    bool spend(Money n,Reason why,Key ref=0){
        if(!afford(n)){notify(Broke);return false;}
        transfer(cash,external,n,why,ref);return true;
    }
    void tax(int group,int value){if(group>=0&&group<6)rates[group]=clamp(value,0,30);}
    bool active(int service)const{return service>=0&&service<37&&(expanded||service==30||(service<18&&service!=1&&service!=10&&service!=12));}
    double efficiency(int service)const{return active(service)?fund[service]/100.:0.;}
    void funding(int group,int value){
        if(!active(group))return;
        fund[group]=clamp(value,0,150);
        if(fund[group]<65)notify(Underfunded);
    }
    void subsidy(int group,int value){if(group>=0&&group<4)aid[group]=clamp(value,0,500);}
    Money debt()const{Money d=0;for(auto &l:loans)d+=l.left;return d;}
    Money limit()const{
        // Loan proceeds cannot raise the borrowing base.
        Money base=initial/4+max(0LL,creditBase)*3;
        return max(0LL,min(2*initial,base)-debt()+min(0LL,cash)/3);
    }
    int apr()const{return (mode==Easy?6:mode==Hard?15:10)+(cash<0?6:0);}
    bool borrow(Money n,int term){
        if(n<10000||n>limit()||term<1||term>36)return false;
        if(loans.size()>=64){
            auto i=find_if(loans.begin(),loans.end(),[](auto &l){return !l.left;});
            if(i==loans.end())return false;
            loans.erase(i);
        }
        loans.push_back({n,n,day(),term,apr(),day()+30});
        transfer(external,cash,n,Borrow);return true;
    }
    bool repay(size_t i,bool early){
        if(i>=loans.size())return false;
        auto &l=loans[i];if(!l.left||(!early&&day()<l.due))return false;
        Money principal=early?l.left:l.part();
        Money interest=early?(l.interest()*clamp(day()-l.due+30,0,30)+29)/30:l.interest();
        if(early&&!afford(principal+interest))return false;
        transfer(cash,external,interest,Interest,i+1);transfer(cash,external,principal,Principal,i+1);
        l.left-=principal;l.due+=30;return true;
    }
    Money roadPrice(const road::Path &path,int type,const Surface &s)const{
        double n=0;
        for(size_t i=1;i<path.size();i++){
            V p=(path[i]+path[i-1])*.5f;
            float dz=p.y-s.ground(p.x,p.z);
            n+=road::len(path[i]-path[i-1])*road::types[type].rate*(dz>1.2?1.85:dz< -1.2?2.25:1.);
        }
        return llround(n*factor()/100.);
    }
    Money roadService(Money n)const{return (n*fund[0]+4999)/5000;}
    Money pipes(const road::Editor &r)const{
        if(r.mode==road::Remove||r.mode==road::Replace)return 0;
        int rate=(r.services&1?3:0)+(r.services&2?4:0)+(r.services&4?5:0);
        double length=0;
        if(r.links.empty()){if(r.kind<=3)length=road::metres(r.draft);}
        else for(auto &l:r.links)if(l.type<=3&&(r.mode!=road::Circle||l.ring))length+=road::metres(l.path);
        return llround(length*rate*factor()/100);
    }
    Quote quote(const road::Editor &r,const Surface &s)const{
        if(r.mode==road::Remove)return {};
        Money n=0;
        if(!r.links.empty()){
            for(auto &l:r.links)if(r.mode!=road::Circle||l.ring)n+=roadPrice(l.path,l.type,s);
            n=n*115/100;
        }else n=roadPrice(r.draft,r.kind,s);
        if(!r.structure()&&r.corridor>=3)n+=llround(r.length*(r.corridor>=5?45:27));
        Money lights=!r.structure()&&road::types[r.kind].lights?n*8/100:0;
        return {n+pipes(r),roadService(n+lights)+pipes(r)/100};
    }
    bool build(road::Editor &r,const Surface &s){
        if(!r.ready()||(r.mode!=road::Remove&&!open(roadLevel(r.kind))))return false;
        auto q=quote(r,s);
        if(!afford(q.price)){notify(Broke);return false;}
        Money pipesCharge=pipes(r);
        if(!r.commit(s))return false;
        Money extra=pipesCharge;spend(q.price-extra,Road);spend(extra,Networks);reversals.push_back(q.price);
        while(reversals.size()>r.history.size())reversals.pop_front();
        return true;
    }
    bool undo(road::Editor &r,const Surface &s){
        if(!r.undo(s))return false;
        if(!reversals.empty()){transfer(external,cash,reversals.back(),Refund);reversals.pop_back();}
        return true;
    }
    static Key location(V v){
        return (Key(uint32_t(lroundf(v.x*10)))<<32)|uint32_t(lroundf(v.z*10));
    }
    int newBays(const traffic::Network &net)const{
        int n=0;for(auto &b:net.spaces)if(b.curb&&!bays.count(location(b.p)))++n;
        return n;
    }
    Money bayCost()const{return 12*factor();}
    bool improveParking(traffic::Network &net){
        int count=newBays(net);if(!count||!spend(count*bayCost(),Parking))return false;
        for(auto &b:net.spaces)if(b.curb){b.municipal=true;bays.insert(location(b.p));}
        return true;
    }
    void alignParking(traffic::Network &net){
        unordered_set<Key> kept;
        for(auto &b:net.spaces)if(b.curb&&bays.count(location(b.p))){b.municipal=true;kept.insert(location(b.p));}
        bays.swap(kept);
    }
    void roadsChanged(const road::Graph &g,const Surface &s){
        roads=0;roadCount=g.edges.size();
        for(auto &e:g.edges){
            auto price=roadPrice(e.path,e.type,s);
            roads+=price*(100+int(e.ring)*12+int(road::types[e.type].lights)*8)/100;
        }
        for(auto &n:g.nodes)if(n.edges.size()>2)roads+=n.edges.size()*factor()*2;
    }
    Money infrastructure()const{return roadService(roads+bayCost()*Money(bays.size()));}
    Money facilities()const{return publicCost*fund[14]/10000;}
    Quote quote(const Site &a)const{
        if(a.design.project>=0){
            auto &v=metro::list[a.design.project];Money price=v.price*factor()/100;
            return {price,price*fund[v.budget()]/10000};
        }
        if(a.design.civic>=0){
            auto &v=civic::catalog[a.design.civic];Money price=v.price*factor()/100;
            return {price,price*fund[civic::budget(a.design.civic)]*a.meter.funding/500000};
        }
        if(a.design.plant>=0){
            Money price=utility::catalog[a.design.plant].cost*factor()/100;
            return {price,price*fund[2+utility::group(a.design.plant)]/5000};
        }
        Money n=Money(a.width*a.depth)*(a.industrial()?430:a.office()?625:500)*(a.floors()+2)*factor()/300;
        if(a.design.parking)n=Money(a.width*a.depth)*factor()*(1<<a.design.parking);
        if(a.units(true)&&council.on(39,a.key))n=n*9/10;
        return {n,n*fund[14]/10000};
    }
    void upkeep(){
        roadRemainder+=infrastructure();careRemainder+=facilities();
        transfer(cash,external,roadRemainder/720,Maintenance);
        transfer(cash,external,careRemainder/720,PublicCare);
        roadRemainder%=720;careRemainder%=720;
    }
    void endDay(){
        if(today.result()<0)notify(Deficit);
        if(today.taxes()>0&&today.taxes()>previous.taxes())notify(TaxRise);
        creditBase=(creditBase*6+(today.taxes()-infrastructure()/30-facilities()/30)*30)/7;
        if(!points.empty()&&points.back().day==day()-1)points.pop_back();
        points.push_back({day()-1,cash,today.result(),today.taxes(),debt(),stats.pay,today.revenue,today.expense,today.construction()});
        if(points.size()>3650)points.pop_front();
        previous=today;today={};
        if(life::calendar(day()).day==1)month={};
        wear=clamp(wear+(fund[0]>=100?2:fund[0]/20-5),20,100);
        for(size_t i=0;i<loans.size();i++)if(loans[i].left){
            if(loans[i].due==day()+1)notify(Due);
            if(loans[i].due<=day())repay(i,false);
        }
    }
};
struct Economy: Treasury {
    Money escrow=0;
    unordered_set<Id> purchasing;
    vector<Pay> personal;
    vector<Household> budgets;
    unordered_map<Key,Firm> firms;
    unordered_map<Key,Estate> estates;
    uint64_t generation=~Key(0),topology=~Key(0);
    int lastMinute=-1,lastPopulation=0,lastUnemployment=0,lastDemand=0;
    Money base[6]{};
    int baseMinutes=510;
    Money forecast()const{
        Money n=0;for(int i=0;i<6;i++)n+=base[i]*rates[i]/100;
        return n*43200/max(60,now-baseMinutes);
    }
    array<vector<Key>,60> batches;
    int previousLayer=0;
    void attach(Population &pop,District &district){
        pop.economic=true;
        pop.purchaseReceipt=[this](Id family,bool delivered){
            if(!purchasing.erase(family))return;
            transfer(escrow,delivered?external:budgets.at(family).cash,9500,delivered?Purchase:Refund,family);
        };
        pop.affordable=[this,&pop](Id id){
            auto h=pop.people[id].family;
            return h<budgets.size()&&budgets[h].cash>=75;
        };
        district.finance=[this](Site &b){
            Money cost=quote(b).price;
            if(cost>developers||!open(required(b)))return false;
            transfer(developers,external,cost,Building,b.key);b.paid=true;return true;
        };
    }
    bool place(city::Placement &a,zone::Grid &z,District &d,const Surface &s,bool municipal){
        if(!a.valid||!open(required(a.preview)))return false;
        if(metro::publicSite(a.preview.design.project))municipal=true;
        if(a.preview.design.parking||a.preview.design.civic>=0||a.preview.design.plant>=0)municipal=true;
        auto cost=quote(a.preview).price;
        if(municipal&&!afford(cost)){notify(Broke);return false;}
        if(!municipal&&(!d.pressure[city::market(a.preview.use)]||developers<cost))return false;
        auto key=a.preview.key;
        if(!a.commit(z))return false;
        d.reconcile(s,z);
        if(!d.lots.count(key)){z.undo();d.reconcile(s,z);return false;}
        Site &b=d.lots.at(key);b.municipal=municipal;b.paid=true;
        b.roadUID=a.preview.roadUID;b.streetGate=a.preview.streetGate;
        transfer(municipal?cash:developers,external,cost,Building,key);return true;
    }
    bool upgrade(District &d,zone::Grid &z,Key key){
        if(!d.lots.count(key))return false;
        auto &a=d.lots.at(key);Money cost=quote(a).price/5;
        if(a.municipal?!afford(cost):developers<cost){notify(Broke);return false;}
        if(!d.upgrade(z,key))return false;
        transfer(a.municipal?cash:developers,external,cost,Building,key);return true;
    }
    static int sector(const Site &a){return a.use==zone::Use::Mixed?Mixed:a.industrial()?Industry:a.office()?Offices:Commerce;}
    static int occupation(const Site &a,int study){
        if(a.design.project>=0){
            auto &v=metro::list[a.design.project];
            if(v.group==metro::School)return a.design.project==metro::Research?15:8;
            if(v.group==metro::Compute)return study>=5?15:9;
            if(v.group==metro::Radio)return 17;
            if(v.group==metro::Post||(v.group>=metro::Bus&&v.group<=metro::Air))return 10;
        }
        if(a.design.civic>=0){
            int branch=civic::catalog[a.design.civic].branch;
            if(branch==civic::Medicine||branch==civic::Medic)return study>=4?11:16;
            if(branch==civic::Police)return 12;
            if(branch==civic::Fire)return 13;
            if(branch==civic::Rescue)return 14;
            return 17;
        }
        if(a.kind==city::Warehouse)return 7;
        if(a.industrial())return study>1?4:3;
        if(a.office())return study>=3?6:5;
        return a.kind==city::Cafe||a.kind==city::Restaurant?2:1;
    }
    void wallets(Population &p){
        while(personal.size()<p.people.size()){
            Id i=Id(personal.size());personal.emplace_back();
            if(i&&p.alive(i)&&p.people[i].age>=18)transfer(external,personal.back().cash,4000+2000*p.people[i].education,Capital,i);
        }
        while(budgets.size()<p.families.size()){
            Id i=Id(budgets.size());budgets.emplace_back();
            if(!i)continue;
            auto &h=p.families[i];
            for(int k=0;k<h.count;k++){
                auto &balance=personal[h.members[k]].cash;
                transfer(balance,budgets[i].cash,balance*3/4,Reserve,i);
            }
        }
    }
    void sync(Population &p,District &d,traffic::Simulation &sim){
        wallets(p);
        if(generation==d.generation&&topology==sim.topology)return;
        generation=d.generation;topology=sim.topology;
        alignParking(sim.net);publicCost=0;
        for(auto &v:batches)v.clear();
        for(auto it=firms.begin();it!=firms.end();){
            if(!p.places.count(it->first)||!d.lots.at(it->first).units(false)){
                auto &v=it->second.cash;
                if(v>0)transfer(v,external,v,Capital,it->first);
                else transfer(external,v,-v,Capital,it->first);
                it=firms.erase(it);
            }else ++it;
        }
        estates.clear();
        for(auto &entry:p.places){
            Key key=entry.first;auto &a=entry.second;auto &b=d.lots.at(key);
            if(b.municipal&&b.design.project<0&&b.design.plant<0&&b.design.civic<0)publicCost+=quote(b).price;
            if(a.capacity)appraise(key,p,d);
            int jobs=b.units(false);
            if(!jobs)continue;
            auto [it,fresh]=firms.try_emplace(key);Firm &f=it->second;
            if(fresh){
                if(!metro::publicSite(b.design.project)&&b.design.plant<0&&b.design.civic<0)transfer(external,f.cash,40000+min(500,jobs)*5000,Capital,key);
                f.goods.recipe=b.production.recipe;
                if(metro::freightHub(b.design.project)){
                    f.goods.recipe=trade::stores+(b.design.project==metro::Tanker?4:6);
                    if(afford(6000))transfer(cash,f.cash,6000,Capital,key);
                }
                f.goods.limit=b.design.plant>=0?48:f.goods.recipe>=trade::stores?600:b.shop()?96:180;
                f.capacity=jobs;
            }else if(f.capacity<jobs&&!a.closed)a.jobs+=jobs-f.capacity;
            f.capacity=jobs;
            batches[scramble(uint32_t(key)^uint32_t(key>>32))%60].push_back(key);
        }
        tune(sim);
        if(layer)paint(p,d);
    }
    void tune(traffic::Simulation &sim){
        sim.slowFreight=council.on(4);sim.speedZone=council.on(5);sim.limitThrough=council.on(9);
        for(auto &l:sim.net.lanes)if(!l.foot)
            l.limit=l.baseLimit*(.45f+.0055f*l.condition)*min(1.f,.44f+.36f*wear/100.f+.20f*float(efficiency(0)));
    }
    void appraise(Key key,Population &p,District &d){
        auto &a=p.places.at(key);auto &b=d.lots.at(key);auto &e=estates[key];
        int access=(a.gate.track>=0?10:0)+min(12,int(p.employers.size()))+wear/10;
        int desirability=b.amenity-a.sanitation-int((1-b.meter.reliability)*30)+access+min(20,p.stats.happy/5)+d.pressure[city::market(b.use)]/4;
        int sqm=max(14,int(b.width*b.depth*b.floors())/max(1,a.apartments));
        int quality=b.use==zone::Use::Affordable?62:b.home()?106:94;
        e.value=Money(180000+sqm*4100)*(65+desirability+6*b.level)*quality/10000;
        e.rent=max(90LL,e.value/2500);
        a.rent=int(e.rent);
    }
    Money give(Money &dest,int index,Key ref){
        Money n=aid[index];
        if(!n||!afford(n))return 0;
        transfer(cash,dest,n,Grant,ref);return n;
    }
    void taxDue(Money &from,int index,Money taxable,Key ref,Money &line){
        base[index]+=taxable;
        Money n=taxable*rates[index]/100;
        if(index!=Income){
            n=n*council.multiplier(ref)/100;
            if(index>=Commerce&&(council.on(35,ref)))n=0;
            if(index>=Commerce&&council.advanced)n=n*(100-council.relief[4])/100;
            if(index==Property)n=min(n,max(0LL,from));
            council.credit(ref,n);
        }
        transfer(from,cash,n,Reason(index),ref);line+=n;
    }
    void saleCosts(Key key,int group,Money sales){
        auto &f=firms.at(key);auto &c=f.current;
        Money cost=sales*(group==Industry?32:group==Offices?15:47)/100;
        if(council.on(38,key))cost=cost*85/100;
        transfer(f.cash,external,cost,Import,key);c.supplies+=cost;
        taxDue(f.cash,group,sales,key,c.tax);
    }
    void buy(Population &p,District &d,const life::Population::Receipt &r){
        if(!p.alive(r.buyer))return;
        auto &person=p.people[r.buyer];auto &h=budgets[person.family];
        if(r.car&&!expanded){
            Money n=min(35LL,h.cash);
            transfer(h.cash,external,n,Fuel,r.buyer);h.travel+=n;personal[r.buyer].spent+=n;
        }
        bool meal=r.purpose==life::Dining;
        if((!meal&&r.purpose!=life::Groceries)||!firms.count(r.place)||!p.places.count(r.place)||p.places.at(r.place).closed)return;
        auto &f=firms.at(r.place);
        if((d.lots.at(r.place).design.project>=0&&!trade::edible(metro::list[d.lots.at(r.place).design.project].good))||!d.lots.at(r.place).shop()||d.lots.at(r.place).meter.reliability<.15f)return;
        auto &inventory=f.goods;
        int g=-1;
        for(int i=0;i<trade::Count;i++){
            int candidate=(int(r.buyer%trade::Count)+i)%trade::Count;
            if(trade::edible(candidate)&&inventory.available(candidate)>0){g=candidate;break;}
        }
        if(g<0){inventory.state=trade::NoInput;person.happy=uint8_t(max(0,int(person.happy)-2));return;}
        Money price=inventory.price(g,rates[sector(d.lots.at(r.place))])+50+(meal?40:0);
        if(h.cash<price||!inventory.consume(g,1))return;
        ++inventory.retail;
        if(!meal)for(int j:{trade::Furniture,trade::Clothes,trade::Goods,trade::Electronics,trade::Tools}){
            int extra=inventory.price(j,rates[Commerce])+25;
            if(h.cash>price+extra+300&&inventory.consume(j,1)){price+=extra;++inventory.retail;break;}
        }
        Money extra=meal?price/3:price*h.grade/10;
        transfer(h.cash,f.cash,price,Sale,r.place);f.current.sales+=price;
        taxDue(f.cash,sector(d.lots.at(r.place)),price,r.place,f.current.tax);
        h.food+=price-extra;h.goods+=extra;personal[r.buyer].spent+=price;
        person.needs[life::Food]=100;
        if(!meal)for(auto id:p.families[person.family].members)
            if(id&&id<p.people.size()&&p.alive(id))p.people[id].needs[life::Food]=100;
    }
    void processFirm(Key key,Population &p,District &d){
        auto &a=p.places.at(key);auto &f=firms.at(key);if(a.closed)return;
        auto &b=d.lots.at(key);auto &c=f.current;int group=sector(b);
        // One contractual hour. Only staffed production and professional services fulfil outside orders.
        Money sales=0;
        for(Id id:a.workers){
            auto &worker=p.people[id];auto &pay=personal[id];
            pay.role=occupation(b,worker.education);pay.employer=key;
            int baseRate=47+8*min(7,pay.role)+11*worker.education+2*b.level;
            if((pay.role==11&&worker.specialty==metro::Medical)||(pay.role==12&&worker.specialty==metro::Academy)||
               (pay.role==9&&worker.specialty==metro::Technology))baseRate+=40;
            int wage=baseRate*(f.losses?85:f.wins>=2?110:100)/100;
            if(council.on(37,key))wage=max(wage,council.benefits[5]);
            if(worker.caseID)wage=0;
            if(metro::publicSite(b.design.project)||b.design.plant>=0||b.design.civic>=0){
                int groupIndex=b.design.project>=0?metro::list[b.design.project].budget():b.design.civic>=0?civic::budget(b.design.civic):2+utility::group(b.design.plant);
                wage=wage*min(100,fund[groupIndex]*b.meter.funding/100)/100;
                if(b.design.civic>=0&&(!b.meter.enabled||worker.caseID))wage=0;
                if(afford(wage))transfer(cash,f.cash,wage,Wages,key);
            }
            Money gross=min<Money>(wage,max(0LL,f.cash));
            transfer(f.cash,pay.cash,gross,Wages,id);pay.gross+=gross;c.payroll+=gross;
            auto &family=p.families[worker.family];
            int band=gross<75?0:gross<120?1:2;
            int rate=council.advanced?council.brackets[band]:rates[Income],relief=0;
            if(council.advanced){
                if(worker.age>=65)relief=max(relief,council.relief[0]);
                int children=0;for(int j=0;j<family.count;j++)children+=p.people[family.members[j]].age<18;
                if(children>=3)relief=max(relief,council.relief[1]);
                if(budgets[worker.family].grade<2)relief=max(relief,council.relief[2]);
                if(worker.schoolKey)relief=max(relief,council.relief[3]);
            }
            base[Income]+=gross;
            Money withheld=gross*rate*(100-relief)*council.multiplier(worker.home)/1000000;
            transfer(pay.cash,cash,withheld,Income,id);council.credit(worker.home,withheld);
            council.taxes[band]+=withheld;pay.withheld+=withheld;
            Money take=gross-withheld;
            worker.income+=int(take);auto &h=budgets[worker.family];
            transfer(pay.cash,h.cash,take*4/5,Reserve,worker.family);h.net+=take;
            if(b.office()&&!worker.caseID&&!worker.moving&&worker.where==key&&worker.doing==life::Job)
                sales+=Money((580+50*worker.education)*b.meter.reliability*(expanded?.55f+.0045f*b.internet:1.f));
        }
        transfer(external,f.cash,sales,Export,key);c.sales+=sales;
        if(sales)saleCosts(key,group,sales);
        if(metro::publicSite(b.design.project)||b.design.plant>=0||b.design.civic>=0)return;
        Money rent=min(max(0LL,f.cash),Money(9+f.capacity/3+b.area()/32+b.level*2));
        transfer(f.cash,b.municipal?cash:developers,rent,Rent,key);c.care+=rent;
    }
    void closeFirm(Key key,Population &p,District &d){
        auto &a=p.places.at(key);auto &f=firms.at(key);auto &b=d.lots.at(key);
        if(metro::publicSite(b.design.project)||b.design.plant>=0||b.design.civic>=0){f.last=f.current;f.current={};return;}
        if(a.closed){
            if(day()<f.reopen||d.pressure[city::market(b.use)]<8)return;
            if(f.cash<0)transfer(external,f.cash,-f.cash,Capital,key);
            transfer(external,f.cash,25000+min(250,f.capacity)*3000,Capital,key);
            a.closed=false;f.failed=false;a.jobs=max(1,f.capacity/2);f.losses=0;
            return;
        }
        f.current.grant=give(f.cash,sector(b)==Industry?2:b.office()?3:1,key);
        Money subsidy=(council.on(31,key)&&f.capacity<=10?90:0)+(council.on(32,key)&&b.industrial()?135:0)+
            (council.on(33,key)&&b.production.recipe>=0&&b.production.recipe<4?150:0)+
            (council.on(34,key)&&b.design.project>=0&&metro::list[b.design.project].group==metro::Compute?210:0)+
            (council.on(36,key)?int(a.workers.size())*18:0);
        if(afford(subsidy)){transfer(cash,f.cash,subsidy,Grant,key);f.current.grant+=subsidy;}
        if(council.advanced){
            Money profit=max(0LL,f.current.profit())*council.extra[0]/100;
            Money emissions=b.industrial()?council.extra[3]*max(1,a.jobs):0;
            transfer(f.cash,cash,profit+emissions,Reason(sector(b)),key);
            f.current.tax+=profit+emissions;council.taxes[3]+=profit;council.taxes[6]+=emissions;council.credit(key,profit+emissions);
        }
        f.last=f.current;f.current={};
        if(b.municipal&&b.industrial()){
            Money distributable=max(0LL,f.last.sales-f.last.cost());
            Money reserve=max(5000LL,f.last.cost());
            Money dividend=min(distributable,max(0LL,f.cash-reserve));
            transfer(f.cash,cash,dividend,Sale,key);
        }
        if(f.last.profit()>0){f.losses=0;++f.wins;}
        else{++f.losses;f.wins=0;}
        if(f.wins>=2)a.jobs=min(f.capacity+max(1,f.capacity/4),a.jobs+max(1,a.jobs/10));
        if(f.losses>=3)a.jobs=max(1,a.jobs*4/5);
        if(f.cash<=0||f.losses>=7){
            a.closed=true;a.jobs=0;f.failed=f.cash<=0;
            if(f.failed){++failed;notify(Failure);}
            f.reopen=day()+(f.failed?7:3);
        }
        while(int(a.workers.size())>a.jobs){
            Id id=a.workers.back();a.workers.pop_back();
            p.people[id].work=0;p.people[id].income=0;
        }
    }
    void familyDay(life::Family &h,Population &p,District &d,traffic::Simulation &sim){
        auto &w=budgets[h.id];auto &e=estates.at(h.home);
        auto &building=d.lots.at(h.home);
        w.support=give(w.cash,0,h.id);
        w.grade=w.net<600*h.count?0:w.net<1100*h.count?1:w.net<1800*h.count?2:w.net<2600*h.count?3:4;
        if(w.owned!=h.home)w.owned=0;
        if(!w.owned&&!building.municipal&&w.cash>e.value*2){
            transfer(w.cash,developers,e.value,Purchase,h.home);w.owned=h.home;
        }
        Money rent=w.owned?e.rent/4:e.rent;
        auto activeHere=[&](int rule){return council.on(rule,h.home);};
        auto &v=council.benefits;
        int children=0;
        Money aid=0;
        for(int i=0;i<h.count;i++){
            auto &person=p.people[h.members[i]];children+=person.age<18;
            if(person.age>=65&&activeHere(24))aid+=v[0];
            if(person.eligible()&&!person.work&&!person.schoolKey&&activeHere(25))aid+=v[1];
            if(person.health<65&&activeHere(22))aid+=48;
            if(person.schoolKey){
                if(activeHere(21))aid+=20;
                if(person.age<18&&activeHere(28))aid+=17;
                if(person.age>=18&&activeHere(29))aid+=v[4];
            }
        }
        if(children>=3&&activeHere(23))aid+=v[2];
        if(w.grade==0){++council.poor;if(activeHere(26))aid+=v[3];}
        if(activeHere(27)&&!w.owned)aid+=rent/4;
        if(activeHere(8)&&h.electric&&h.cars)aid+=45;
        aid=aid*fund[13]/100;
        if(aid>0&&afford(aid)){
            transfer(cash,w.cash,aid,Grant,h.id);w.support+=aid;w.net+=aid;
            council.support+=aid;++council.recipients;
        }
        Money tax=e.value/5400*rates[Property]/100*council.multiplier(h.home)/100;
        for(int j=0;j<h.count&&w.cash<rent+tax;j++){
            auto &wallet=personal[h.members[j]].cash;
            transfer(wallet,w.cash,min(wallet,rent+tax-w.cash),Reserve,h.id);
        }
        w.rent=min(w.cash,rent);
        transfer(w.cash,building.municipal?cash:developers,w.rent,Rent,h.home);
        w.tax=0;taxDue(w.cash,Property,min(e.value/5400,w.cash*100/max(1,rates[Property])),h.home,w.tax);
        w.arrears=w.rent<rent||w.tax<tax?w.arrears+1:0;
        if(council.advanced){
            Money car=min(max(0LL,w.cash),1LL*h.cars*council.extra[1]);
            Money sales=min(max(0LL,w.cash-car),(w.food+w.goods)*council.extra[2]/100);
            transfer(w.cash,cash,car+sales,Purchase,h.home);council.taxes[4]+=car;council.taxes[5]+=sales;
            council.credit(h.home,car+sales);w.tax+=car+sales;
        }
        h.stress=clamp((2-w.grade)*3+rates[Income]/3+rates[Property]/4-6+12*w.arrears+(building.municipal?(100-fund[14])/6:0),-6,65);
        h.stress=clamp(h.stress-int(w.support/60)+int(w.tax/100),-6,65);
        h.expenses=int(w.out());h.income=int(w.net);
        if(!expanded&&!h.away&&!w.arrears&&w.grade>=2&&w.cash>18000&&h.cars<(w.grade==4?2:1)&&!purchasing.count(h.id)){
            auto &home=p.places.at(h.home);
            if(home.gate.track>=0&&!sim.net.lanes[home.gate.track].foot){
                auto trip=p.toBay(sim,home.gate,home);
                if(trip&&sim.launch(home.gate,trip.to,traffic::Sedan,0,Population::purchaseTag+h.id,&trip.path)){
                    transfer(w.cash,escrow,9500,Reserve,h.id);purchasing.insert(h.id);
                }
            }
        }
        for(int j=0;j<h.count;j++){
            auto &q=p.people[h.members[j]];
            personal[q.id].spent+=(w.rent+w.tax)/h.count;q.income=0;
        }
    }
    void summarize(Population &p,District &d){
        Stats v;int households=0,workers=0,homes=0;
        for(auto &per:p.people)if(per.id){
            auto &pay=personal[per.id];v.savings+=pay.cash;
            if(per.work){v.pay+=pay.gross;++workers;}
        }
        for(auto &h:p.families)if(h.count){++households;v.family+=budgets[h.id].net;}
        for(auto &entry:estates){
            auto &e=entry.second;auto &a=p.places.at(entry.first);
            v.price+=e.value*a.apartments;homes+=a.apartments;
            int adults=0,jobless=0,grade=0;
            for(auto id:a.families){
                grade+=budgets[id].grade;
                auto &h=p.families[id];for(int i=0;i<h.count;i++){
                    auto &q=p.people[h.members[i]];if(q.eligible()){++adults;jobless+=!q.work;}
                }
            }
            e.grade=grade*25/max(1,int(a.families.size()));e.jobless=jobless*100/max(1,adults);
        }
        for(auto &entry:firms){
            auto &f=entry.second;
            if(p.places.at(entry.first).closed){++v.closed;continue;}
            Money net=f.current.profit();if(!net)net=f.last.profit();
            v.green+=net>0;v.red+=net<0;
        }
        v.pay/=max(1,workers);v.savings/=max(1,p.activeCount);v.price/=max(1,homes);v.family/=max(1,households);stats=v;
        int business=12*(v.green-v.red-v.closed)/max(1,int(firms.size()));
        int power=int(min(12LL,v.savings/2000))-int(min(12LL,v.price/140000));
        p.attractionBias=(mode==Easy?-3:mode==Hard?3:0)+(rates[0]+rates[1]-20)/4-business/5-power/3;
        for(int i=0;i<6;i++){
            int drag=i<3?p.attractionBias*2:rates[i-1]-10-business;
            p.marketBias[i]=clamp(power-drag,-35,22);
        }
        if(!p.activeCount)for(int i=0;i<3;i++)p.marketBias[i]=max(0,p.marketBias[i]);
        p.marketBias[1]=clamp(p.marketBias[1]+(10-rates[Mixed])/2,-35,22);
        if(p.activeCount>=lastPopulation+10){notify(Growth);lastPopulation=p.activeCount;}
        if(p.stats.unemployment()>lastUnemployment+7)notify(Unemployment);
        if(d.pressure[0]<lastDemand-15)notify(Slow);
        lastUnemployment=p.stats.unemployment();lastDemand=d.pressure[0];
        if(layer)paint(p,d);
    }
    void paint(Population &p,District &d){
        previousLayer=layer;
        for(auto &entry:d.lots){
            Key key=entry.first;auto &b=entry.second;
            int value=layer?-2:-1;
            if(layer&&p.places.count(key)){
                auto &a=p.places.at(key);
                if(estates.count(key)){
                    auto &e=estates.at(key);
                    if(layer==1&&!a.families.empty())value=e.grade;
                    if(layer==2)value=int(min(100LL,e.value*50/max(1LL,stats.price)));
                    if(layer==3&&!a.families.empty())value=100-e.jobless;
                }
                if(firms.count(key)){
                    auto &f=firms.at(key);
                    if(layer==4)value=a.closed?0:life::Population::pct(int(a.workers.size())*75/max(1,a.jobs)+(f.current.sales?25:0));
                    if(layer==5)value=a.closed?0:life::Population::pct(50+int((f.current.profit()+f.last.profit())*50/max(1LL,f.current.cost()+f.last.cost())));
                }
            }
            if(b.overlay!=value){b.overlay=value;d.dirty.insert(b.tile());}
        }
    }
    void midnight(Population &p,District &d,traffic::Simulation &sim){
        endDay();tune(sim);
        council.poor=council.recipients=0;council.support=0;
        council.policyCost=council.cost(p.activeCount);
        if(council.policyCost)transfer(cash,external,council.policyCost,PublicCare);
        if(council.on(3))for(auto &a:sim.agents)if(a.family&&a.family<budgets.size()&&a.step==traffic::Parked&&
            a.goal.space>=0&&a.goal.space<int(sim.net.spaces.size())&&sim.net.spaces[a.goal.space].municipal){
            auto &h=budgets[a.family];Money fee=min(max(0LL,h.cash),Money(council.parkingFee));
            transfer(h.cash,cash,fee,Parking,a.family);h.travel+=fee;
        }
        if(life::calendar(day()).day==1){fill_n(base,6,0);baseMinutes=now;}
        for(auto &it:firms)closeFirm(it.first,p,d);
        for(auto &it:estates)appraise(it.first,p,d);
        for(auto &h:p.families)if(h.count)familyDay(h,p,d,sim);
        summarize(p,d);p.lastCensus=-1;
        for(auto &q:personal){q.gross=q.withheld=q.spent=0;}
        for(auto &h:budgets){h.net=h.food=h.goods=h.travel=0;}
        if(developers<5000000&&(p.stats.happy>=50||!p.activeCount))transfer(external,developers,1000000,Capital);
    }
    void tick(Population &p,District &d,traffic::Simulation &sim){
        if(!begun)return;
        now=p.minute;sync(p,d,sim);
        if(now!=lastMinute){
            lastMinute=now;
            if(now/60!=lastHour){
                lastHour=now/60;
                if(!p.hour())midnight(p,d,sim);
                upkeep();if(p.hour())summarize(p,d);
                if(!points.empty()&&points.back().day==day())points.pop_back();
                points.push_back({day(),cash,today.result(),today.taxes(),debt(),stats.pay,today.revenue,today.expense,today.construction()});
            }
            for(Key key:batches[now%60])processFirm(key,p,d);
        }
        for(auto &r:p.receipts)buy(p,d,r);
        p.receipts.clear();
        if(previousLayer!=layer)paint(p,d);
    }
    Money total()const{
        Money t=cash+external+developers+escrow;
        for(auto &i:personal)t+=i.cash;
        for(auto &h:budgets)t+=h.cash;
        for(auto &f:firms)t+=f.second.cash;
        return t;
    }
};
}
