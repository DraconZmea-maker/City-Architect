#pragma once
#include "Landscape.hpp"
namespace ca::metro {
constexpr const char *needs[]={"Питание","Вода","Жильё","Электричество","Санитария","Здоровье","Безопасность","Учёба","Работа","Одежда","Электроника","Мебель","Автомобиль","Автосервис","Топливо","Зарядка","Интернет","Связь","Доставка","Развлечения","Спорт","Отдых","Культура","Общение","Мобильность","Банк","Чистый воздух","Тишина"};
constexpr const char *linkIssues[]={"Есть связь","Авария","Нет электропитания","Нет персонала или финансирования","Нет связи с магистралью","Нет свободной ёмкости","Нет провайдера","Слабый сигнал"};
constexpr const char *issues[]={"Нет электричества","Нет воды","Нет канализации","Грязная вода","Отходы","Пожар","Нужен врач","Преступление","Нет интернета","Нет почты","Нет мест в школе","Нужны работники","Мало покупателей","Нет товара","Задержка поставки","Нет парковки","Шум","Загрязнение","Убытки","Нет дороги","Повреждение","Нет транспорта"};
constexpr const char *charts[]={"Жители","Рождения","Смерти","Миграция","Доходы","Расходы","Казна","Безработица","Зарплата","Жильё","Производство","Импорт","Экспорт","Электричество","Вода","Болезни","Преступность","Пассажиры","Грузы","Почта","Интернет","Вычисления","Загрязнение","Счастье","Выпускники","Цена земли"};
struct Point {int minute;array<long long,26> value;};
struct Message {Id author;Key site;int when,topic,likes=0;string text;vector<pair<Id,string>> replies;bool done=false;};
struct Place {
    int signal=0,students=0,visits=0,load=0,mail=0,speed=0,reach=0,land=0,noise=0,air=0;
    int problem=-1,since=0,score=0,head=0;
    int cover=0;
    int mobile=0,wired=0,warmth=100,connectionIssue=0;
    float heat=0,fuel=0;
    array<int,3> coverage{};
};
struct Letter {
    Key office,from,to;Id sender,recipient;int kind,start,step=0,hold=0;
    float distance=0;Trace route;
};
struct Expansion {
    Transit transit;Landscape land;
    map<Key,Place> sites;
    array<vector<Key>,Groups> byGroup;
    vector<Letter> post;
    deque<Message> feed;
    deque<Point> history,archive;
    int last=-1,graduates=0,missed=0,enrolled=0,delivered=0,tariff=12,netUse=0,operations=0,online=0;
    long long mailTime=0;
    array<int,28> demand{},served{};
    uint64_t generation=~Key(0);
    int layer=0,transparency=78,selected=0;
    bool publish=true;
    int notifications=7,unread=0;
    bool notifies(int topic)const{return publish&&(notifications&(topic>=10?1:topic==3?2:4));}
    void message(Id id,Key key,int time,int topic,string text){
        for(auto &m:feed){
            if(time-m.when>90)break;
            if(m.site==key&&m.topic==topic&&m.text==text&&!m.done)return;
        }
        if(notifies(topic))unread=min(200,unread+1);
        feed.push_front({id,key,time,topic,0,std::move(text),{},false});
        if(feed.size()>200){
            auto it=find_if(feed.rbegin(),feed.rend(),[](const Message &m){return !m.likes;});
            if(it==feed.rend())feed.pop_back();else feed.erase(next(it).base());
        }
    }
    void attach(World w){
        w.e.progress(w.p.activeCount);w.p.expanded=true;
        w.p.ride=[this,w](life::Citizen &p,Key to,life::Activity goal,V eye){return transit.choose(w,p,to,goal,eye);};
        w.p.outing=[this,w](life::Citizen &p,traffic::Simulation &sim,V eye){
            if(p.age<7||!w.p.places.count(p.home))return false;
            int index=0,rank=0;
            for(int j:{9,10,11,12,13,14,15,19,20,21,22,25})if(p.demand[j]>rank){rank=p.demand[j];index=j;}
            if(!rank)return false;
            Key best=0;float score=1e8f;
            for(int g:{Retail,Auto,Leisure,Sport,Culture})for(Key k:byGroup[g]){
                int t=project(w,k);if(t<0||!usable(w,k)||sites[k].visits>=list[t].capacity)continue;
                int need=purpose(t);if(need<0||!p.demand[need])continue;
                if(list[t].good>=0&&(!w.e.firms.count(k)||w.e.firms.at(k).goods.available(list[t].good)<=0))continue;
                float r=flat(gate(w,p.home)-gate(w,k))+(index==need?0:1500)-p.demand[need]*4;
                if(r<score){score=r;best=k;}
            }
            return best&&w.p.start(p,best,life::Visit,sim,eye);
        };
    }
    static int purpose(int t){
        if(t==Apparel)return 9;
        if(t==Gadgets)return 10;
        if(t==Interior)return 11;
        if(t>=Budget&&t<=Used)return 12;
        if(t==Workshop||t==Tires||t==Spares)return 13;
        if(t==Petrol)return 14;
        if(t==Charger)return 15;
        if(t==Arcade||t==Mall)return 19;
        if(t>=Gym&&t<=Stadium)return 20;
        if(t==Square||t==Park)return 21;
        if(t>=Cinema&&t<=Library)return 22;
        if(t==Bank)return 25;
        if(t==Pharmacy)return 5;
        return -1;
    }
    void visit(World w,life::Citizen &p){
        if(p.moving||p.doing!=life::Visit||p.inTransit||p.family>=w.e.budgets.size())return;
        Key k=p.where;int t=project(w,k),n=purpose(t);
        if(n<0||!usable(w,k)||!w.e.firms.count(k)||!p.demand[n]||sites[k].visits>=list[t].capacity)return;
        auto &f=w.e.firms.at(k);auto &h=w.e.budgets[p.family];int good=list[t].good;
        auto &family=w.p.families[p.family];
        int price=good>=0?f.goods.price(good,10)+20:t==Park||t==Square?0:28;
        int spot=-1;
        if(n==12){
            if(p.age<18||family.cars)return;
            price=max(price,t==Premium?24000:t==Used?5200:t==Electric?16400:t==Standard?12500:9600);
            for(size_t i=0;i<w.sim.net.spaces.size();i++){
                auto &q=w.sim.net.spaces[i];
                if(!q.owner&&!q.dock&&flat(q.p-gate(w,k))<48&&!w.sim.occupied(q.p,3)){spot=int(i);break;}
            }
            if(spot<0)return;
        }
        if(price>h.cash||(good>=0&&!f.goods.consume(good,1)))return;
        if(n==12){
            auto &q=w.sim.net.spaces[spot];traffic::Agent v;
            v.id=++w.sim.serial;v.kind=t==Premium?traffic::SUV:traffic::Sedan;v.family=family.id;v.person=p.id;
            v.step=traffic::Parked;v.p=q.p;v.heading=q.axis;v.goal=q.entry;v.goal.space=spot;v.route={q.entry.track};
            w.sim.agents.push_back(v);q.owner=v.id;family.cars++;family.electric=t==Electric;family.condition=t==Used?65:100;
        }
        if(n==14||n==15)family.fuel=100;
        if(n==13)family.condition=100;
        w.e.transfer(h.cash,f.cash,price,money::Sale,k);h.goods+=price;f.current.sales+=price;
        w.e.taxDue(f.cash,money::Commerce,price,k,f.current.tax);
        p.demand[n]=0;p.doing=life::Rest;p.needs[life::Leisure]=100;++sites[k].visits;
    }
    int effect(World w,Key k){
        if(!usable(w,k))return 0;
        int t=project(w,k);if(t<0)return 0;
        auto &v=list[t];auto &a=w.p.places.at(k);auto &b=w.d.lots.at(k);
        int staff=v.jobs?min(100,int(180*a.workers.size())/v.jobs):100;
        return min(100,int(staff*w.e.efficiency(v.budget())*b.meter.reliability));
    }
    void facilities(World w){
        transit.taxis.clear();
        for(auto &group:byGroup)group.clear();
        for(auto it=sites.begin();it!=sites.end();)if(!w.p.places.count(it->first))it=sites.erase(it);else ++it;
        for(auto &it:w.p.places){
            Key k=it.first;int t=project(w,k);
            if(!sites.count(k)&&t>=0)message(0,k,w.now(),1,string("Открытие · ")+list[t].name);
            if(t>=0&&list[t].group==Taxi&&depot(t))transit.taxis.push_back(k);
            sites.try_emplace(k);
            if(t>=0)byGroup[list[t].group].push_back(k);
        }
        w.e.council.index(w.d);generation=w.d.generation;
    }
#include "Supply.inc"
    void supply(World w){
        for(int g=0;g<Groups;g++)for(Key k:byGroup[g]){
            int t=project(w,k);auto &v=list[t];auto &m=sites[k];w.d.lots.at(k).meter.visitors=m.visits+m.students;m.visits=0;
            if(v.city()){
                long long cost=w.e.quote(w.d.lots.at(k)).upkeep;
                w.e.transfer(w.e.cash,w.e.external,(cost+w.now()/60%720)/720,money::PublicCare,k);
            }
            if(!w.e.firms.count(k))continue;
            auto &f=w.e.firms.at(k);auto &stock=f.goods;
            int good=g==Compute?trade::Electronics:v.good;
            if(good>=0&&stock.available(good)+stock.incoming[good]<3&&!w.market.busy.count(k)&&w.market.docks.count(k)){
                int n=good>=trade::MotorCar?2:6;
                if(v.city()&&f.cash<2000&&w.e.afford(2000))w.e.transfer(w.e.cash,f.cash,2000,money::PublicCare,k);
                w.market.request(k,good,n,w.e,w.p,w.sim);
            }
            if(g==Compute){
                m.load=0;
                if(stock.available(good)<1)continue;
                int skills=0;
                for(auto id:w.p.places.at(k).workers)skills+=w.p.people[id].education>=3;
                m.load=min(v.capacity,skills*45)*effect(w,k)/100*m.signal/100;
                m.load=min(m.load,int(v.capacity*w.d.lots.at(k).condition/100));
                if(m.load&&w.now()%1440==0)stock.consume(good,1);
                long long sales=m.load*3;
                operations+=m.load;w.e.transfer(w.e.external,f.cash,sales,money::Export,k);
                f.current.sales+=sales;w.e.taxDue(f.cash,money::Offices,sales,k,f.current.tax);
            }
        }
    }
    void schools(World w){
        enrolled=missed=0;
        for(Key k:byGroup[School])sites[k].students=0;
        for(auto &p:w.p.people)if(p.id){
            p.schoolKey=0;
            if(p.age>30||!w.p.places.count(p.home)||p.caseID||byGroup[School].empty()){
                if(p.age<18)++missed;
                continue;
            }
            float best=1e9;Key choice=0;
            int stage=p.age<3?0:p.age<6?1:p.age<11||!p.education?2:p.age<16||p.education<2?3:p.education<3?4:p.education<5?5:6;
            if(p.education>=6||(stage>4&&p.age>=23&&p.work))continue;
            for(auto k:byGroup[School]){
                int t=project(w,k);int grade=t<=Primary?t:t<=Gymnasium?3:t<=Technical?4:t==Research?6:5;
                if(grade!=stage||sites[k].students>=list[t].capacity*effect(w,k)/100)continue;
                float d=w.p.routes.best(w.sim.net,w.p.places.at(p.home),w.p.places.at(k),true).seconds;
                if(d<best){best=d;choice=k;}
            }
            if(choice){p.schoolKey=choice;++sites[choice].students;++enrolled;}else if(p.age<18)++missed;
        }
    }
    void lessons(World w){
        if(w.p.hour()<480||w.p.hour()>855||w.p.day()%7>=5)return;
        for(auto &p:w.p.people)if(p.id&&p.schoolKey&&p.where==p.schoolKey&&!p.moving&&!p.caseID){
            int t=project(w,p.schoolKey);if(t<Primary||t>Research)continue;
            p.study+=effect(w,p.schoolKey)*(60+sites[p.schoolKey].signal*40/100)/100;
            int grade=t==Primary?1:t<=Gymnasium?2:t<=Technical?3:t==University?4:t==Research?6:5;
            if(p.study>=3000&&p.education<grade){
                ++p.education;p.study=0;p.specialty=t;++graduates;
                message(p.id,p.schoolKey,w.now(),2,string("Завершена ступень обучения · ")+life::school[p.education]);
                p.schoolKey=0;
            }
        }
    }
    void mail(World w,const Surface &s){
        for(auto it=post.begin();it!=post.end();){
            auto &a=*it;
            if(!w.p.alive(a.recipient)||!w.p.places.count(a.to)||!w.p.places.count(a.office)){it=post.erase(it);continue;}
            if(!usable(w,a.office)){++it;continue;}
            if(a.hold>0){--a.hold;++it;continue;}
            a.distance+=5;
            if(a.distance<a.route.length()){++it;continue;}
            if(a.step==2){
                auto &h=w.e.budgets[w.p.people[a.recipient].family];
                auto price=min(h.cash,3LL+2*a.kind);
                w.e.transfer(h.cash,w.e.cash,price,money::Sale,a.office);h.goods+=price;
                ++delivered;mailTime+=w.now()-a.start;sites[a.to].mail=w.now();it=post.erase(it);continue;
            }
            if(a.step==3){it=post.erase(it);continue;}
            Trace r=a.step==0?street(w,s,a.from,a.office):street(w,s,a.office,a.to);
            if(r.length()<1){++it;continue;}
            a.route=std::move(r);a.hold=a.step==0?4:14;a.distance=0;++a.step;++it;
        }
        if(w.now()%30||w.p.people.size()<3||!w.e.fund[18])return;
        unordered_set<Key> busy;
        for(auto &a:post)busy.insert(a.office);
        for(Key k:byGroup[Post]){
            int t=project(w,k);if(t==Mailbox||t==Locker||busy.count(k)||!effect(w,k))continue;
            Id from=1+scramble(uint32_t(k)+w.now())%(w.p.people.size()-1);
            Id to=1+scramble(from+w.now())%(w.p.people.size()-1);
            if(!w.p.alive(from)||!w.p.alive(to))continue;
            Key a=w.p.people[from].home,b=w.p.people[to].home;
            if(a==b||!w.p.places.count(a)||!w.p.places.count(b))continue;
            Trace r=street(w,s,k,a);
            if(r.length()<1||!street(w,s,a,k).length()||!street(w,s,k,b).length())continue;
            Letter item{k,a,b,from,to,int(from%(sites[b].signal?5:4)),w.now(),0,0,0,std::move(r)};
            post.push_back(std::move(item));w.e.transfer(w.e.cash,w.e.external,6,money::Operation,k);
        }
    }
    void assess(World w,utility::System &u,civic::Dispatch &d){
        demand.fill(0);served.fill(0);
        map<Key,int> incidents;
        for(auto &it:d.calls){
            auto &c=it.second;
            if(c.type==civic::Crime)incidents[c.site]=7;
            if(c.type==civic::Sickness||c.type==civic::Injury)incidents[c.site]=6;
            if(c.fire>0)incidents[c.site]=5;
        }
        for(auto &item:sites){
            Key k=item.first;auto &m=item.second;
            auto &b=w.d.lots.at(k);auto &a=w.p.places.at(k);auto &meter=b.meter;
            int i=utility::cell(b.center);m.noise=min(100,land.noiseMap[i]);m.air=int(100*u.terrain[i].air);
            m.reach=0;m.cover=0;m.head=m.score=0;
            if(w.e.council.on(15,k)&&(w.p.hour()<420||w.p.hour()>1320))m.noise/=2;
            int quality=min(14,land.foliage[i]/(w.e.council.on(20,k)?1:2))*w.e.fund[12]/100;
            for(auto &it:transit.lines)if(!it.second.order&&transit.active(it.second,w))for(auto stop:it.second.stops)
                if(stop!=it.second.stops.front()&&flat(gate(w,stop)-b.center)<170){
                    auto walk=w.p.routes.best(w.sim.net,a,w.p.places.at(stop),true);
                    if(k==stop||walk)m.reach=max(m.reach,k==stop?100:max(1,100-int(walk.seconds/2)));
                }
            for(int g:{Leisure,School,Sport,Culture,Post})for(auto dest:byGroup[g]){
                if(!effect(w,dest)||flat(gate(w,dest)-b.center)>350)continue;
                if(k!=dest&&!w.p.routes.best(w.sim.net,a,w.p.places.at(dest),true))continue;
                m.cover|=1<<g;quality+=4;break;
            }
            b.amenity=clamp(quality+m.reach/12+m.signal/15-m.noise/4-m.air/3-d.land[k].crime/5,-40,32);
            m.land=max(1,100+2*b.amenity+w.d.pressure[city::market(b.use)]/4-a.utilityStress-a.sanitation);
            int issue=incidents.count(k)?incidents[k]:meter.fault?meter.fault-1:a.edge<0?19:meter.ratio(0)<.7f?0:meter.ratio(1)<.7f?1:meter.ratio(2)<.7f?2:
                meter.quality<.8f?3:d.land[k].waste>24?4:d.land[k].damage>20?20:m.air>55?17:m.noise>60?16:
                a.jobs&&a.workers.empty()&&!generationOf(b.design.project)?11:a.occupied&&!m.signal?8:a.occupied&&!(m.cover&(1<<Post))?9:-1;
            if(issue<0&&w.e.firms.count(k)){
                auto &f=w.e.firms.at(k);
                if(f.cash<0)issue=18;
                else if(f.goods.state==trade::NoInput)issue=13;
                else if(f.goods.state==trade::NoRoad)issue=14;
                else if(b.shop()&&!f.last.sales&&w.p.day()>1)issue=12;
            }
            if(issue!=m.problem){
                if(m.problem>=0&&m.problem<4&&issue!=m.problem&&meter.ratio(0)>.99f&&meter.ratio(1)>.99f&&meter.ratio(2)>.99f&&meter.quality>.88f)
                    message(0,k,w.now(),1,"ЖКХ · снабжение восстановлено");
                m.problem=issue;m.since=w.now();}
        }
        bool posted=false;
        for(auto &p:w.p.people)if(p.id&&sites.count(p.home)){
            auto &m=sites.at(p.home);auto &a=w.p.places.at(p.home);auto &h=w.p.families[p.family];
            auto &meter=w.d.lots.at(p.home).meter;
            bool child=p.age<18,car=h.cars&&p.age>=18;
            auto &n=p.demand;
            n[0]=100-p.needs[life::Food];n[1]=100-int(100*meter.ratio(1)*meter.quality);n[2]=h.stress>0?min(100,h.stress):0;
            n[3]=100-int(100*meter.ratio(0));n[4]=min(100,int(100*(1-meter.ratio(2)))+a.sanitation);
            n[5]=100-p.health;n[6]=min(100,5*d.land[p.home].crime);
            n[7]=child&&!p.schoolKey?90:0;n[8]=p.eligible()&&!p.work&&!p.schoolKey?96:0;
            if(n[7]&&m.problem<0){m.problem=10;m.since=w.now();}
            for(int j:{9,10,11,19,20,21,22,23,25}){
                if((j==25||j==11)&&child){n[j]=0;continue;}
                n[j]=min(100,int(n[j])+1+int(scramble(p.id*37+j)%4)+(j==20&&child?2:0));
            }
            n[12]=!child&&!car&&p.work&&!m.reach?65:0;n[13]=car?100-h.condition:0;
            n[14]=car&&!h.electric?100-h.fuel:0;n[15]=car&&h.electric?100-h.fuel:0;
            if(w.e.council.on(7,p.home)&&p.work&&sites.count(p.work)&&flat(gate(w,p.home)-gate(w,p.work))<800)n[12]=0;
            n[16]=100-m.signal;n[17]=max(0,100-2*m.signal);n[18]=m.mail&&w.now()-m.mail<1440?0:m.cover&(1<<Post)?24:75;
            if(p.doing==life::Visit||h.count>1)n[23]/=2;
            n[24]=max(0,100-p.needs[life::Access]-m.reach/2);n[26]=m.air;n[27]=m.noise;
            int stress=0;
            for(int j=0;j<28;j++){
                if((j==7&&!child)||(j==8&&!p.eligible())||(j>=13&&j<=15&&!car)||(j==14&&h.electric)||(j==15&&!h.electric))continue;
                demand[j]++;served[j]+=n[j]<50;stress+=n[j];
            }
            if(m.warmth<30&&temperature<5&&w.now()%360==0&&p.health>5)--p.health;
            p.comfort=clamp(9-(100-m.warmth)/8-stress/65+w.d.lots.at(p.home).amenity/4,-38,15);
            if(!posted&&p.age>=14&&meter.fault&&w.now()%120==0){
                message(p.id,p.home,w.now(),4,meter.fault==1?"В доме авария электросети.":meter.fault==2?"У дома течёт водопровод.":"У нас засор канализации.");
                posted=true;
            }
            if(u.tariffs[0][0]>8&&meter.got[0]>0){
                p.comfort=max(-38,p.comfort-3);
                if(!posted&&p.age>=18&&w.now()%360==0){
                    message(p.id,p.home,w.now(),4,"Электричество уже по "+to_string(u.tariffs[0][0])+" ₽ за кВт·ч. Дорого!");
                    posted=true;
                }
            }
            m.score+=p.happy;m.head++;
            if(!posted&&p.age>=14&&w.now()%120==0&&(m.problem>=0||p.happy>=85||w.e.rates[0]>18)){
                int topic=m.problem>=0?10+m.problem:p.happy>=85?3:4;
                string msg=m.problem>=0?string("У нашего дома проблема · ")+issues[m.problem]:
                    topic==3?"Мне нравится жить в этом квартале.":string("Подоходный налог уже ")+to_string(w.e.rates[0])+"%.";
                message(p.id,p.home,w.now(),topic,msg);posted=true;
            }
        }
        if(posted){
            auto &thread=feed.front();
            if(thread.topic>=10&&w.p.places.count(thread.site)){
                for(auto family:w.p.places.at(thread.site).families){
                    auto &h=w.p.families[family];if(!h.count)continue;Id id=h.members[0];
                    if(id!=thread.author&&w.p.alive(id)&&w.p.people[id].age>=14){
                        thread.replies.emplace_back(id,"Я тоже живу здесь. Прошу проверить наш дом.");break;
                    }
                }
            }
        }
        Key thanks=0;Id resident=0;int fixed=-1;
        for(auto &m:feed)if(m.topic>=10){
            auto it=sites.find(m.site);
            bool solved=it==sites.end()||(m.topic==18?it->second.signal>0:it->second.problem!=m.topic-10);
            if(solved&&!m.done&&it!=sites.end())m.replies.emplace_back(0,"Служба города проверила объект. Обращение закрыто.");
            if(solved&&!m.done&&it!=sites.end()&&w.p.alive(m.author)){
                thanks=m.site;resident=m.author;fixed=m.topic-10;
            }
            m.done=solved;
        }
        if(thanks)message(resident,thanks,w.now(),3,fixed==8?"Интернет снова работает!":fixed==5?"Спасибо пожарным за помощь!":
            fixed==0?"У нас снова есть свет.":fixed==1?"Наконец-то дали воду!":string("Вопрос решён · ")+issues[fixed]);
    }
    void record(World w,utility::System &u,civic::Dispatch &d){
        long long passengers=0,loads=0,moneyIn=0,moneyOut=0;
        for(auto &it:transit.lines){passengers+=it.second.riders;loads+=it.second.freight;}
        for(int i:w.market.totals.imports)moneyIn+=i;
        for(int i:w.market.totals.exports)moneyOut+=i;
        long long air=0,landValue=0;
        for(auto &m:sites){air+=m.second.air;landValue+=m.second.land;}
        int n=max(1,int(sites.size()));
        history.push_back({w.now(),{w.p.activeCount,w.p.births,w.p.deaths,w.p.arrived-w.p.departed,w.e.today.revenue,w.e.today.expense,
            w.e.cash,w.p.stats.unemployment(),w.e.stats.pay,w.e.stats.price,w.market.totals.madeCount,moneyIn,moneyOut,
            int(u.stats.served[0]),int(u.stats.served[1]),d.stats[civic::Sickness].posted,d.stats[civic::Crime].posted,
            passengers,loads+w.market.totals.delivered,delivered,netUse,operations,air/n,w.p.stats.happy,graduates,landValue/n}});
        if(history.size()>744){if(history.front().minute%1440==0)archive.push_back(history.front());history.pop_front();}
        if(archive.size()>730)archive.pop_front();
    }
    void tick(World w,const Surface &s,utility::System &u,civic::Dispatch &d,V eye){
        if(!w.e.expanded)attach(w);
        if(last==w.now())return;
        bool first=last<0;last=w.now();
        int old=w.e.level;w.e.progress(w.p.activeCount);
        if(old<w.e.level)message(0,0,last,1,string("Новый уровень · ")+ranks[w.e.level-1]);
        bool changed=generation!=w.d.generation||first;
        if(changed)facilities(w);
        // Incident transitions can occur between the hourly needs assessments.
        for(auto &it:d.calls){
            auto &c=it.second;
            if(!c.site||!sites.count(c.site))continue;
            auto &site=sites.at(c.site);
            if(c.fire>0){site.problem=5;site.since=c.time;}
            else if(c.out>=0&&site.problem==5)site.problem=-1;
        }
        for(auto &c:d.journal){
            if(c.end!=last)break;
            if(c.out>=0&&sites.count(c.site)&&sites.at(c.site).problem==5)sites.at(c.site).problem=-1;
            if(c.state==civic::Closed&&c.out>=0)message(0,c.site,last,3,"Пожарная охрана · пожар потушен за "+to_string(c.out-c.time)+" мин. с момента вызова.");
        }
        if(!d.calls.empty()){
            auto &c=d.calls.rbegin()->second;
            if(c.time==last&&(c.type==civic::HouseFire||c.type==civic::FactoryFire||c.type==civic::Crime||c.type==civic::Crash))
                message(0,c.site,last,5,string(c.type==civic::HouseFire||c.type==civic::FactoryFire?"Пожарная охрана · ":"Полиция · ")+c.name());
        }
        if(changed||last%60==0){
            land.geology(w,s);schools(w);
        }
        if(changed||last%5==0)digital(w);
        if(last%60==0){
            land.environment(w,u);supply(w);heating(w);lessons(w);assess(w,u,d);record(w,u,d);
        }
        for(Id i=1+last%12;i<w.p.people.size();i+=12)if(w.p.alive(i))visit(w,w.p.people[i]);
        transit.tick(w,s,eye);mail(w,s);
        if(transit.announced<transit.nextLine){
            for(auto &it:transit.lines)if(!it.second.order&&it.first>=transit.announced)
                message(0,it.second.stops.front(),last,1,"Открыта линия · "+it.second.name);
            transit.announced=transit.nextLine;
        }
        if(last%60==0)for(auto &entry:transit.riders){
            auto &r=entry.second;if(r.vehicle||r.legs.empty()||!w.p.alive(entry.first))continue;
            auto &line=transit.lines.at(r.legs.front().first);
            if(transit.waiting[r.stop]>line.capacity()||last-r.since>line.interval*2+10){
                message(entry.first,r.stop,last,4,transit.waiting[r.stop]>line.capacity()?
                    "Очередь уже больше вместимости машины · "+line.name:"Всё ещё жду маршрут · "+line.name);
                break;
            }
        }
    }
};
}
