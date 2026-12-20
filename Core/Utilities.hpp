#pragma once
#include "UtilityNetwork.hpp"
#include <sstream>
#include <iomanip>
namespace ca::utility {
struct Cell {
    float air=0,soil=0,river=0,ground=0,aquifer=0,maxVolume=0;
};
inline int cell(V v){return clamp(int((v.z+2048)/128),0,31)*32+clamp(int((v.x+2048)/128),0,31);}
struct Record {
    int minute=0;
    float nominal=0,available=0,generation=0,bought=0,sold=0,demand[3]{},served[3]{},
          pumped=0,stored=0,quality=0,treated=0,dumped=0,spill=0,sludge=0;
    int outages[3]{};
    Money income=0,cost=0;
};
struct System {
    static constexpr float hours=.25f;
    Network net;
    vector<Run> runs;
    array<Cell,1024> terrain{};
    vector<Key> clients,plants,alerts;
    deque<Record> history;
    Record stats;
    int tariffs[4][3]={{3,12,8},{5,18,14},{4,15,12},{5,18,12}};
    int subsidy[3]{},priority[8]={8,7,6,5,4,3,2,1};
    bool buy=true,sell=false,localFirst=true;
    int importLimit=2400,exportLimit=1200;
    int layer=0,tool=-1,depth=0,selection=-1;
    optional<V> start,end;
    bool changed=true;
    uint64_t generation=~Key(0),topology=~Key(0);
    int last=-1,painted=-1;
    float maintenance=0,importFraction=0,exportFraction=0;
    System(){
        for(int i=0;i<1024;i++){
            int density=int(scramble(i+23013)%100);
            terrain[i].maxVolume=terrain[i].aquifer=density<16?0:float(1400+40*density);
        }
    }
    const char *validateRun(const Run &r,const District &d,const road::Graph &g)const{
        if(r.length()<2||r.length()>1600)return "Длина от 2 до 1600 м";
        for(auto &v:runs)if(lines[r.type].channel==lines[v.type].channel&&
            ((road::len(v.a-r.a)<1&&road::len(v.b-r.b)<1)||(road::len(v.a-r.b)<1&&road::len(v.b-r.a)<1)))return "Линия уже существует";
        if(lines[r.type].depth>0){
            float burial=lines[r.type].depth+4*r.depth;
            for(auto &item:d.lots){
                auto &b=item.second;if(b.design.parking!=3||burial>6)continue;
                if(road::flat(b.center-r.a-(r.b-r.a)*road::fraction(b.center,r.a,r.b))<16)return "Подземная парковка · измените глубину";
            }
            for(auto &e:g.edges)for(V v:e.path){
                V point=r.a+(r.b-r.a)*road::fraction(v,r.a,r.b);
                if(road::flat(point-v)<e.frontage()&&v.y<point.y-3&&fabsf(point.y-burial-v.y)<2.5f)return "Тоннель · измените глубину";
            }
        }
        return nullptr;
    }
    bool install(Run r,const District &d,const road::Graph &g,Economy &e){
        if(validateRun(r,d,g)||!e.spend(r.quote(e),money::Networks))return false;
        runs.push_back(r);changed=true;return true;
    }
    void resetTool(){start.reset();end.reset();selection=-1;}
    void sync(const road::Graph &g,District &d,uint64_t version){
        if(!changed&&generation==d.generation&&version==topology)return;
        net.build(g,d,runs);generation=d.generation;topology=version;changed=false;painted=-1;
        clients.clear();plants.clear();alerts.clear();
        for(auto &it:net.ports){
            clients.push_back(it.first);
            if(d.lots.at(it.first).design.plant>=0)plants.push_back(it.first);
        }
        sort(clients.begin(),clients.end());sort(plants.begin(),plants.end());
    }
    static int tier(const Site &s){
        int t=s.design.plant;
        if(s.design.civic>=0)return 0;
        if(t>=0)return group(t);
        return s.municipal&&!s.units(true)?3:s.units(true)?4:s.shop()?5:s.industrial()?6:7;
    }
    static float staffing(const Site &s,int workers,const Economy &e){
        int t=s.design.plant;
        auto &m=s.meter;
        if(!m.enabled||!s.roadUID)return 0;
        float funded=e.fund[2+group(t)]*m.funding*.0001f;
        float staff=min(1.f,.50f+.50f*workers/catalog[t].jobs);
        if(t<=Nuclear&&!workers)staff=0;
        return min(m.limit*.01f,staff*funded)*min(1.f,m.wear/78);
    }
    static float age(float health,float load,float fund,float years){
        return clamp(health+.008f*fund-.004f-.004f*load-.008f*(load>.98f)-min(.004f,.0002f*years),10.f,100.f);
    }
    static float fuelValue(int type){return type==Nuclear?48000.f:type>=Intake?150.f:680.f;}
    // One ledger transfer for the net consumer bill. A separate, funded
    // rebate returns the subsidy to the customer in the same interval.
    void charge(Site &s,life::Address &a,Economy &e){
        auto &m=s.meter;int group=s.units(true)?0:s.industrial()?2:s.office()?3:1;
        for(int c=0;c<3;c++){
            float price=m.got[c]*hours*tariffs[group][c]+m.arrears[c];
            Money total=Money(price);m.arrears[c]=price-total;m.bill[c]=0;
            auto pay=[&](Money &account,Money share,Money &cost){
                Money billed=min(max(0LL,account),share);
                Money relief=(group==0||group==2)?billed*subsidy[c]/100:0;
                e.transfer(account,e.cash,billed,money::Reason(money::PowerBill+c),s.key);
                e.transfer(e.cash,account,relief,money::Discount,s.key);
                cost+=billed-relief;m.bill[c]+=billed-relief;stats.income+=billed;stats.cost+=relief;
            };
            if(!group){
                size_t left=a.families.size();
                for(auto id:a.families){
                    auto &h=e.budgets[id];Money share=total/Money(left--);total-=share;
                    pay(h.cash,share,h.goods);
                }
            }else if(e.firms.count(s.key)){
                auto &f=e.firms.at(s.key);
                if(s.design.civic>=0||metro::publicSite(s.design.project)){
                    if(e.afford(total))e.transfer(e.cash,f.cash,total,money::PublicCare,s.key);
                    group=1;
                }
                pay(f.cash,total,f.current.care);
            }
        }
    }
    void tick(road::Graph &g,Economy &e,Population &p,District &d,traffic::Simulation &sim,trade::Industry &market){
        if(!e.begun)return;
        sync(g,d,sim.topology);
        if(last==p.minute/15)return;
        last=p.minute/15;stats={};stats.minute=p.minute;alerts.clear();net.reset();
        for(auto &v:terrain){
            v.air*=.96f;v.soil*=.999f;v.river*=.984f;
            v.ground=clamp(.992f*v.ground+.006f*v.soil,0.f,1.f);
            v.aquifer=min(v.maxVolume,v.aquifer+v.maxVolume*.00125f);
        }
        unordered_map<Key,float> capacity;
        for(Key k:clients){
            auto &s=d.lots.at(k);auto &m=s.meter;auto &a=p.places.at(k);int t=s.design.plant;
            int workers=int(a.workers.size());float level=1+.1f*(s.level-1);
            float waterBefore=m.age?m.ratio(1):0;
            m.rate=0;fill_n(m.got,3,0);
            m.need[0]=level*(1+a.occupied*.48f+workers*(s.industrial()?3.1f:1.35f));
            m.need[1]=level*(a.occupied*.009f+workers*.012f+.02f);
            if(t<0){
                if(s.design.project>=0){
                    auto &v=metro::list[s.design.project];float load=v.group==metro::Compute?float(v.capacity):v.capacity*.04f;
                    m.need[0]+=load;m.need[1]+=load*.009f;
                }
                if(s.design.civic>=0){
                    auto &v=civic::catalog[s.design.civic];
                    m.need[0]+=v.jobs*.9f+v.fleet*2;m.need[1]+=v.jobs*.018f;
                }
                int r=s.production.recipe;
                if(r>=0&&r<trade::stores){
                    auto &recipe=trade::recipes[r];float activity=market.operating.count(k)?1.f:.12f;
                    m.need[0]+=recipe.power*activity;m.need[1]+=recipe.water*activity;
                    if(market.operating.count(k)){
                        auto &env=terrain[cell(s.center)];
                        env.air=min(1.f,env.air+.004f*recipe.pollution);
                        env.soil=min(1.f,env.soil+.0006f*recipe.pollution);
                    }
                }
                continue;
            }
            auto &spec=catalog[t];float scale=staffing(s,workers,e);
            ++m.age;
            m.need[0]=spec.power*scale;m.need[1]=spec.water*scale;
            maintenance+=e.quote(s).upkeep*m.funding*.01f/2880;
            if(spec.input>=0){
                auto &firm=e.firms.at(k);auto &stock=firm.goods;
                if(scale>0&&stock.available(spec.input)+stock.incoming[spec.input]<12&&!market.busy.count(k)&&market.docks.count(k)){
                    Money funds=max(0LL,trade::base(spec.input)*38LL+1200-firm.cash);
                    if(e.afford(funds)){
                        e.transfer(e.cash,firm.cash,funds,money::Reserve,k);stats.cost+=funds;
                        market.request(k,spec.input,16,e,p,sim);
                    }
                }
                scale=min(scale,(stock.available(spec.input)*fuelValue(t)+m.stock)/(spec.cap*hours));
            }
            if(t<Transformer){
                stats.nominal+=spec.cap;
                if(spec.water)scale*=waterBefore;
                if(t==Solar)scale*=(p.expanded?.15f+.85f*s.areaYield:1.f)*max(0.f,sinf((p.minute%1440-360)*pi/720));
                if(t==Wind)scale*=clamp(road::flat(metro::wind(s.center,p.minute))/11.f,.12f,1.f);
                stats.available+=spec.cap*scale;
                auto &pt=net.ports.at(k);int entry=pt.point[3]>=0?pt.point[3]:pt.point[0];
                if(scale>0)net.feed({k,entry,spec.cap*scale});
            }
            capacity[k]=spec.cap*scale;
        }
        for(auto &arc:net.arcs){
            if(arc.station)arc.cap=capacity[arc.station];
            else if(arc.street>=0)arc.cap=lines[arc.channel==0?Cable:arc.channel==1?Pipe:Sewer].cap*g.edges[arc.street].utilityWear[arc.channel]*.01f;
            else if(arc.run>=0)arc.cap=lines[runs[arc.run].type].cap*runs[arc.run].condition*.01f;
        }
        // Local generation, then external purchases. Import and export are
        // mutually exclusive per interval, including on separate islands.
        stable_sort(clients.begin(),clients.end(),[&](Key a,Key b){return priority[tier(d.lots.at(a))]>priority[tier(d.lots.at(b))];});
        float unused=1;
        auto exportSurplus=[&](){
            if(!sell)return;
            for(int n:net.borders){
                float want=min(8000.f,exportLimit-stats.sold);
                stats.sold+=net.draw(n,want,d,unused,false,true);
            }
        };
        if(!localFirst)exportSurplus();
        for(Key k:clients){
            auto &m=d.lots.at(k).meter;
            m.got[0]=net.draw(net.ports.at(k).point[0],m.need[0],d,unused);
        }
        if(buy&&!stats.sold){
            float budget=e.unlimited()?float(importLimit):clamp(float(e.cash)/(5*hours),0.f,float(importLimit));
            for(int n:net.borders){
                if(budget<=0)break;
                int id=net.feed({0,n,min(8000.f,budget),1,0,true});
                for(Key k:clients){
                    auto &m=d.lots.at(k).meter;
                    m.got[0]+=net.draw(net.ports.at(k).point[0],m.need[0]-m.got[0],d,unused);
                }
                float used=net.sources[id].used;stats.bought+=used;budget-=used;
            }
        }
        if(localFirst&&!stats.bought)exportSurplus();
        importFraction+=stats.bought*hours*5;exportFraction+=stats.sold*hours*1.25f;
        e.transfer(e.cash,e.external,Money(importFraction),money::GridBuy);
        e.transfer(e.external,e.cash,Money(exportFraction),money::GridSell);
        stats.cost+=Money(importFraction);stats.income+=Money(exportFraction);
        importFraction-=floorf(importFraction);exportFraction-=floorf(exportFraction);
        for(auto &src:net.sources)if(src.site){
            auto &s=d.lots.at(src.site);s.meter.rate=src.used;stats.generation+=src.used;
            auto &env=terrain[cell(s.center)];auto &spec=catalog[s.design.plant];
            env.air=min(1.f,env.air+.005f*spec.dirty*src.used/spec.cap);
        }
        water(d,e,p,capacity);
        close(g,d,p,e,capacity);
    }
    void water(District &d,Economy &e,Population &p,unordered_map<Key,float> &capacity){
        // Water flows to users, then to storage. Tanks can only discharge
        // stocks recorded before this interval, never their own refill.
        size_t first=net.sources.size();
        for(Key k:plants){
            auto &b=d.lots.at(k);auto &m=b.meter;int t=b.design.plant;
            if(t<Intake)continue;
            float cap=capacity[k]*=m.ratio(0);
            m.reliability=cap/catalog[t].cap;
            if(cap<=0)continue;
            int n=net.ports.at(k).point[group(t)];
            if(t==Pump||t==Lift||t==Filter){
                // Attach auxiliary equipment to the service lateral's main junction.
                int j=n;
                for(int i:net.nodes[n].arcs)if(net.arcs[i].run<0){j=net.arcs[i].b;break;}
                if(t==Filter)net.nodes[j].filter=k;
                else net.nodes[j].boost=k;
            }else if(t==Intake||t==Well||t==WaterWorks){
                auto &v=terrain[cell(b.center)];
                if(t==Well)cap=min(cap,v.aquifer/hours);
                net.feed({k,n,cap,1-(t==Well?v.ground:v.river)*(t==WaterWorks?.35f:1.f)});
            }
        }
        auto supply=[&](Key k){
            auto &m=d.lots.at(k).meter;
            float quality=1;
            float n=net.draw(net.ports.at(k).point[1],m.need[1]-m.got[1],d,quality);
            m.quality=m.got[1]+n>0?(m.got[1]*m.quality+n*quality)/(m.got[1]+n):1;
            m.got[1]+=n;
        };
        for(Key k:clients)supply(k);
        bool hasStorage=false;
        for(Key k:plants){
            auto &b=d.lots.at(k);auto &m=b.meter;int t=b.design.plant;
            if(t!=Tower&&t!=Tank)continue;
            float amount=min(capacity[k],(m.stored-.05f*catalog[t].storage)/hours);
            if(amount>0){net.feed({k,net.ports.at(k).point[1],amount,m.storedQuality,0,false,true});hasStorage=true;}
        }
        if(hasStorage)for(Key k:clients)supply(k);
        for(Key k:plants){
            auto &b=d.lots.at(k);auto &m=b.meter;int t=b.design.plant;
            if(t!=Tower&&t!=Tank)continue;
            int n=net.ports.at(k).point[1],src=net.nodes[n].supply;
            if(src>=0&&net.sources[src].used>0)continue;
            float quality=1;
            float fill=net.draw(n,min(capacity[k],(catalog[t].storage-m.stored)/hours),d,quality,false);
            if(fill>0){
                m.storedQuality=(m.storedQuality*m.stored+quality*fill*hours)/(m.stored+fill*hours);
                m.stored+=fill*hours;m.rate=fill;
            }
        }
        for(size_t i=first;i<net.sources.size();i++){
            auto &src=net.sources[i];auto &b=d.lots.at(src.site);auto &m=b.meter;
            if(src.storage){m.stored=max(0.f,m.stored-src.used*hours);if(src.used>0)m.rate=src.used;}
            else{
                m.rate=src.used;stats.pumped+=src.used;
                if(b.design.plant==Well)terrain[cell(b.center)].aquifer=max(0.f,terrain[cell(b.center)].aquifer-src.used*hours);
            }
        }
        float dummy=1;first=net.sources.size();
        for(Key k:plants){
            auto &b=d.lots.at(k);int t=b.design.plant;
            if(t==Tower||t==Tank)stats.stored+=b.meter.stored;
            if(t>=Outlet&&t<Basin&&capacity[k]>0)net.feed({k,net.ports.at(k).point[2],capacity[k]});
        }
        for(Key k:plants){
            auto &b=d.lots.at(k);if(b.design.plant!=Basin)continue;
            int n=net.ports.at(k).point[2];auto &m=b.meter;
            float emptied=net.draw(n,min(capacity[k],m.stored/hours),d,dummy);
            m.stored=max(0.f,m.stored-emptied*hours);m.rate=emptied;
            float space=min(capacity[k]-emptied,(catalog[Basin].storage-m.stored)/hours);
            if(space>0)net.feed({k,n,space,1,0,false,true});
        }
        for(Key k:clients){
            auto &s=d.lots.at(k);auto &m=s.meter;
            float waste=m.got[1]*(s.industrial()?.72f:.88f);
            stats.demand[2]+=waste;
            m.need[2]=waste+m.pending/hours;
            m.got[2]=net.draw(net.ports.at(k).point[2],m.need[2],d,dummy);
            m.pending=max(0.f,(m.need[2]-m.got[2])*hours);
            float maxHold=max(.25f,s.area()*.004f);
            if(m.pending>maxHold){
                auto &env=terrain[cell(s.center)];float spill=m.pending-maxHold;
                env.soil=min(1.f,env.soil+spill*.05f);env.river=min(1.f,env.river+spill*.018f);
                stats.spill+=spill;m.pending=maxHold;
            }
            if(s.design.plant<0)charge(s,p.places.at(k),e);
        }
        for(size_t i=first;i<net.sources.size();i++){
            auto &src=net.sources[i];auto &s=d.lots.at(src.site);auto &m=s.meter;
            int t=s.design.plant;m.rate+=src.used;
            if(t==Basin){m.stored+=src.used*hours;continue;}
            if(t==Outlet)stats.dumped+=src.used;
            else {stats.treated+=src.used;stats.sludge+=src.used*hours*(1-catalog[t].dirty)*.02f;}
            auto &env=terrain[cell(s.center)];
            env.river=min(1.f,env.river+catalog[t].dirty*src.used*hours*.012f);
        }
    }
    void close(road::Graph &g,District &d,Population &p,Economy &e,const unordered_map<Key,float> &capacity){
        float stress=0;int homes=0;
        for(Key k:clients){
            auto &b=d.lots.at(k);auto &m=b.meter;auto &a=p.places.at(k);
            int t=b.design.plant;
            for(int i=0;i<3;i++){
                if(i<2)stats.demand[i]+=m.need[i];
                stats.served[i]+=m.got[i];stats.outages[i]+=m.ratio(i)<.999f;
            }
            stats.quality+=m.quality*m.got[1];
            if(t>=0){
                auto &def=catalog[t];
                if(def.input>=0){
                    auto &stock=e.firms.at(k).goods;
                    float used=m.rate*hours;
                    int count=max(0,int(ceilf((used-m.stock)/fuelValue(t))));
                    if(count&&stock.consume(def.input,count))m.stock+=fuelValue(t)*count;
                    m.stock=max(0.f,m.stock-used);
                }
                m.wear=age(m.wear,m.rate/def.cap,m.funding*e.fund[group(t)+2]*.0001f,m.age/35040.f);
                m.reliability=capacity.at(k)/def.cap;
            }else{
                float performance=min({m.ratio(0),m.ratio(1),m.ratio(2),m.quality});
                m.reliability=min(performance,m.reliability+.125f);
            }
            auto &env=terrain[cell(b.center)];
            a.illnessRisk=int(22*(1-m.quality)+10*env.air+9*env.soil+8*(1-m.ratio(2)));
            a.utilityStress=min(48,int(30*(1-m.reliability))+a.illnessRisk/2);
            if(a.capacity){stress+=a.utilityStress;homes++;}
            if(!b.roadUID||m.ratio(0)<.999f||m.ratio(1)<.999f||m.ratio(2)<.999f||m.quality<.88f||
               (t>=0&&(m.wear<60||m.reliability<.2f||a.workers.size()<size_t(catalog[t].jobs)||
               (catalog[t].storage>0&&m.stored>=catalog[t].storage*.99f))))alerts.push_back(k);
            bool blackout=m.need[0]>0?m.got[0]<.001f:t>=0&&(!m.enabled||m.rate<=0);
            if(blackout!=b.blackout){b.blackout=blackout;d.dirty.insert(b.tile());}
        }
        p.servicePenalty=int(stress/max(1,homes)*.7f);
        stats.quality=stats.served[1]>0?stats.quality/stats.served[1]:0;
        vector<array<float,3>> high(g.edges.size());
        for(auto &arc:net.arcs){
            if(arc.street>=0){
                auto &peak=high[arc.street][arc.channel];peak=max(peak,arc.load());
            }
            if(arc.run>=0){
                auto &r=runs[arc.run];float fund=e.fund[2+arc.channel%3]*.01f;
                r.condition=age(r.condition,arc.load(),fund,0);
                maintenance+=r.quote(e)*fund/72000;
            }
        }
        for(size_t i=0;i<g.edges.size();i++){
            auto &r=g.edges[i];float length=road::metres(r.path);
            for(int c=0;c<3;c++)if(r.services&(1u<<c)){
                float fund=e.fund[c+2]*.01f;
                r.utilityWear[c]=age(r.utilityWear[c],high[i][c],fund,0);
                maintenance+=length*(3+c)*fund*e.factor()/28800000;
            }
        }
        e.transfer(e.cash,e.external,Money(maintenance),money::Operation);
        stats.cost+=Money(maintenance);maintenance-=floorf(maintenance);
        history.push_back(stats);if(history.size()>672)history.pop_front();painted=-1;
    }
    const char *warning(const Site &s,const Population &p,const Economy &e)const{
        auto &m=s.meter;int t=s.design.plant;
        if(!s.roadUID)return "Нет дорожного доступа";
        if(!m.enabled)return "Отключено вручную";
        if(m.wear<60)return "Износ оборудования";
        if(t>=0&&(!m.funding||e.fund[group(t)+2]<50))return "Недостаточное финансирование";
        if(t>=0&&catalog[t].input>=0&&e.firms.count(s.key)&&!e.firms.at(s.key).goods.available(catalog[t].input)&&m.stock<.01f)return "Нет топлива или реагентов";
        if(m.ratio(0)<.999f)return m.got[0]>0?"Недостаточно электричества":"Нет электричества";
        if(m.ratio(1)<.999f)return m.got[1]>0?"Недостаточно воды":"Нет воды";
        if(m.ratio(2)<.999f)return m.got[2]>0?"Перегрузка канализации":"Нет канализации";
        if(m.quality<.88f)return "Загрязнена вода";
        if(t>=0&&catalog[t].storage>0&&m.stored>=catalog[t].storage*.99f)return "Резервуар заполнен";
        if(t>=0&&p.places.count(s.key)&&int(p.places.at(s.key).workers.size())<catalog[t].jobs)return "Не хватает работников";
        if(t==Solar&&m.reliability<=0)return "Нет солнечного света";
        return "В штатном режиме";
    }
};
}
namespace ca::utility {
inline int affected(const System &u,int remove){
    auto &net=u.net;
    vector<int> visited(net.nodes.size());
    auto reach=[&](int origin,int mark){
        vector<int> queue{origin};visited[origin]=mark;
        for(size_t h=0;h<queue.size();h++){
            int n=queue[h];
            for(int i:net.nodes[n].arcs){
                auto &a=net.arcs[i];if(a.run==remove)continue;
                int next=a.a==n?a.b:a.a;
                if(!visited[next]){visited[next]=mark;queue.push_back(next);}
            }
        }
    };
    for(auto &a:net.arcs)if(a.run==remove){
        reach(a.a,1);if(visited[a.b])return 0;
        reach(a.b,2);
        int n=0;for(auto &entry:net.ports)if(visited[entry.second.point[a.channel%3]])++n;
        return n;
    }
    return 0;
}
}
