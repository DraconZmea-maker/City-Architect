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
    int outages[3]{},people[3]{},connected[3]{},overload[3]{},population=0,industry=0;
    float loss=0,batteries=0,charged=0,released=0,waterCap=0,sewerCap=0,pressure=0,waterLoss=0;
    float totals[10][3]{};
    double operating[6]{};
    int outagesTotal()const{return outages[0]+outages[1]+outages[2];}
    Money income=0,cost=0;
};
struct System {
    float windFactor=1,solarFactor=1,waterFactor=1,cooling=1,thirst=1,stormFlow=0;
    static constexpr float hours=.25f;
    Network net;
    int lightPolicy=1,lightVersion=0;
    float darkness=0;
    unordered_set<Key> darkStreets;
    unordered_map<Key,float> lit;
    float streetDemand=0,streetPower=0;
    float brightness(Key id)const{auto it=lit.find(id);return it==lit.end()?0:it->second;}
    void drawLights(const road::Graph &g,District &d,vector<float> &given){
        for(int i=0;i<int(g.edges.size());i++){
            auto &r=g.edges[i];if(!road::types[r.type].lights)continue;
            float factor=darkStreets.count(r.uid)?0:lightPolicy==0?.58f:lightPolicy==2?1.35f:lightPolicy==3&&stats.minute%1440<300?.4f:1;
            float need=darkness*factor*.093f*ceilf(road::metres(r.path)/32);
            if(need<=0)continue;
            if(given[i]<0){given[i]=0;streetDemand+=need;stats.demand[0]+=need;}
            float quality=1;
            float kw=net.draw(net.lighting[i],need-given[i],d,quality);
            given[i]+=kw;streetPower+=kw;stats.served[0]+=kw;
            float now=factor*given[i]/need;
            if(now>.001f)lit[r.uid]=now;
        }

    }
    vector<Run> runs;
    array<Cell,1024> terrain{};
    vector<Key> clients,plants,alerts;
    deque<Record> history;
    Record stats;
    struct Summary {
        int day=-1,steps=0;
        array<double,12> data{};
        void add(const Record &r){
            day=r.minute/1440;++steps;
            double values[]={r.generation*hours,r.served[0]*hours,r.served[1]*hours,r.demand[2]*hours,
                max(0.f,r.demand[0]-r.served[0])*hours,r.bought*hours,r.sold*hours,double(r.cost),
                double(r.demand[0]),r.treated*hours,r.dumped*hours,double(r.income)};
            for(int i=0;i<12;i++)data[i]=i==8?max(data[i],values[i]):data[i]+values[i];
        }
    };
    deque<Summary> daily;
    Summary lifetime;
    void record(){
        if(!history.empty()&&stats.minute/15==history.back().minute/15)return;
        history.push_back(stats);if(history.size()>31*96)history.pop_front();
        lifetime.add(stats);
        if(daily.empty()||daily.back().day!=stats.minute/1440)daily.emplace_back();
        daily.back().add(stats);if(daily.size()>366)daily.pop_front();
    }
    Summary period(int choice,vector<double> *points=nullptr,int metric=0)const{
        Summary out;
        auto consume=[&](const Summary &r){
            out.steps+=r.steps;
            for(int j=0;j<12;j++)out.data[j]=j==8?max(out.data[j],r.data[j]):out.data[j]+r.data[j];
            if(points)points->push_back(r.data[metric]);
        };
        if(choice>=6){
            for(auto &day:daily)if(day.day>stats.minute/1440-365)consume(day);
            if(choice==7)return lifetime;
        }else{
            int spans[]={15,60,1440,10080,43200};
            int start=choice==5?(stats.minute/1440+1-life::calendar(stats.minute/1440).day)*1440:stats.minute-spans[choice]+1;
            for(auto &r:history)if(r.minute>=start){Summary sample;sample.add(r);consume(sample);}
        }
        return out;
    }
    double forecast(int days,int c,int construction)const{
        if(history.empty())return 0;
        auto &old=history[history.size()>672?history.size()-672:0];
        double growth=(stats.population-old.population)/double(max(1,old.population));
        double activity=(stats.industry-old.industry)/double(max(1,old.industry));
        double trend=clamp(.65*growth+.25*activity+.1*construction/max(1.,double(clients.size())),-.25,.4);
        double total=0;int samples=0;
        for(auto &r:history)if(stats.minute-r.minute<10080){total+=r.demand[c];++samples;}
        return total/max(1,samples)*24*days*(1+trend*days/30);
    }
    int tariffs[4][3]={{3,12,8},{5,18,14},{4,15,12},{5,18,12}};
    int subsidy[3]{},priority[12]={8,7,6,5,4,3,2,1,10,9,8,6};
    bool buy=true,sell=false,localFirst=true;
    int importLimit=2400,exportLimit=1200;
    int layer=0,tool=-1,depth=0,selection=-1;
    optional<V> start,end;
    bool changed=true;
    uint64_t generation=~Key(0),topology=~Key(0);
    int last=-1,painted=-1;
    float maintenance=0,importFraction=0,exportFraction=0;
    int accidentRate=100,autoMask=7;
    bool continuous=true,replacement=false,automaticDepth=true;
    int catalogGroup=0,filter=0;
    const Surface *surface=nullptr;
    vector<int> inspection;
    string diagnosis;
    Key inspected=0;int inspectedChannel=0;
    bool awaitingFlow=false;
    struct Obstacle {V a,b;int kind;};
    vector<Obstacle> crossings;
    float groundAt(V p)const{return surface?surface->ground(p.x,p.z):Surface::height(p.x,p.z);}
    const char *obstruction(const Run &r,V a,V b,int kind,float radius)const{
        // Sample actual cover at the crossing. Endpoint elevation is unrelated to burial.
        int steps=max(1,int(ceil(road::flat(b-a)/max(1.f,radius))));
        for(int i=0;i<=steps;i++){
            V v=a+(b-a)*(float(i)/steps);
            V q=r.a+(r.b-r.a)*road::fraction(road::horizontal(v),road::horizontal(r.a),road::horizontal(r.b));
            if(road::flat(q-v)>radius)continue;
            float cover=groundAt(v)-v.y;
            if(cover<3||fabsf(cover-lines[r.type].depth-4*r.depth)>2.3f)continue;
            return kind==1?"Пересечение с метро":kind==2?"Пересечение с ж/д тоннелем":"Пересечение с автотоннелем";
        }
        return nullptr;
    }
    const char *plan(Run &r,const District &d,const road::Graph &g)const{
        const char *why=validateRun(r,d,g);
        if(!why||!automaticDepth||r.type<0||r.type>=LineCount||lines[r.type].depth<0)return why;
        int initial=r.depth;
        for(int level=0;level<3;level++){
            if(level==initial)continue;
            r.depth=level;if(!validateRun(r,d,g))return nullptr;
        }
        r.depth=initial;return why;
    }
    int window=3,metric=1,sortBy=0,page=0;bool producers=false;
    vector<Key> displayed;
    System(){
        for(int i=0;i<1024;i++){
            int density=int(scramble(i+23013)%100);
            terrain[i].maxVolume=terrain[i].aquifer=density<16?0:float(1400+40*density);
        }
    }
    const char *validateRun(const Run &r,const District &d,const road::Graph &g)const{
        if(r.type<0||r.type>=LineCount||r.depth<0||r.depth>2)return "Неверный тип или глубина";
        if(r.length()<2||r.length()>1600)return "Длина от 2 до 1600 м";
        for(auto &v:runs)if(lines[r.type].channel==lines[v.type].channel&&
            ((road::len(v.a-r.a)<1&&road::len(v.b-r.b)<1)||(road::len(v.a-r.b)<1&&road::len(v.b-r.a)<1)))return "Линия уже существует";
        if(lines[r.type].depth>0){
            float burial=lines[r.type].depth+4*r.depth;
            for(auto &item:d.lots){
                auto &b=item.second;if(b.design.parking!=3||burial>6)continue;
                if(road::flat(b.center-r.a-(r.b-r.a)*road::fraction(b.center,r.a,r.b))<16)return "Подземная парковка · измените глубину";
            }
            for(auto &e:g.edges)for(size_t i=1;i<e.path.size();++i)
                if(auto why=obstruction(r,e.path[i-1],e.path[i],0,e.frontage()))return why;
            for(auto &c:crossings)if(auto why=obstruction(r,c.a,c.b,c.kind,3))return why;
        }
        return nullptr;
    }
    bool install(Run r,const District &d,const road::Graph &g,Economy &e){
        if(plan(r,d,g)||!e.spend(r.quote(e),money::Networks))return false;
        runs.push_back(r);changed=true;return true;
    }
    bool upgrade(int idx,int type,int level,const District &d,const road::Graph &g,Economy &e){
        if(idx<0||idx>=int(runs.size())||type<0||type>=LineCount)return false;
        Run old=runs[idx],next=old;
        if(lines[type].channel!=lines[old.type].channel)return false;
        next.type=type;next.depth=lines[type].depth<0?0:level;
        if(old.type==next.type&&old.depth==next.depth)return false;
        runs.erase(runs.begin()+idx);
        bool ok=!plan(next,d,g)&&e.spend(next.quote(e),money::Networks);
        runs.insert(runs.begin()+idx,ok?next:old);changed|=ok;return ok;
    }
    void resetTool(){start.reset();end.reset();selection=-1;}
    long long retrofitCost(const road::Graph &g,const Economy &e,unsigned mask)const{
        double sum=0;
        for(auto &edge:g.edges)if(edge.type<=3){
            unsigned missing=mask&~edge.services;
            sum+=road::metres(edge.path)*((missing&1?3:0)+(missing&2?4:0)+(missing&4?5:0));
        }
        return e.unlimited()?0:llround(sum*e.factor()/100.);
    }
    bool retrofit(road::Graph &g,Economy &e,unsigned mask,long long quoted){
        if(!mask||(mask&~7u)||quoted!=retrofitCost(g,e,mask)||!e.spend(quoted,money::Networks))return false;
        for(auto &edge:g.edges)if(edge.type<=3)edge.services|=mask;
        changed=true;return true;
    }
    void sync(const road::Graph &g,District &d,uint64_t version){
        if(!changed&&generation==d.generation&&version==topology)return;
        lit.clear();++lightVersion;inspection.clear();diagnosis.clear();net.build(g,d,runs);awaitingFlow=true;generation=d.generation;topology=version;changed=false;painted=-1;
        clients.clear();plants.clear();alerts.clear();
        for(auto &it:net.ports){
            clients.push_back(it.first);
            if(d.lots.at(it.first).design.plant>=0)plants.push_back(it.first);
        }
        sort(clients.begin(),clients.end());sort(plants.begin(),plants.end());
        // Retain a structural preview while the next metered interval is pending.
        // Never bill, consume fuel or count this preview as delivered utility flow.
        for(Key k:plants){
            auto &site=d.lots.at(k);auto &m=site.meter;int t=site.design.plant;
            if(!m.enabled)continue;
            int c=group(t);
            if(generator(t)||t==GridGate||(battery(t)&&m.stored>0)||
               t==Well||riverIntake(t)||bore(t)||((t==Tank||t==Tower)&&m.stored>0)||sink(t))
                net.feed({k,net.ports.at(k).point[high(t)?3:c],0,1,0,t==GridGate});
        }
        if(buy)for(int n:net.borders)if(net.nodes[n].supply<0)net.feed({0,n,0,1,0,true});
        if(inspected)inspect(inspected,inspectedChannel,d);
    }
    void inspect(Key key,int c,const District &d){
        inspected=key;inspectedChannel=c;
        inspection.clear();diagnosis="Нет готовой точки подключения";
        if(!net.ports.count(key)||!d.lots.count(key))return;
        int n=net.ports.at(key).point[c];auto &m=d.lots.at(key).meter;
        if(n<0||n>=int(net.nodes.size()))return;
        inspection=net.pathToSupply(n,c,-2,true);
        if(inspection.empty())inspection=net.pathToSupply(n,c);
        if(inspection.empty()){
            inspection.push_back(n);
            if(net.nodes[n].arcs.empty())diagnosis="Разрыв у здания · подведите линию";
            else if(net.sources.empty())diagnosis="Ждём расчёта · включите время";
            else diagnosis=c==0?"Нет связи с генерацией · проверьте подстанцию":c==1?"Нет связи с работающим водозабором":"Нет связи с выпуском или очистными";
            return;
        }
        auto &src=net.sources[net.nodes[inspection.front()].supply];
        diagnosis=src.external?"Импорт":c==2?"Приём стоков":"Источник";
        if(src.site&&d.lots.count(src.site)){
            int t=d.lots.at(src.site).design.plant;
            diagnosis+=" · ";diagnosis+=t<0?"ТЭЦ отходов":catalog[t].title;
        }
        if(awaitingFlow){diagnosis+=" · путь есть, ждём расчёта";return;}
        diagnosis+=m.need[c]<.00001f?" · нет спроса":" · "+to_string(int(100*m.ratio(c)))+"%";
    }
    static int tier(const Site &s){
        int t=s.design.plant;
        if(s.design.civic>=0){
            int v=civic::catalog[s.design.civic].branch;
            return v==civic::Medicine||v==civic::Medic?8:v==civic::Fire?9:v==civic::Police?10:0;
        }
        if(s.design.project>=0){
            int g=metro::list[s.design.project].group;
            if(g>=metro::Bus&&g<=metro::Air)return 11;
        }
        if(t>=0)return group(t);
        return s.municipal&&!s.units(true)?3:s.units(true)?4:s.shop()?5:s.industrial()?6:7;
    }
    static int sector(const Site &s){
        int i=s.design.project;
        if(i>=0){
            int g=metro::list[i].group;
            if(g==metro::School)return 4;
            if(g==metro::Compute)return 8;
            if(g>=metro::Bus&&g<=metro::Air)return 7;
            if(g==metro::Retail||g==metro::Auto)return 1;
            return 9;
        }
        if(s.design.civic>=0)return tier(s)==8?5:6;
        return s.design.plant>=0?9:s.units(true)?0:s.shop()?1:s.office()?2:s.industrial()?3:9;
    }
    static float potential(int t,V pos,int minute,float area){
        if(turbine(t)){
            V air=metro::wind(pos,minute);
            float speed=road::flat(air);
            float exposure=1.f+.08f*cosf(atan2f(air.z,air.x)+pos.x*.005f);
            return speed<2||speed>26?0:clamp(powf(speed*exposure/(t==SeaWind?10:12),2),0.f,1.f);
        }
        if(solar(t)){
            int clock=minute%1440;
            return clock<=360||clock>=1080?0:(t==SunFarm?area:.15f+.85f*area)*sinf((clock-360)*pi/720);
        }
        if(t==Hydro){
            if(fabsf(pos.x-Surface::river(pos.z))>130)return 0;
            float head=max(1.f,Surface::height(pos.x,pos.z)-Surface::height(Surface::river(pos.z),pos.z));
            return riverFlow(pos)*clamp(head/12,.1f,1.f);
        }
        return 1;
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
    static float fuelValue(int type){return type==Nuclear?48000.f:type==Diesel?85.f:type>=Intake?150.f:680.f;}
    // One ledger transfer for the net consumer bill. A separate, funded
    // rebate returns the subsidy to the customer in the same interval.
    void charge(Site &s,life::Address &a,Economy &e){
        auto &m=s.meter;int group=s.units(true)?0:s.industrial()?2:s.office()?3:1;
        for(int c=0;c<3;c++){
            float price=m.got[c]*hours*tariffs[group][c]*(!group&&e.council.on(30,s.key)?.75f:1.f)+m.arrears[c];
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
        stats.population=p.activeCount;stats.industry=int(market.operating.size());
        for(int row=31;row>0;--row){
            auto index=[](int r){float z=r*128.f-1984;return cell({Surface::river(z),0,z});};
            auto &a=terrain[index(row)];auto &b=terrain[index(row-1)];
            a.river=.78f*a.river+.22f*b.river;
        }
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
            m.pressure=m.rate=m.loss=0;fill_n(m.got,3,0);
            m.need[0]=level*(1+a.occupied*.48f+workers*(s.industrial()?3.1f:1.35f));
            m.need[1]=level*(a.occupied*.009f+workers*.012f+.02f);
            if(t<0){
                if(s.design.project>=0){
                    auto &v=metro::list[s.design.project];float load=v.group==metro::Compute?float(v.capacity):v.capacity*.04f;
                    if(v.group==metro::Heat)load=s.design.project==metro::HeatElectric?v.capacity/.96f:3+v.capacity*.006f;
                    if(metro::depot(s.design.project)&&m.traction>0){
                        float limit=metro::list[s.design.project].capacity*120.f;
                        m.traction=min(m.traction,max(0.f,limit-m.charge)/hours);
                    }
                    m.need[0]+=load+m.traction;m.need[1]+=load*.009f+.004f*m.visitors;
                }
                if(s.design.civic>=0&&civic::catalog[s.design.civic].role==civic::Burn){
                    float kw=min(1800.f,m.stock/hours);
                    if(m.enabled&&kw>0){net.feed({k,net.ports.at(k).point[0],kw});stats.available+=kw;}
                    stats.nominal+=1800;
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
                        env.air=min(1.f,env.air+.004f*recipe.pollution*(e.council.on(13,k)?.6f:1.f));
                        env.soil=min(1.f,env.soil+.0006f*recipe.pollution*(e.council.on(14,k)?.7f:1.f));
                    }
                }
                s.normalizeDemand();
                m.need[0]*=cooling;m.need[1]*=thirst;
                if(e.council.on(17,k))m.need[1]*=.85f;
                if(e.council.on(18,k))m.need[0]*=.88f;
                continue;
            }
            auto &spec=catalog[t];float scale=staffing(s,workers,e);
            ++m.age;
            m.need[0]=spec.power*scale;m.need[1]=spec.water*scale;
            float upkeep=e.quote(s).upkeep*m.funding*.01f/2880.f;
            maintenance+=upkeep;stats.operating[group(t)==0?0:group(t)==1?2:sink(t)&&!raw(t)?4:3]+=upkeep;
            if(t==Nuclear&&p.expanded){
                int trained=0;for(auto id:a.workers)trained+=p.people[id].education>=3;
                scale*=min(1.f,trained/4.f);
            }
            if(m.fault)scale*=.25f;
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
            if(generator(t)){
                stats.nominal+=spec.cap;
                if(spec.water)scale*=waterBefore;
                scale*=potential(t,s.center,p.minute,p.expanded?s.areaYield:1);
                scale*=solar(t)?solarFactor:turbine(t)?windFactor:1;
                if((solar(t)||turbine(t))&&e.council.on(16,k))scale=min(1.f,scale*1.1f);
                stats.available+=spec.cap*scale;
                auto &pt=net.ports.at(k);int entry=pt.point[3]>=0?pt.point[3]:pt.point[0];
                if(scale>0&&t!=Diesel)net.feed({k,entry,spec.cap*scale});
            }
            capacity[k]=spec.cap*scale*((bore(t)||t==Hydro)?waterFactor:1);
        }
        for(auto &arc:net.arcs){
            if(arc.station)arc.cap=capacity[arc.station];
            else if(arc.street>=0)arc.cap=lines[arc.channel==0?Cable:arc.channel==1?Pipe:Sewer].cap*g.edges[arc.street].utilityWear[arc.channel]*.01f;
            else if(arc.run>=0)arc.cap=lines[runs[arc.run].type].cap*runs[arc.run].condition*.01f;
        }
        for(Key k:clients){
            auto &m=d.lots.at(k).meter;if(!m.fault)continue;
            int n=net.ports.at(k).point[m.fault-1];
            for(int i:net.nodes[n].arcs)if(!net.arcs[i].station)net.arcs[i].cap*=m.fault==2?.5f:0.f;
        }
        // Local generation, then external purchases. Import and export are
        // mutually exclusive per interval, including on separate islands.
        stable_sort(clients.begin(),clients.end(),[&](Key a,Key b){return priority[tier(d.lots.at(a))]>priority[tier(d.lots.at(b))];});
        float unused=1;
        vector<float> lampSupply(g.edges.size(),-1);
        streetDemand=streetPower=0;
        auto previousLights=std::move(lit);lit.clear();
        vector<float> controller(g.nodes.size());
        for(auto &j:sim.net.nodes)if(j.signal){j.powered=false;stats.demand[0]+=.16f;}
        auto supplySignals=[&](){
            for(size_t i=0;i<min(g.nodes.size(),sim.net.nodes.size());++i){
                auto &j=sim.net.nodes[i];if(!j.signal||j.powered||(e.expanded&&!e.fund[36]))continue;
                for(int edge:g.nodes[i].edges){
                    if(net.lighting[edge]<0)continue;
                    float used=net.draw(net.lighting[edge],.16f-controller[i],d,unused);
                    controller[i]+=used;stats.served[0]+=used;
                    if(controller[i]>.159f){j.powered=true;break;}
                }
            }
        };
        auto exportSurplus=[&](){
            if(!sell)return;
            for(int n:net.borders){
                float limit=8000;
                for(Key k:plants)if(d.lots.at(k).design.plant==GridGate&&net.ports.at(k).point[3]==n)limit=capacity[k];
                float want=min(limit,exportLimit-stats.sold);
                stats.sold+=net.draw(n,want,d,unused,false,true);
            }
        };
        if(!localFirst)exportSurplus();
        for(Key k:clients){
            auto &m=d.lots.at(k).meter;
            m.got[0]=net.draw(net.ports.at(k).point[0],m.need[0],d,unused);
        }
        supplySignals();if(darkness>0)drawLights(g,d,lampSupply);
        // Storage and diesel only cover unmet demand. Neither source can feed exports.
        for(int phase=0;phase<2;++phase){
            bool any=false;
            for(Key k:plants){
                auto &b=d.lots.at(k);int t=b.design.plant;
                if((phase==0&&!battery(t))||(phase==1&&t!=Diesel))continue;
                float cap=phase?capacity[k]:min(capacity[k],b.meter.stored*.94f/hours);
                if(cap>0){net.feed({k,net.ports.at(k).point[0],cap,1,0,false,true});any=true;}
            }
            if(any)for(Key k:clients){
                auto &m=d.lots.at(k).meter;
                m.got[0]+=net.draw(net.ports.at(k).point[0],m.need[0]-m.got[0],d,unused);
            }
        }
        for(Key k:plants){
            auto &b=d.lots.at(k);auto &m=b.meter;int t=b.design.plant;
            if(!battery(t))continue;
            int n=net.ports.at(k).point[0],i=net.nodes[n].supply;
            if(i>=0&&net.sources[i].used>0){
                float kw=net.sources[i].used;
                m.stored=max(0.f,m.stored-kw*hours/.94f);stats.released+=kw;m.rate=kw;
            }else{
                float kw=net.draw(n,min(capacity[k],(catalog[t].storage-m.stored)/(.92f*hours)),d,unused,false,true);
                stats.charged+=kw;m.rate=kw;m.stored+=kw*.92f*hours;
            }
            stats.batteries+=m.stored;
        }
        if(buy&&!stats.sold){
            float budget=e.unlimited()?float(importLimit):clamp(float(e.cash)/(5*hours),0.f,float(importLimit));
            for(int n:net.borders){
                if(budget<=0)break;
                float limit=8000;
                for(Key k:plants)if(d.lots.at(k).design.plant==GridGate&&net.ports.at(k).point[3]==n)limit=capacity[k];
                int id=net.feed({0,n,min(limit,budget),1,0,true});
                for(Key k:clients){
                    auto &m=d.lots.at(k).meter;
                    m.got[0]+=net.draw(net.ports.at(k).point[0],m.need[0]-m.got[0],d,unused);
                }
                supplySignals();if(darkness>0)drawLights(g,d,lampSupply);
                float used=net.sources[id].used;stats.bought+=used;budget-=used;
            }
        }
        if(previousLights.size()!=lit.size())++lightVersion;
        else for(auto [key,level]:previousLights)if(fabsf(brightness(key)-level)>.001f){++lightVersion;break;}
        if(localFirst&&!stats.bought)exportSurplus();
        importFraction+=stats.bought*hours*5;exportFraction+=stats.sold*hours*1.25f;
        e.transfer(e.cash,e.external,Money(importFraction),money::GridBuy);
        e.transfer(e.external,e.cash,Money(exportFraction),money::GridSell);
        stats.cost+=Money(importFraction);stats.income+=Money(exportFraction);
        importFraction-=floorf(importFraction);exportFraction-=floorf(exportFraction);
        for(auto &src:net.sources)if(src.site){
            auto &s=d.lots.at(src.site);if(battery(s.design.plant))continue;
            s.meter.rate=src.used;stats.generation+=src.used;
            if(s.design.plant<0){s.meter.stock=max(0.f,s.meter.stock-src.used*hours);continue;}
            auto &env=terrain[cell(s.center)];auto &spec=catalog[s.design.plant];
            env.air=min(1.f,env.air+.005f*spec.dirty*src.used/spec.cap);
        }
        for(Key k:plants)if(d.lots.at(k).design.plant==GridGate){
            int n=net.ports.at(k).point[3];float sum=0;
            for(int i:net.nodes[n].arcs)sum+=net.arcs[i].use;
            d.lots.at(k).meter.rate=sum;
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
            if(!group(t))continue;
            float cap=capacity[k]*=m.ratio(0);
            m.reliability=cap/catalog[t].cap;
            if(cap<=0)continue;
            int n=net.ports.at(k).point[group(t)];
            if(t==Pump||lift(t)||t==Filter){
                // Attach auxiliary equipment to the service lateral's main junction.
                int j=n;
                for(int i:net.nodes[n].arcs)if(net.arcs[i].run<0){j=net.arcs[i].b;break;}
                if(t==Filter)net.nodes[j].filter=k;
                else net.nodes[j].boost=k;
            }else if(bore(t)){
                auto &v=terrain[cell(b.center)];
                float qty=min({cap*hours,v.aquifer,max(0.f,catalog[t].storage-m.stored)});
                if(qty>0){
                    m.storedQuality=(m.storedQuality*m.stored+qty*(1-v.ground))/(m.stored+qty);
                    v.aquifer-=qty;m.stored+=qty;stats.pumped+=qty/hours;m.rate=qty/hours;
                }
            }else if(riverIntake(t)||t==Well){
                int idx=cell(b.center);
                if(t!=Well){
                    if(fabsf(b.center.x-Surface::river(b.center.z))>130)continue;
                    idx=cell({Surface::river(b.center.z),0,b.center.z});
                    cap*=riverFlow(b.center);
                }
                auto &v=terrain[idx];
                if(t==Well){cap=min(cap,v.aquifer/hours);net.wells[k]=idx;}
                net.feed({k,n,cap,1-(t==Well?v.ground:v.river)*(t==WaterWorks?.35f:1.f)});
                stats.waterCap+=cap;
            }
        }
        for(auto &well:net.wells)net.intakeBudget[well.second]=terrain[well.second].aquifer/hours;
        auto supply=[&](Key k){
            auto &m=d.lots.at(k).meter;
            float quality=1;
            float n=net.draw(net.ports.at(k).point[1],m.need[1]-m.got[1],d,quality);
            if(n>0)m.pressure=max(m.pressure,net.head);
            m.quality=m.got[1]+n>0?(m.got[1]*m.quality+n*quality)/(m.got[1]+n):1;
            if(m.fault==2){m.loss+=.35f*n;stats.waterLoss+=.35f*n;n*=.65f;}
            m.got[1]+=n;
        };
        for(Key k:clients)supply(k);
        bool hasStorage=false;
        for(Key k:plants){
            auto &b=d.lots.at(k);auto &m=b.meter;int t=b.design.plant;
            if(t!=Tower&&t!=Tank&&!bore(t))continue;
            float amount=min(bore(t)&&m.enabled?staffing(b,int(p.places.at(k).workers.size()),e)*catalog[t].cap:capacity[k],(m.stored-(bore(t)?0.f:.05f*catalog[t].storage))/hours);
            if(bore(t))stats.waterCap+=amount;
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
            if(t==Tower||t==Tank||bore(t))stats.stored+=b.meter.stored;
            if(sink(t)&&capacity[k]>0){net.feed({k,net.ports.at(k).point[2],capacity[k]});stats.sewerCap+=capacity[k];}
        }
        for(Key k:plants){
            auto &b=d.lots.at(k);if(b.design.plant!=Basin)continue;
            int n=net.ports.at(k).point[2];auto &m=b.meter;
            float emptied=net.draw(n,min(capacity[k],m.stored/hours),d,dummy,false);
            m.stored=max(0.f,m.stored-emptied*hours);m.rate=emptied;
            float space=min(capacity[k]-emptied,(catalog[Basin].storage-m.stored)/hours);
            if(space>0)net.feed({k,n,space,1,0,false,true});
        }
        for(Key k:clients){
            auto &s=d.lots.at(k);auto &m=s.meter;
            if(!s.demand().sewer){m.need[2]=m.got[2]=m.pending=0;continue;}
            float waste=m.got[1]*(s.industrial()?.72f:.88f);
            stats.demand[2]+=waste;
            m.need[2]=waste*(1+stormFlow)+m.pending/hours;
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
            if(raw(t))stats.dumped+=src.used;
            else {stats.treated+=src.used;stats.sludge+=src.used*hours*(1-catalog[t].dirty)*.02f;}
            auto &env=terrain[cell({Surface::river(s.center.z),0,s.center.z})];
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
                stats.totals[sector(b)][i]+=m.got[i];
                if(m.ratio(i)<.999f)stats.people[i]+=a.occupied;
                if(m.got[i]>0)stats.connected[i]++;
                stats.served[i]+=m.got[i];stats.outages[i]+=m.ratio(i)<.999f;
            }
            if(m.traction>0)m.charge+=m.traction*hours*m.ratio(0)*.91f;
            stats.pressure+=m.pressure*m.got[1];stats.quality+=m.quality*m.got[1];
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
            if(!b.roadUID||m.fault||m.ratio(0)<.999f||m.ratio(1)<.999f||m.ratio(2)<.999f||m.quality<.88f||
               (t>=0&&(m.wear<60||m.reliability<.2f||a.workers.size()<size_t(catalog[t].jobs)||
               (t==Basin&&m.stored>=catalog[t].storage*.99f))))alerts.push_back(k);
            bool blackout=m.need[0]>0?m.got[0]<.001f:t>=0&&(!m.enabled||m.rate<=0);
            if(blackout!=b.blackout){b.blackout=blackout;d.dirty.insert(b.tile());}
        }
        p.servicePenalty=int(stress/max(1,homes)*.7f);
        stats.quality=stats.served[1]>0?stats.quality/stats.served[1]:0;
        stats.pressure=stats.served[1]>0?stats.pressure/stats.served[1]:0;
        stats.loss=max(0.f,stats.generation+stats.released+stats.bought-stats.served[0]-stats.charged-stats.sold);
        vector<float> peakLoad(runs.size());
        vector<array<float,3>> high(g.edges.size());
        for(auto &arc:net.arcs){
            if(arc.street>=0){
                auto &peak=high[arc.street][arc.channel];peak=max(peak,arc.load());
            }
            if(arc.load()>.995f)stats.overload[arc.channel%3]++;
            if(arc.run>=0)peakLoad[arc.run]=max(peakLoad[arc.run],arc.load());
        }
        for(size_t i=0;i<runs.size();++i){
            auto &r=runs[i];int channel=lines[r.type].channel%3;
            float fund=e.fund[2+channel]*.01f;
            r.condition=age(r.condition,peakLoad[i],fund,0);
            float cost=r.quote(e)*fund/72000;maintenance+=cost;stats.operating[1+channel]+=cost;
        }
        for(size_t i=0;i<g.edges.size();i++){
            auto &r=g.edges[i];float length=road::metres(r.path);
            for(int c=0;c<3;c++)if(r.services&(1u<<c)){
                float fund=e.fund[c+2]*.01f;
                r.utilityWear[c]=age(r.utilityWear[c],high[i][c],fund,0);
                float cost=length*(3+c)*fund*e.factor()/28800000;maintenance+=cost;stats.operating[1+c]+=cost;
            }
        }
        e.transfer(e.cash,e.external,Money(maintenance),money::Operation);
        stats.cost+=Money(maintenance);maintenance-=floorf(maintenance);
        record();painted=-1;awaitingFlow=false;
        if(inspected)inspect(inspected,inspectedChannel,d);
    }
    const char *warning(const Site &s,const Population &p,const Economy &e)const{
        auto &m=s.meter;int t=s.design.plant;
        if(!s.roadUID)return "Нет дорожного доступа";
        if(awaitingFlow&&net.ports.count(s.key)){
            auto demand=s.demand();
            bool check[]={demand.power,demand.water,demand.sewer};
            for(int i=0;i<3;++i)if(check[i]){
                int n=net.ports.at(s.key).point[i];
                if(net.nodes[n].arcs.empty())return i==0?"Нет кабеля до здания":i==1?"Нет ввода воды":"Нет выпуска канализации";
                if(!net.sourceComponents.count(net.component[n]))
                    return i==0?"Нет пути до источника питания":i==1?"Нет пути до источника воды":"Подключите очистные или выпуск";
            }
            return "Сети подключены · ожидается расчёт подачи";
        }
        if(!m.enabled)return "Отключено вручную";
        if(m.wear<60)return "Износ оборудования";
        if(t>=0&&(!m.funding||e.fund[group(t)+2]<50))return "Недостаточное финансирование";
        if(t>=0&&catalog[t].input>=0&&e.firms.count(s.key)&&!e.firms.at(s.key).goods.available(catalog[t].input)&&m.stock<.01f)return "Нет топлива или реагентов";
        if(m.fault)return m.fault==1?"Авария электросети":m.fault==2?"Утечка воды":"Засор канализации";
        if(net.ports.count(s.key))for(int c=0;c<3;c++)if(m.ratio(c)<.999f){
            int node=net.ports.at(s.key).point[c];
            if(net.nodes[node].arcs.empty())return c==0?"Нет кабеля до здания":c==1?"Нет ввода воды":"Нет выпуска канализации";
            int island=net.component[node];
            bool producer=false,stationFull=false,saturated=false,failed=false;
            for(auto &src:net.sources)if(net.component[src.node]==island)producer=true;
            for(auto &a:net.arcs)if(net.component[a.a]==island){
                if(a.load()>.995f){saturated=true;stationFull|=a.station!=0;}
                failed|=a.cap<=0;
            }
            if(failed)return "Повреждение или отключение участка сети";
            if(stationFull)return "Перегружена подстанция";
            if(!producer)return c==0?"Нет действующего источника в сети":c==1?"Нет подачи воды в этой сети":"Нет доступного выпуска или очистки";
            if(saturated)return c==0?"Перегрузка кабеля или подстанции":c==1?"Перегружен водопровод":"Перегружен коллектор";
            if(c==1&&stats.waterCap>stats.demand[1])return "Проверьте давление и связность труб";
            if(c==2&&stats.sewerCap<stats.demand[2])return "Не хватает мощности очистки и выпуска";
        }
        if(m.ratio(0)<.999f)return m.got[0]>0?"Недостаточно электричества":"Недостаточная генерация или нет подстанции";
        if(m.ratio(1)<.999f)return m.got[1]>0?"Недостаточно воды":"Нет воды";
        if(m.ratio(2)<.999f)return m.got[2]>0?"Перегрузка канализации":"Нет канализации";
        if(m.quality<.88f)return "Загрязнена вода";
        if(t>=0&&t==Basin&&m.stored>=catalog[t].storage*.99f)return "Резервуар заполнен";
        if(t>=0&&p.places.count(s.key)&&int(p.places.at(s.key).workers.size())<catalog[t].jobs)return "Не хватает работников";
        if(solar(t)&&m.reliability<=0)return "Нет солнечного света";
        return "В штатном режиме";
    }
};
}
namespace ca::utility {
inline int affected(const System &u,int remove){
    if(remove<0||remove>=int(u.runs.size()))return 0;
    const auto &net=u.net;
    int c=lines[u.runs[remove].type].channel%3;
    vector<int> reached(net.nodes.size(),0);
    for(int pass=1;pass<=2;pass++){
        vector<int> q;
        for(auto &src:net.sources)if(net.nodes[src.node].channel%3==c){
            q.push_back(src.node);reached[src.node]|=pass;
        }
        for(size_t h=0;h<q.size();++h){
            int n=q[h];
            for(int i:net.nodes[n].arcs){
                auto &e=net.arcs[i];if((pass==2&&e.run==remove)||e.cap<=0)continue;
                int next=e.a==n?e.b:e.a;if(reached[next]&pass)continue;
                reached[next]|=pass;q.push_back(next);
            }
        }
    }
    int result=0;
    for(auto &entry:net.ports)if(reached[entry.second.point[c]]==1)++result;
    return result;
}
}
