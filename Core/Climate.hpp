#pragma once
#include "Catalogue.hpp"
namespace ca::metro {
enum Sky {Clear,Partly,Cloudy,Drizzle,Rain,HeavyRain,Downpour,Thunder,Fog,Snow,HeavySnow,Blizzard,Hail,Windy,Frost,Hot};
enum Disaster {Flood,Storm,Hurricane,Tornado,Quake,Wildfire,Drought,Heatwave,Freeze,Snowstorm,Slide,Tsunami};
constexpr const char *skies[]={"Ясно","Переменная облачность","Пасмурно","Слабый дождь","Дождь","Сильный дождь","Ливень","Гроза","Туман","Снегопад","Сильный снег","Метель","Град","Сильный ветер","Заморозки","Жара"};
constexpr const char *seasons[]={"Зима","Весна","Лето","Осень"};
constexpr const char *disasters[]={"Наводнение","Шторм","Ураган","Торнадо","Землетрясение","Лесной пожар","Засуха","Экстремальная жара","Экстремальный холод","Снежная буря","Оползень","Цунами"};
struct Forecast {
    int sky=Clear,season=0;
    float temp=0,rain=0,windSpeed=0,visibility=10,humidity=0,cloud=0,pressure=1013,daylight=12;
    bool snow()const{return (sky>=Snow&&sky<=Blizzard)||temp<=0;}
    bool severe()const{return sky==Thunder||sky==Blizzard||sky==Hail||windSpeed>19||visibility<1;}
    float grip()const{return clamp(1-rain*.22f-max(0.f,6-visibility)*.044f-max(0.f,windSpeed-12)*.013f,.42f,1.f);}
};
struct StreetWeather {
    float depth=0,ice=0,flood=0,salt=0;
    bool priority=false,damaged=false;
    int cleared=-1;
};
struct Plow {
    civic::Unit truck;
    Key road=0;
    int until=0;
    float diesel=100,salt=36;
};
struct Impact {
    int type=-1,start=0,end=0,severity=1,buildings=0,roads=0,residents=0;
    long long loss=0;
    V center{};
    float radius=0;
};
struct Climate {
    int visuals[6]={100,100,100,100,100,100};
    int notifications=31;
    int last=-1,seasonDays=0,frequency=2,severity=2,custom=10,forceSky=-1,manual=-1;
    unsigned seed=90721,serial=0;
    bool changing=true,evacuation=true;
    int sinceWarning=-1,warned=-1,warningTime=-1,layer=0;
    int cleared=0,affected=0,capacity=0,protectedPeople=0,monitors=0,freeTrucks=0;
    long long winterCost=0,reliefCost=0;
    float snow=0,wet=0,soil=.65f,materials=120,stock=120,storage=0,runoff=0;
    Forecast now;
    Impact event;
    deque<Impact> history;
    unordered_map<Key,StreetWeather> streets;
    unordered_map<Id,Plow> fleet;
    unordered_set<Key> evacuate,damaged;
    unordered_set<int> scar;
    map<int,float> fronts;
    Id forestCall=0;
    int forestStep=0;
    Key manualRoad=0;
    int signalBills=-1;
    long long signalCost=0;
    map<Key,int> beds;
    int lockedSeason=-1,lockedTemp=99,climateOffset=0;
    int profile=0;
    float altitude=0;
    static constexpr const char *zones[]={"Умеренный","Континентальный","Морской","Северный","Горный","Тропический","Засушливый","Пустынный"};
    void configure(const Surface &s){
        const int profiles[]={0,3,4,1,2,2,5,7,4,2};
        auto &r=s.region;
        profile=r.kind<10?profiles[r.kind]:r.temperature>16?7:r.temperature>9?5:r.temperature< -8?3:r.mountains>75?4:r.woods<40?6:0;
        climateOffset=r.temperature;
        double sum=0;int count=0;
        for(int i=8;i<512;i+=16)for(int j=8;j<512;j+=16)if(s.at(i,j)>0){sum+=s.at(i,j);++count;}
        altitude=float(sum/max(1,count));
    }
    float phase(int minute)const{
        if(lockedSeason>=0)return lockedSeason*.25f+.04f;
        if(!changing)return .285f;
        int day=minute/1440;
        if(seasonDays)return fmodf((day+minute%1440/1440.f)/(seasonDays*4.f),1.f);
        auto date=life::calendar(day);
        int start=day-date.day+1;
        while(life::calendar(start).month>1)start-=life::calendar(start-1).day;
        return (day-start+minute%1440/1440.f)/life::days(date.year);
    }
    Forecast sample(int minute,int forced=-1)const{
        Forecast q;
        float ph=phase(minute),summer=-cosf(2*pi*(ph-.043f)),daily=-cosf(2*pi*(minute%1440-160)/1440.f);
        q.daylight=12-4*cosf(2*pi*(ph+.027f));
        q.season=int(floorf(ph*4+.34f))%4;
        unsigned r=scramble(seed+minute/360);
        constexpr float amplitude[]={15,19,9,16,13,3,14,12};
        constexpr float diurnal[]={4,5,3,3,4,3,7,9};
        float anomaly=6*(noise(minute/2880.f,float(seed%103))-.5f);
        q.temp=8+climateOffset+amplitude[profile]*summer+diurnal[profile]*daily+anomaly-.0065f*altitude;
        if(profile==0&&q.season==2)q.temp=max(9.f,q.temp);
        int k=r%100;
        q.sky=k<25?Clear:k<47?Partly:k<62?Cloudy:k<70?Drizzle:k<79?Rain:k<83?HeavyRain:k<85?Downpour:
            k<88?Thunder:k<92?Fog:k<94?Hail:Windy;
        if(lockedTemp!=99)q.temp=lockedTemp;
        if(q.temp<=0){
            if(q.sky>=Drizzle&&q.sky<=Thunder)q.sky=k<78?Snow:k<85?HeavySnow:Blizzard;
            else if(k<18)q.sky=Frost;
        }else if(q.temp>22&&k<18)q.sky=Hot;
        if(forced>=0)q.sky=forced;
        if(event.type>=0&&minute>=event.start&&minute<event.end){
            constexpr int overrideSky[]={Downpour,Thunder,Windy,Windy,-1,-1,Clear,Hot,Frost,Blizzard,HeavyRain,-1};
            if(overrideSky[event.type]>=0)q.sky=overrideSky[event.type];
        }
        constexpr float precip[]={0,0,0,.12f,.33f,.62f,.95f,.84f,0,.32f,.78f,1,.69f,0,0,0};
        q.rain=precip[q.sky];
        if((forced>=0||live(minute))&&q.sky>=Snow&&q.sky<=Blizzard)q.temp=min(-1.f,q.temp);
        if(q.sky==Hot)q.temp=forced==Hot||event.type==Heatwave?max(32.f,q.temp+7):q.temp+2*smooth(22,26,q.temp);
        if(q.sky==Frost&&(forced>=0||live(minute)))q.temp=min(-3.f,q.temp-4);
        if(event.type==Freeze&&minute>=event.start&&minute<event.end)q.temp=min(-25.f,q.temp);
        q.cloud=q.sky==Clear||q.sky==Hot?.06f:q.sky==Partly||q.sky==Frost?.38f:q.rain>0?.94f:.82f;
        q.windSpeed=2+(r>>9)%8+q.rain*5;
        if(q.sky==Windy||q.sky==Blizzard||q.sky==Thunder)q.windSpeed+=13;
        q.visibility=q.sky==Fog?.37f:q.sky==Blizzard?.22f:18-15*q.rain-3*q.cloud;
        q.humidity=clamp(35+q.cloud*40+q.rain*28-(q.sky==Hot?22:0)+(q.sky==Fog?30:0),10.f,100.f);
        q.pressure=1028-q.cloud*18-q.windSpeed*.6f;
        if(lockedTemp!=99)q.temp=lockedTemp;
        return q;
    }
    Forecast forecast(int minute)const{
        auto b=sample(minute,forceSky);int boundary=minute/360*360;
        if(forceSky>=0||!boundary||minute-boundary>=90)return b;
        auto a=sample(boundary-1);
        float k=smooth(0,90,minute-boundary);
        auto mix=[&](float x,float y){return x+(y-x)*k;};
        b.temp=mix(a.temp,b.temp);b.rain=mix(a.rain,b.rain);b.windSpeed=mix(a.windSpeed,b.windSpeed);
        b.visibility=mix(a.visibility,b.visibility);b.humidity=mix(a.humidity,b.humidity);
        b.cloud=mix(a.cloud,b.cloud);b.pressure=mix(a.pressure,b.pressure);return b;
    }
    bool live(int t)const{return event.type>=0&&t<event.end;}
    static V middle(const road::Edge &e){return e.at(.5f*(e.path.size()-1));}
    static bool possible(int type){return type>=0&&type<Tsunami;} // river valley, no coastline
    static int forestCell(V p){
        return clamp(int((p.z+2048)/48),0,85)*86+clamp(int((p.x+2048)/48),0,85);
    }
    static V forestCenter(int cell){
        V p{float(cell%86*48-2024),0,float(cell/86*48-2024)};p.y=Surface::height(p.x,p.z);return p;
    }
    void forest(World w,const Surface &s,Expansion &x,civic::Dispatch &d){
        if(fronts.empty()||w.now()<forestStep)return;
        forestStep=w.now()+30;
        if(forestCall&&(!d.calls.count(forestCall)||d.calls.at(forestCall).fire<=0)){
            bool out=d.calls.count(forestCall)&&d.calls.at(forestCall).out>=0;
            for(auto &v:d.journal)if(v.id==forestCall&&v.out>=0)out=true;
            forestCall=0;if(out){fronts.clear();return;}
        }
        if(!live(w.now())||event.type!=Wildfire){fronts.clear();return;}
        if(!forestCall){
            float dist=360;Key id=0;
            for(auto &r:w.g.edges){float m=flat(middle(r)-event.center);if(m<dist){dist=m;id=r.uid;}}
            if(id){
                forestCall=d.report(w,civic::FactoryFire,0,event.severity,0,0,id);
                if(forestCall){auto &call=d.calls.at(forestCall);call.pos=event.center;call.need[civic::Aid]=0;}
            }
        }
        if(forestCall&&d.calls.count(forestCall)&&d.calls.at(forestCall).attack>=0)return;
        unordered_set<int> fuel;
        for(auto &tree:s.trees)fuel.insert(forestCell({tree.placement.x,0,tree.placement.z}));
        for(auto &tree:x.land.trees)fuel.insert(forestCell(tree.p));
        map<int,float> next;
        auto air=unit(wind(event.center,w.now()));
        for(auto &it:fronts){
            int cell=it.first;V here=forestCenter(cell);
            scar.insert(cell);
            for(int offset:{1,-1,86,-86}){
                int dest=cell+offset;if(!fuel.count(dest)||scar.count(dest)||fronts.count(dest))continue;
                V q=forestCenter(dest);if(flat(q-here)>50||flat(q-event.center)>event.radius)continue;
                float breeze=dot(air,unit(q-here))*now.windSpeed*.02f;
                float strength=it.second+(.52f+breeze)-now.humidity*.004f-now.rain*.48f;
                if(strength>.76f)next[dest]=min(1.3f,strength);
            }
            for(auto &b:w.p.places)if(forestCell(b.second.p)==cell&&w.d.lots.count(b.first))
                d.report(w,w.d.lots.at(b.first).industrial()?civic::FactoryFire:civic::HouseFire,b.first,1);
        }
        auto &trees=x.land.trees;
        trees.erase(remove_if(trees.begin(),trees.end(),[&](auto &v){
            if(!fronts.count(forestCell(v.p)))return false;
            --x.land.foliage[utility::cell(v.p)];return true;
        }),trees.end());
        fronts.swap(next);
    }
    void strike(World w,Expansion &x,civic::Dispatch &d,int type,V center,int level){
        if(!possible(type)||live(w.now()))return;
        if(type==Flood)center.x=Surface::river(center.z);
        int radius=type==Drought||type==Heatwave||type==Freeze||type==Snowstorm?6200:140+level*108;
        event={type,w.now(),w.now()+180+120*level,level,0,0,0,0,center,float(radius)};
        auto &c=w.e.council;
        if(type==Wildfire){fronts.clear();fronts[forestCell(center)]=1;forestStep=w.now();forestCall=0;}
        if(type==Drought)soil=.04f;
        if(type==Snowstorm)snow+=7*level;
        x.message(0,0,w.now(),1,string("Чрезвычайная ситуация · ")+disasters[type]);
        for(auto &kv:w.p.places){
            auto k=kv.first;auto &a=kv.second;
            if(!w.d.lots.count(k))continue;
            auto &b=w.d.lots.at(k);float proximity=1-flat(b.center-center)/radius;
            if(proximity<=0||(type==Wildfire&&flat(b.center-center)>45))continue;
            if(type==Flood&&b.center.y>level*3+1)continue;
            if(type>=Drought&&type<=Snowstorm){
                if(type==Drought||type==Snowstorm)continue;
                if((type==Heatwave&&b.meter.ratio(0)>.6f)||(type==Freeze&&x.sites[k].heat>0))continue;
                a.illnessRisk+=level*3;
                if(a.occupied)d.report(w,civic::Sickness,k,level);
                continue;
            }
            int damage=int((level*21+10)*proximity*(c.on(58)?.62f:1.f)*(110-b.condition*.24f)/100);
            if(damage<4)continue;
            int decay=min(b.condition,damage);
            b.condition-=decay;auto &land=d.land[k];land.damage=min(100,land.damage+decay);
            damaged.insert(k);event.buildings++;event.residents+=a.occupied;
            event.loss+=w.e.quote(b).price*decay/100;
            if(land.damage>=30){evacuate.insert(k);a.closed=true;}
            if(type==Wildfire)d.report(w,b.industrial()?civic::FactoryFire:civic::HouseFire,k,level);
            if(damage>12){
                auto id=d.report(w,civic::Industrial,k,level);
                if(id)d.calls.at(id).need[civic::Law]=1;
                if(!b.meter.fault){b.meter.fault=type==Flood?3:type==Slide?2:1;b.normalizeDemand();if(b.meter.fault)d.report(w,civic::UtilityFault,k,level);}
            }
            d.report(w,civic::Rebuild,k,level);
        }
        if(c.on(60))for(auto &h:w.p.families)if(h.count&&evacuate.count(h.home)&&h.id<w.e.budgets.size()&&w.e.afford(250)){
            w.e.transfer(w.e.cash,w.e.budgets[h.id].cash,250,money::PublicCare,h.home);reliefCost+=250;
        }
        for(auto &r:w.g.edges){
            V mid=middle(r);float dist=flat(mid-center);
            if(dist>=radius||(type==Wildfire&&dist>50))continue;
            auto &v=streets[r.uid];
            if(type==Flood){v.flood=max(0.f,level*.46f-max(0.f,mid.y)*.14f);if(v.flood<.32f)continue;}
            if(type==Snowstorm){v.depth+=6*level;continue;}
            if(type>=Drought&&type<=Freeze)continue;
            if(type!=Slide&&type!=Flood&&dist>radius*.61f)continue;
            v.damaged=true;d.pavement[r.uid]=min(d.pavement[r.uid],32.f);
            ++event.roads;event.loss+=int(r.path.size()*21);d.report(w,civic::Repair,0,level,0,0,r.uid);
        }
        history.push_front(event);if(history.size()>160)history.pop_back();
    }
    void warnings(World w,Expansion &x,civic::Dispatch &d){
        if(live(w.now()))return;
        if(event.type>=0){event.type=-1;x.message(0,0,w.now(),1,"Опасность миновала. Продолжается восстановление.");}
        if(manual>=0){int t=manual;manual=-1;warned=-1;strike(w,x,d,t,event.center,severity);return;}
        if(!frequency){warned=-1;return;}
        if(warned>=0){
            if(w.now()>=warningTime){int t=warned;warned=-1;strike(w,x,d,t,event.center,1+scramble(seed+w.p.day())%severity);}
            return;
        }
        if(sinceWarning==w.p.day()||w.g.edges.empty())return;
        sinceWarning=w.p.day();unsigned r=scramble(seed+sinceWarning*17);
        int odds[]={0,1,3,9,23,custom};
        if(int(r%100)>=odds[frequency])return;
        int type=(r>>10)%Tsunami;
        if(now.temp>3&&(type==Snowstorm||type==Freeze))type=Storm;
        if(now.temp<10&&(type==Drought||type==Heatwave||type==Wildfire))type=Flood;
        event.center=middle(w.g.edges[(r>>16)%w.g.edges.size()]);
        int lead=(monitors||w.e.council.on(59))?60:0;
        if(w.e.council.on(56))lead+=45;
        if(type==Quake)lead=min(10,lead);
        if(!lead){strike(w,x,d,type,event.center,1+(r>>20)%severity);return;}
        warned=type;warningTime=w.now()+lead;
        x.message(0,0,w.now(),1,string("Предупреждение · ")+disasters[type]);
    }
    void civil(World w,Expansion &x,civic::Dispatch &d,int minutes){
        monitors=0;capacity=0;beds.clear();protectedPeople=0;
        if(w.e.fund[33])for(Key k:x.byGroup[Monitoring])if(usable(w,k))monitors+=list[project(w,k)].capacity;
        int reserves=w.e.council.on(57)?480:240;
        if(w.e.fund[32])for(Key k:x.byGroup[Defense])if(usable(w,k)){
            int t=project(w,k);
            if(t==EmergencyStock){reserves+=list[t].capacity;continue;}
            if(t>=Relief&&w.d.lots.at(k).meter.ratio(1)>.55f){
                int n=list[t].capacity*w.e.fund[32]/100;
                beds[k]=n;capacity+=n;
            }else if(t<Relief)monitors+=list[t].capacity;
        }
        if(capacity&&stock<reserves&&w.e.spend(6,money::PublicCare,0)){stock=min(float(reserves),stock+10.f);reliefCost+=6;}
        for(auto it=damaged.begin();it!=damaged.end();){
            Key k=*it;
            if(!w.p.places.count(k)||!d.land[k].damage){
                if(evacuate.erase(k)&&w.p.places.count(k))w.p.places.at(k).closed=false;
                it=damaged.erase(it);
            }else ++it;
        }
        w.p.unsafeHomes.clear();
        if(evacuation)w.p.unsafeHomes.insert(evacuate.begin(),evacuate.end());
        if(evacuate.empty())return;
        for(auto &q:w.p.people)if(q.id&&w.p.alive(q.id)){
            Key key=q.moving?q.target:q.where;
            if(beds.count(key)){--beds[key];++protectedPeople;}
        }
        stock=max(0.f,stock-protectedPeople*minutes/1440.f);
        if(!evacuation)return;
        for(auto k:evacuate)if(w.p.places.count(k)){
            w.p.burning.insert(k);auto &a=w.p.places.at(k);Key target=0;float best=1e6f;
            for(auto &it:beds)if(it.second>=max(1,a.occupied)&&!evacuate.count(it.first)&&stock>0){
                auto &b=w.p.places.at(it.first);float dist=flat(a.p-b.p);
                if(dist<best&&w.p.routes.best(w.sim.net,a,b,true)){target=it.first;best=dist;}
            }
            if(target){w.p.refuge[k]=target;beds[target]-=a.occupied;}
        }
    }
    void service(World w,Expansion &x,civic::Dispatch &d,int minutes){
        auto &c=w.e.council;
        int stores=120,dumps=0;
        unordered_set<Id> online;
        for(Key k:x.byGroup[Winter])if(usable(w,k)&&w.e.fund[31]){
            int t=project(w,k);
            if(t==SaltStore){stores+=list[t].capacity;continue;}
            if(t==SnowDump){dumps+=list[t].capacity;continue;}
            int count=min(list[t].capacity,int(w.p.places.at(k).workers.size()));
            for(int i=0;i<count;i++){
                Id id=0;
                for(auto &kv:fleet)if(kv.second.truck.base==k&&kv.second.truck.slot==i){id=kv.first;break;}
                if(!id){
                    id=0x80000000u|++serial;auto &u=fleet[id].truck;
                    u.id=id;u.base=k;u.slot=i;u.model=32+(t==SnowBase?i+1:i);
                }
                online.insert(id);
            }
        }
        if(!online.empty()&&materials<stores&&w.e.spend(3,money::PublicCare,0)){materials=min(float(stores),materials+6);winterCost+=3;}
        if(now.temp>0)storage=max(0.f,storage-now.temp*minutes*.01f);
        unordered_set<Key> busy;
        for(auto &kv:fleet)if(kv.second.road)busy.insert(kv.second.road);
        freeTrucks=0;int searches=0;
        for(auto it=fleet.begin();it!=fleet.end();){
            auto &plow=it->second;auto &u=plow.truck;auto *a=w.agent(u.agent);
            if(!w.p.places.count(u.base)||(!online.count(u.id)&&!a)){
                if(a)a->step=traffic::Done;
                it=fleet.erase(it);continue;
            }
            ++it;
            if(!a&&u.agent){u.agent=0;u.stage=civic::Idle;plow.road=0;}
            if(a){
                if(a->step!=traffic::Parked)continue;
                if(flat(a->p-a->pullOff)>1){
                    auto &lane=w.sim.net.lanes[a->track()];Key road=w.g.edges[lane.edge].uid;
                    bool back=u.stage==civic::Returning;
                    auto trip=d.route(w,0,a->p,back?u.base:0,a->pullOff,road,back?0:plow.road);
                    if(trip)d.drive(w,u,trip,a->pullOff,u.stage,false);
                    continue;
                }
                if(u.stage==civic::Returning){
                    a->step=traffic::Done;u.agent=0;u.stage=civic::Idle;plow.road=0;continue;
                }
                if(u.stage==civic::Outbound){u.stage=civic::Working;plow.until=w.now()+10;continue;}
                if(w.now()<plow.until)continue;
                if(u.stage==civic::Working&&online.count(u.id)&&streets.count(plow.road)){
                    auto &v=streets.at(plow.road);
                    float strength=w.e.fund[31]*.01f*(c.on(51)?1.35f:1)*(c.on(55)?1.25f:1)*u.condition*.01f;
                    float volume=min(v.depth,strength*(u.model==34?24.f:u.model==35?2.f:u.model==38?5.f:12.f));
                    if(u.model==37){volume=min(volume,max(0.f,dumps-storage));storage+=volume;}
                    v.depth-=volume;
                    float applied=min(plow.salt,(u.model==35?9.f:4.f)*(c.on(54)?.5f:1));
                    plow.salt-=applied;v.salt+=applied;v.ice=max(0.f,v.ice-applied*.22f);
                    if(volume>0||applied>0){++cleared;v.cleared=w.now();}
                    u.stage=civic::Hauling;
                }
                auto trip=d.route(w,0,a->p,u.base,{},plow.road);
                if(trip)d.drive(w,u,trip,w.d.lots.at(u.base).local(4,.12f,-7),civic::Returning,false);
                continue;
            }
            if(!online.count(u.id))continue;
            ++freeTrucks;
            if(plow.diesel<22||u.condition<50){
                if(!w.e.spend(95,money::Repairs,u.base))continue;
                winterCost+=95;plow.diesel=100;u.condition=100;
            }
            float fill=min(36-plow.salt,materials);materials-=fill;plow.salt+=fill;
            if(!affected||searches>=4)continue;
            Key best=0;V pos{};float score=-1e9f;
            for(auto &r:w.g.edges){
                auto &v=streets[r.uid];if(busy.count(r.uid)||v.damaged||v.flood>.4f)continue;
                if(u.model==37&&dumps<=storage)continue;
                auto mid=middle(r);bool main=road::types[r.type].lanes>=4;
                if(v.depth<(main&&c.on(53)?.25f:1.f)&&v.ice<.08f)continue;
                float rank=(manualRoad==r.uid?10000.f:0.f)+v.depth+v.ice*6+(main?12:0)+(v.priority?2000:0)-flat(mid-gate(w,u.base))*.008f;
                if(c.on(52)&&road::types[r.type].side>0)rank+=12;
                for(auto &post:d.posts)if(w.d.lots.count(post.first)&&w.d.lots.at(post.first).roadUID==r.uid){rank+=30;break;}
                if(rank>score){best=r.uid;score=rank;pos=mid;}
            }
            if(!best)continue;
            ++searches;
            auto trip=d.route(w,u.base,{},0,pos,0,best);if(!trip)continue;
            int cost=(c.on(55)?35:26)+int(trip.seconds*.05f);
            if(w.e.afford(cost)&&d.drive(w,u,trip,d.curb(w,trip,0),civic::Outbound,false)){
                w.e.spend(cost,money::PublicCare,u.base);winterCost+=cost;--freeTrucks;
                if(manualRoad==best)manualRoad=0;busy.insert(best);plow.road=best;plow.diesel-=min(22.f,4+trip.seconds*.04f);u.condition-=2;
            }
        }
    }
    void display(World w,traffic::Actors &a,const CameraFrame &f,float time,float quality){
        int count=int(now.rain*quality*visuals[0]*2.4f);
        bool flakes=now.snow();
        for(int i=0;i<count;i++){
            unsigned bits=scramble(5432+i);
            float z=3+(bits%260)*.1f,offset=(int((bits>>10)%200)-100)*.01f;
            float y=fmodf((bits>>22)*.01f+time*(flakes?.22f:1.55f),1.f);
            V q=f.eye+f.forward*z+f.right*((offset*f.tx+(y-.5f)*now.windSpeed*.009f)*z)+f.up*((.5f-y)*2*f.ty*z);
            a.face(q,{1,0,0});float r=z*(flakes?.0025f:.00093f);
            a.part({}, {r,flakes?r:z*.022f,r},flakes?V{.87f,.95f,1}:V{.39f,.64f,.82f},19,city::Block,0,now.windSpeed*.016f);
        }
        for(auto &kv:streets){
            auto &state=kv.second;
            if(state.flood<.08f&&!state.damaged&&!layer)continue;
            if(!w.sim.net.lookup.count(kv.first))continue;
            auto &r=w.g.edges[w.sim.net.lookup.at(kv.first)];
            if(flat(middle(r)-f.eye)>1200)continue;
            for(size_t i=1;i<r.path.size();i++){
                auto p=r.path[i-1],q=r.path[i];V delta=q-p;if(flat(delta)<.1f)continue;
                a.face((p+q)*.5f,unit(road::horizontal(delta)));
                float n=layer==1?state.depth/8:layer==2?state.ice:layer==3?state.flood:layer==4?float(state.damaged):0.f;
                if(layer||state.flood>.08f){
                    V color=layer?V{min(1.f,n*2),max(.15f,.8f-n),.29f}:V{.14f,.38f,.51f};
                    a.part({0,.19f+state.flood*.5f,0},{r.frontage()*1.94f,.08f+state.flood,road::len(delta)},color,9,city::Block,0,atan2f(-delta.y,flat(delta)));
                }
                if(state.damaged&&i==r.path.size()/2)a.part({0,.5f,0},{3.2f,.96f,1.3f},{.4f,.31f,.23f},0,city::Crown);
            }
        }
        for(auto &entry:fronts){
            auto pos=forestCenter(entry.first);if(flat(pos-f.eye)>950)continue;
            a.face(pos,{1,0,0});float h=11+4*sinf(time*5+entry.first);
            a.part({0,h*.5f,0},{9,h,7},{1.f,.31f,.04f},19,city::Crown);
            a.part({3,h+4,0},{12,14,13},{.26f,.25f,.24f},0,city::Crown);
        }
        if(live(w.now())&&(event.type==Tornado||event.type==Slide)){
            auto c=event.center;c.y=Surface::height(c.x,c.z);
            for(int i=0;i<32;i++){
                float h=i/32.f,angle=12*h+time*2;
                float r=event.type==Tornado?4+h*h*45:26;
                a.face(c,{1,0,0});bool fire=event.type==Wildfire;
                a.part({cosf(angle)*r,event.type==Tornado?110*h:4+4*sinf(h*26+time),sinf(angle)*r},
                    {7+h*4,11,7+h*4},fire?V{1,.26f,.05f}:V{.41f,.39f,.37f},fire?19:0,city::Crown);
            }
        }
    }
    void tick(World w,Expansion &x,utility::System &net,civic::Dispatch &d){
        if(last>=0&&w.now()-last<5&&manual<0)return;
        int dt=last<0?5:clamp(w.now()-last,0,60);last=w.now();
        float hours=dt/60.f;int old=now.sky;
        warnings(w,x,d);now=forecast(last);x.temperature=int(roundf(now.temp));
        if((old!=now.sky)&&(now.severe()||now.sky==Hot||now.sky==Snow||now.sky==Frost))
            x.message(0,0,w.now(),1,string("Метеосводка · ")+skies[now.sky]+", "+to_string(x.temperature)+" °C");
        float fall=now.snow()?now.rain*hours*3:0,rain=now.snow()?0:now.rain;
        float melt=max(0.f,now.temp)*hours*(.052f+.04f*(1-now.cloud));
        runoff=min(snow,melt)+rain*hours;snow=clamp(snow+fall-melt,0.f,180.f);
        wet=clamp(wet+runoff-hours*(.08f+max(0.f,now.temp)*.012f),0.f,1.f);
        soil=clamp(soil+(runoff*.025f-hours*(.001f+max(0.f,now.temp)*.00016f)),0.f,1.f);
        net.windFactor=clamp(now.windSpeed/8.f,.2f,1.3f);net.solarFactor=1-now.cloud*.8f;
        net.cooling=1+max(0.f,now.temp-23)*.034f+max(0.f,1-now.temp)*.009f;
        net.thirst=1+max(0.f,now.temp-20)*.021f;net.waterFactor=.62f+min(.38f,soil);
        net.stormFlow=rain*.27f;
        w.market.harvest=(now.season==0?.36f:now.season==2?1.26f:1.f)*(.5f+min(.55f,soil))*(now.severe()?.6f:1.f);
        x.transit.groundAir=now.visibility<.8f||now.windSpeed>21;x.transit.groundSea=now.windSpeed>18;
        x.transit.roadWeather=now.grip();
        w.p.walkPenalty=1+now.rain*.92f+max(0.f,-now.temp)*.03f;
        w.sim.night=net.darkness>.55f;auto &c=w.e.council;
        w.sim.adaptive=c.on(47);w.sim.priorityLights=c.on(46);w.sim.fastUnits=c.on(50);
        auto &network=w.sim.net;
        for(size_t j=0;j<network.nodes.size();j++){
            auto &node=network.nodes[j];node.transitPhase=-1;
            node.wave=c.on(48)?fmodf((2048-w.g.nodes[j].p.x)/13.89f,node.period()):0;
            if(!w.e.fund[36])node.powered=false;
        }
        if(signalBills!=last/1440){
            signalBills=last/1440;
            long long bill=count_if(network.nodes.begin(),network.nodes.end(),[](auto &n){return n.signal;})*w.e.fund[36]/25;
            if(bill&&w.e.spend(bill,money::Maintenance,0))signalCost+=bill;
        }
        for(auto &vehicle:x.transit.cars){
            if(!x.transit.lines.count(vehicle.line))continue;
            auto &l=x.transit.lines.at(vehicle.line);
            if(l.mode!=1||vehicle.leg<0||size_t(vehicle.leg)>=l.legs.size())continue;
            auto &path=l.legs[vehicle.leg];V p=path.pos(vehicle.distance);
            for(auto &lane:network.lanes)if(lane.rails&&flat(lane.pos(lane.length())-p)<45)
                network.nodes[lane.to].transitPhase=lane.phase;
        }
        unordered_map<Key,float> drain;
        for(Key k:x.byGroup[Drainage])if(usable(w,k))
            drain[w.d.lots.at(k).roadUID]+=list[project(w,k)].capacity*.003f;
        affected=0;
        for(auto it=streets.begin();it!=streets.end();)if(!network.lookup.count(it->first))it=streets.erase(it);else ++it;
        for(auto &r:w.g.edges){
            auto &v=streets[r.uid];auto pos=middle(r);
            v.depth=clamp(v.depth+fall-melt,0.f,180.f);
            v.salt=max(0.f,v.salt-hours*(.4f+rain));
            v.ice=clamp(v.ice+hours*(now.temp<0?(wet+min(1.f,v.depth))*.21f:-.5f)-v.salt*hours*.18f,0.f,1.f);
            float pool=pos.y<4?runoff*.24f:runoff*.048f;
            v.flood=clamp(v.flood+pool-hours*(.11f+drain[r.uid]),0.f,2.f);
            if(v.damaged&&d.pavement[r.uid]>=98)v.damaged=false;
            if(v.depth>=.25f||v.ice>.08f)++affected;
        }
        for(auto &lane:network.lanes){
            auto &r=w.g.edges[lane.edge];auto &v=streets.at(r.uid);
            float factor=1-min(.6f,v.depth*.034f+v.ice*.31f+v.flood*.38f);
            if(live(last)&&c.on(49)&&flat(middle(r)-event.center)<event.radius)factor*=.65f;
            lane.hazard=clamp(factor*now.grip(),.22f,1.f);
            lane.closed=v.flood>.45f;
        }
        if(affected||!fleet.empty()||!x.byGroup[Winter].empty())service(w,x,d,dt);
        civil(w,x,d,dt);
    }
};
}
