#pragma once
#include "Zoning.hpp"
#include "UtilityTypes.hpp"
#include "CivicTypes.hpp"
#include "ExpansionTypes.hpp"

namespace ca::city {
using zone::Use;
using zone::Grid;
using zone::Plot;
using zone::State;
enum class Phase:int {Waiting,SiteWork,Base,Frame,Finish,Ready};
inline constexpr const char *phases[]={"Ожидает застройки","Подготовка участка","Фундамент","Каркас","Отделка","Готово"};
enum Kind {Bungalow,Family,Cottage,Rowhouse,LowFlat,Apartment,HighFlat,Condo,Economy,
           Store,Market,Cafe,Restaurant,Mall,Gallery,Workshop,Plant,Factory,Warehouse,Hangar,Works,
           Studio,Business,Campus,HighOffice,GlassTower,Hybrid,Count};
inline constexpr const char *parkingNames[]={"","Стоянка «Площадь»","Гаражи «Створ»","Подземный «Ярус»"};
struct Design {Use use;const char *title;int floors;};
inline constexpr Design types[]={
    {Use::House,"Одноэтажный дом",1},{Use::House,"Двухэтажный дом",2},{Use::House,"Коттедж",2},
    {Use::Row,"Таунхаус",2},{Use::Midrise,"Малоэтажный дом",3},{Use::Midrise,"Жилой дом",6},
    {Use::Tower,"Жилая башня",13},{Use::Tower,"Жилой небоскрёб",27},{Use::Affordable,"Доступное жильё",8},
    {Use::Shop,"Магазин",1},{Use::Shop,"Супермаркет",1},{Use::Shop,"Кафе",1},{Use::Shop,"Ресторан",2},
    {Use::Mall,"Торговый центр",3},{Use::Mall,"Торговая галерея",5},
    {Use::Industry,"Мастерская",1},{Use::Industry,"Завод",2},{Use::Industry,"Фабрика",3},
    {Use::Industry,"Склад",1},{Use::Industry,"Ангар",1},{Use::Industry,"Промкомплекс",3},
    {Use::Office,"Малый офис",3},{Use::Office,"Бизнес-центр",6},{Use::Office,"Офисный кампус",5},
    {Use::HighOffice,"Офисная башня",15},{Use::HighOffice,"Стеклянный небоскрёб",30},
    {Use::Mixed,"Дом с торговым этажом",5}
};
inline constexpr int category(int id){
    return id>=2000?6:id>=1000?3:int(zone::catalog[int(types[id/4].use)].sector);
}
inline int modelFor(int i){
    auto &spec=metro::list[i];
    int kind=spec.group==metro::Retail||spec.group==metro::Auto?Market:spec.jobs==0?Store:spec.jobs>=12||metro::depot(i)?Plant:Workshop;
    return kind*4+i%4;
}
static_assert(sizeof(types)/sizeof(*types)==Count);
inline constexpr const char *series[]={"Берег","Север","Маяк","Сады"};
struct Production {zone::Specialization specialization=zone::Specialization::General; int recipe=-1;};
inline int plotSize(Kind kind){
    if(kind==Bungalow||kind==Store||kind==Cafe||kind==Rowhouse||kind==Workshop)return 1;
    return kind==Plant||kind==Works||kind==Campus||kind==GlassTower||kind==Mall||kind==Condo||kind==Factory?3:2;
}
struct Site {
    zone::Blueprint design;
    uint64_t key=0,roadUID=0,frontageKey=0;
    V threshold{},streetGate{};
    vector<uint64_t> land;
    Use use=Use::Vacant;
    Kind kind=Bungalow;
    int style=0,level=1,condition=80;
    V center{},across{},back{};
    float width=0,depth=0,low=0,base=0,progress=0;
    Phase phase=Phase::Waiting;
    Production production{};
    utility::Meter meter{};
    struct Demand {bool power,water,sewer,internet,heat;};
    Demand demand()const{
        int t=design.project,p=design.plant;
        if(p>=0&&p<utility::Count){
            const auto &spec=utility::catalog[p];
            return {spec.power>0,spec.water>0,spec.water>0,false,false};
        }
        if(design.parking)return {true,false,false,false,false};
        if(t<0||t>=metro::Count)return {true,true,true,true,true};
        if(metro::generationOf(t)||t==metro::Relay||t==metro::FiberNode||
           t==metro::Hub||t==metro::Exchange)return {true,false,false,false,false};
        switch(t){
            case metro::Stop:case metro::TramStop:case metro::TaxiRank:
            case metro::Platform:case metro::Bay:case metro::Mailbox:
            case metro::Park:case metro::Square:case metro::Court:
                return {false,false,false,false,false};
            case metro::Shelter:case metro::Locker:case metro::Charger:
            case metro::SurfaceStop:case metro::Apron:case metro::Jetway:
            case metro::WeatherStation:case metro::WaterGauge:case metro::Seismograph:
            case metro::Inlet:case metro::StormPump:case metro::Channel:
                return {true,false,false,false,false};
            case metro::Data:case metro::Cloud:case metro::Server:
                return {true,false,false,true,false}; // air cooling
            case metro::AI:case metro::Super:case metro::Lab:
                return {true,true,true,true,false}; // water cooling
            default:return {true,true,true,true,metro::list[t].group!=metro::Heat};
        }
    }
    void normalizeDemand(){
        auto d=demand();bool needs[]={d.power,d.water,d.sewer};
        for(int i=0;i<3;i++)if(!needs[i]){
            meter.need[i]=meter.got[i]=0;
            if(design.plant<0&&meter.fault==i+1)meter.fault=0;
        }
        if(!d.water)meter.quality=1;
        if(!d.sewer)meter.pending=0;
    }
    bool blackout=false;
    bool municipal=false,paid=false;
    int overlay=-1,amenity=0,internet=0;float areaYield=0,rotor=0;V sourcePoint{};
    int tile()const{return zone::bucket(center,128);}
    V point(float x,float y,float z)const{return center+across*x+back*z+V{0,y,0};}
    bool industrial()const{return use==Use::Industry;}
    bool shop()const{return use==Use::Shop||use==Use::Mall||use==Use::Mixed;}
    bool office()const{return use==Use::Office||use==Use::HighOffice;}
    bool home()const{return kind<=Rowhouse;}
    int floors()const{
        if(design.parking||design.plant>=0||design.civic>=0)return 1;
        int n=types[kind].floors;
        if(min(width,depth)<=8&&n>=12)return 10+style+(level-1)/2;
        return n+(n>=3?style+(level-1)/2:0);
    }
    float story()const{return industrial()?5.6f:office()?3.85f:shop()&&use!=Use::Mixed?4.15f:3.15f;}
    float height()const{return design.civic>=0?19:utility::turbine(design.plant)?utility::hub(design.plant)*1.5f:design.plant>=0?18:story()*floors();}
    float span()const{return min(width-1.8f,width*(.72f+.035f*style));}
    float length()const{return min(depth-2.25f,depth*(.57f+.04f*((style+2)%4)));}
    float setback()const{return design.project>=0?-depth*.2f:design.civic>=0?-4.f:design.plant>=0?-5.f:-.5f*depth+(depth-length())*.65f;}
    int bays()const{
        if(design.civic>=0)return width>=22&&depth>=22?3:0;
        if(design.parking)return 7;
        return width>=16&&depth*.5f+setback()>=5.15f&&key==frontageKey?int(width*.37f/2.48f):0;
    }
    V facing()const{
        V dir=back;for(int i=0;i<design.rotation;i++)dir=road::side(dir)*(-1);
        return dir;
    }
    V local(float x,float y,float z)const{
        V f=facing();return center-road::side(f)*x+f*z+V{0,y,0};
    }
    V stall(int j)const{return local((j-3)*2.95f,design.parking==3?-3.85f:.07f,7.f);}
    V ramp()const{return local(0,.08f,-10.5f);}
    int area()const{return int(land.size())*64;}
    int units(bool residential)const{
        if(design.project>=0)return residential?0:metro::list[design.project].jobs;
        if(design.civic>=0)return residential?0:civic::catalog[design.civic].jobs;
        if(design.plant>=0)return residential?0:utility::catalog[design.plant].jobs;
        if(design.parking)return 0;
        int n=floors();
        if(use==Use::Mixed)n=residential?n-1:1;
        else if((kind<=Economy)!=residential)return 0;
        float space=span()*length()*n*(.74f+.045f*(level-1));
        int baseUnits=max(1,int(space/(residential?28.f:(industrial()?46.f:16.f))));
        return baseUnits+(level-1);
    }
    V entrance()const{
        V d=back;for(int i=0;i<design.rotation;i++)d=road::side(d)*(-1);
        if(design.civic>=0)return local(-5,.07f,-4.75f);
        if(design.recipe==11)return local(-width*.18f,.1f,2-.27f*depth-.18f);
        if(design.recipe>=0&&design.recipe<=10)return local(-width/3,.09f,-depth*.30f);
        if(design.project>=0)return local(0,.08f,-depth*.2f-.18f);
        return center+d*(setback()-.14f);
    }
    float seconds()const{return 5.f+min(15.f,.36f*floors()+.3f*land.size());}
    float frameHeight()const{
        return phase==Phase::SiteWork?.35f:phase==Phase::Base?.8f:phase==Phase::Frame?height()*.58f:height();
    }
    zone::Box bounds()const{return {center,across,width*.5f-.12f,depth*.5f-.12f};}
    State state()const{return phase==Phase::Waiting?State::Planned:phase==Phase::Ready?State::Complete:State::Building;}
};
inline Kind pickKind(Use use,int cols,int rows,uint32_t seed){
    bool large=cols>=2&&rows>=2;
    switch(use){
        case Use::House:return Kind(seed%(large?3:2));
        case Use::Row:return Rowhouse;
        case Use::Midrise:return large&&seed%2?Apartment:LowFlat;
        case Use::Tower:return large&&seed%2?Condo:HighFlat;
        case Use::Affordable:return Economy;
        case Use::Shop:return large?Kind(Store+seed%4):(seed%2?Cafe:Store);
        case Use::Mall:return seed%2?Mall:Gallery;
        case Use::Industry:return large?Kind(Workshop+seed%6):Workshop;
        case Use::Office:return large?Kind(Studio+seed%3):Studio;
        case Use::HighOffice:return large&&seed%2?GlassTower:HighOffice;
        case Use::Mixed:return Hybrid;
        default:return Count;
    }
}
inline int market(Use u){
    switch(u){
        case Use::House:case Use::Row:return 0;
        case Use::Tower:return 2;
        case Use::Shop:case Use::Mall:return 3;
        case Use::Industry:return 4;
        case Use::Office:case Use::HighOffice:return 5;
        default:return 1;
    }
}
struct District {
    array<int,6> pressure{100,100,100,100,100,100};
    array<float,6> credit{};
    unordered_map<uint64_t,Site> lots;
    unordered_map<int,unordered_set<uint64_t>> tiles;
    unordered_set<int> dirty;
    uint64_t seen=0;
    uint64_t generation=0;
    deque<uint64_t> pending;
    vector<uint64_t> active;
    float demand=0;
    function<bool(Site&)> finance;
    function<int(const Site&)> specialization;
    static constexpr size_t limit=12;
    uint32_t rebuilds=0;
    void mark(Grid &grid,const Site &a){
        for(auto k:a.land){
            auto f=grid.byKey.find(k);if(f!=grid.byKey.end())grid.plots[f->second].state=a.state();
        }
        dirty.insert(a.tile());
    }
    bool fits(const Grid &z,const Site &a)const{
        if(!z.byKey.count(a.key))return false;
        if(a.key!=a.frontageKey)return false;
        for(uint64_t k=a.frontageKey;k<=a.key;k++){
            auto node=z.byKey.find(k);
            if(node==z.byKey.end()||!z.available(node->second)||
               z.plots[node->second].roadUID!=z.plots[z.byKey.at(a.key)].roadUID)return false;
        }
        for(size_t i=0;i<a.land.size();i++){
            auto f=z.byKey.find(a.land[i]);
            if(f==z.byKey.end()||!z.available(f->second))return false;
            auto &p=z.plots[f->second];
            if(!(z.plan(p.key)==a.design)||p.use!=a.use||p.roadUID!=z.plots[z.byKey.at(a.key)].roadUID)return false;
            int cols=int(a.width/8);
            V expected=a.center;
            V axis=p.axis;
            expected=expected+axis*(float(i%cols)*8+4-a.width*.5f)+a.back*(float(i/cols)*8+4-a.depth*.5f);
            if(road::flat(expected-p.center)>.06f||fabsf(dot(a.across,axis))<.99999f)return false;
        }
        return true;
    }
    Site allocate(const Surface &s,Grid &z,int first,const unordered_set<uint64_t> &taken,const zone::Blueprint *manual=nullptr)const{
        const Plot &p=z.plots[first];
        Site a;a.key=p.key;a.roadUID=p.roadUID;a.use=p.use;
        if(p.depth!=1||!p.roadUID)return a;
        a.design=manual?*manual:z.plan(a.key);
        if(a.design.model>=0)a.use=types[a.design.model/4].use;
        uint32_t seed=scramble(uint32_t(p.key>>24)*467u+uint32_t(p.key));
        a.back=road::side(p.axis)*(p.bank?1.f:-1.f);
        a.across={a.back.z,0,-a.back.x};
        int cols=0,rows=0;
        bool small=p.use==Use::House||p.use==Use::Shop||p.use==Use::Row;
        int wantW=small?2+int(seed%2):3+int(seed%2);
        int wantD=small?2+int((seed>>2)%2):3+int((seed>>2)%3);
        if(a.design.model>=0)wantW=wantD=plotSize(Kind(a.design.model/4));
        auto cell=[&](int x,int y){return p.key+uint64_t(x*16+y);};
        float lo=1.e6f,hi=-1.e6f;
        for(int y=0;y<wantD&&y+p.depth<=6;y++){
            int x=0;float top=hi,bottom=lo;
            for(;x<(y?cols:wantW);x++){
                uint64_t k=cell(x,y);auto found=z.byKey.find(k);
                if(found==z.byKey.end()||taken.count(k)||!z.available(found->second))break;
                const auto &b=z.plots[found->second];
                if(manual?(b.use!=Use::Vacant||b.state!=State::Unbuilt):(b.use!=p.use||!(z.plan(b.key)==a.design)))break;
                if(b.roadUID!=p.roadUID||dot(p.axis,b.axis)<.99999f||
                   road::flat(b.center-(p.center+p.axis*(8.f*x)+a.back*(8.f*y)))>.04f)break;
                float l=bottom,h=top;
                for(int u=-1;u<=1;u++)for(int v=-1;v<=1;v++){
                    V q=b.center+p.axis*(4.f*u)+a.back*(4.f*v);
                    float value=s.ground(q.x,q.z);h=max(h,value);l=min(l,value);
                }
                if(h-l>3.25f)break;
                top=h;bottom=l;
            }
            if(!x||(y&&x!=cols))break;
            hi=top;lo=bottom;cols=x;rows++;
            for(int n=0;n<cols;n++)a.land.push_back(cell(n,y));
        }
        if(a.design.model>=0&&(cols!=wantW||rows!=wantD)){a.land.clear();return a;}
        a.width=cols*8;a.depth=rows*8;
        a.low=lo;a.base=hi+.18f;
        a.center=p.center+p.axis*(a.width*.5f-4)+a.back*(a.depth*.5f-4);
        a.center.y=a.base;
        a.kind=pickKind(a.use,cols,rows,seed>>5);
        a.style=int((seed>>11)%4);
        if(a.design.model>=0){a.kind=Kind(a.design.model/4);a.style=a.design.model%4;}
        if(a.industrial()&&a.design.project<0&&!a.design.parking&&a.design.plant<0&&a.design.civic<0){
            a.production.recipe=a.design.recipe;
            if(a.production.recipe<0){
                constexpr int defaults[]={23,17,13,trade::stores+6,trade::stores,30};
                a.production.recipe=defaults[a.kind-Workshop];
            }
        }
        a.frontageKey=p.key-uint64_t(p.depth-1);
        a.threshold=a.entrance();
        const Plot &firstRow=z.plots[z.byKey.at(a.frontageKey)];
        a.streetGate=road::onGround(s,firstRow.center+p.axis*(a.width*.5f-4)-a.back*4.22f);
        return a;
    }
    // Only an explicit transaction may retire a built property on street edits.
    vector<uint64_t> conflicts(const road::Editor &r)const{
        vector<uint64_t> result;
        for(auto &it:lots){
            auto &b=it.second;if(b.phase==Phase::Waiting&&!b.paid)continue;
            V dir=b.back;for(int j=0;j<b.design.rotation;j++)dir=road::side(dir)*(-1);
            zone::Box footprint{b.center+dir*(b.setback()+b.length()*.5f),road::side(dir),b.span()*.5f,b.length()*.5f};
            auto intersects=[&](const road::Path &path,int kind){
                for(size_t i=1;i<path.size();i++){
                    V q=(path[i]+path[i-1])*.5f,d=road::horizontal(path[i]-path[i-1]);
                    if(q.y<b.low-3||q.y>b.base+b.height()+3)continue;
                    if(zone::overlap(footprint,{q,unit(d),road::flat(d)*.5f,road::types[kind].width*.5f}))return true;
                }
                return false;
            };
            if(r.mode==road::Remove)continue;
            bool hit=r.links.empty()&&intersects(r.draft,r.kind);
            for(auto &l:r.links)hit|=intersects(l.path,l.type);
            if(hit)result.push_back(b.key);
        }
        return result;
    }
    void retire(Grid &z,uint64_t k){
        auto it=lots.find(k);if(it==lots.end())return;
        int t=it->second.tile();dirty.insert(t);tiles[t].erase(k);
        auto &a=it->second;
        unordered_set<uint64_t> cleared(a.land.begin(),a.land.end());
        z.nearby(a.center,hypotf(a.width,a.depth)*.5f+6,[&](int i){
            if(zone::overlap(a.bounds(),zone::box(z.plots[i])))cleared.insert(z.plots[i].key);
        });
        for(auto id:cleared){
            z.write(id,Use::Vacant);z.plans.erase(id);
            if(z.byKey.count(id))z.plots[z.byKey.at(id)].state=State::Unbuilt;
        }
        // Old undo records must never repaint a retired parcel.
        auto prune=[&](auto &v){v.erase(remove_if(v.begin(),v.end(),[&](auto &r){return cleared.count(r.first);}),v.end());};
        for(auto &stack:{&z.history,&z.future})for(auto &r:*stack){prune(r.previous);prune(r.plans);}
        active.erase(remove(active.begin(),active.end(),k),active.end());
        pending.erase(remove(pending.begin(),pending.end(),k),pending.end());
        lots.erase(it);++generation;++z.revision;
    }
    void reconcile(const Surface &s,Grid &z,const road::Graph *network=nullptr){
        if(seen==z.revision)return;
        seen=z.revision;
        ++generation;
        unordered_set<uint64_t> taken;
        for(auto &p:z.plots)p.state=State::Unbuilt;
        // Index road samples once per network edit, not once per existing property.
        struct Span {const road::Edge *edge;V v,w;};
        unordered_map<int,vector<Span>> streets;
        if(network)for(auto &e:network->edges)if(zone::accessible(e)){
            for(size_t i=1;i<e.path.size();i++){
                V v=e.path[i-1],w=e.path[i];
                int n=max(1,int(ceilf(road::flat(w-v)/12)));
                for(int j=0;j<n;j++)streets[zone::bucket(v+(w-v)*((j+.5f)/n),64)].push_back({&e,v,w});
            }
        }
        for(auto &entry:lots){
            Site &a=entry.second;
            if(a.phase!=Phase::Waiting||a.paid){
                if(network){
                    a.roadUID=0;float best=6;
                    int bucket=zone::bucket(a.streetGate,64);
                    for(int dz=-1;dz<=1;dz++)for(int dx=-1;dx<=1;dx++){
                        auto found=streets.find(bucket+dz*64+dx);if(found==streets.end())continue;
                        for(auto &span:found->second){
                            auto &e=*span.edge;V v=span.v,w=span.w;
                            V q=v+(w-v)*road::fraction(a.streetGate,v,w);
                            float score=fabsf(road::flat(a.streetGate-q)-e.frontage())+fabsf(a.streetGate.y-q.y);
                            if(score<best&&dot(a.center-q,unit(road::horizontal(a.center-a.streetGate)))>0){best=score;a.roadUID=e.uid;}
                        }
                    }
                }
                for(auto k:a.land)taken.insert(k);
                z.nearby(a.center,hypotf(a.width,a.depth)*.5f+6,[&](int i){
                    auto &p=z.plots[i];if(!zone::overlap(a.bounds(),zone::box(p)))return;
                    taken.insert(p.key);p.state=a.state();
                });
            }
        }
        for(auto it=lots.begin();it!=lots.end();){
            auto &a=it->second;
            if(a.phase!=Phase::Waiting||a.paid){++it;continue;}
            if(any_of(a.land.begin(),a.land.end(),[&](auto k){return taken.count(k);})||!fits(z,a)){
                dirty.insert(a.tile());tiles[a.tile()].erase(a.key);
                it=lots.erase(it);continue;
            }
            a.roadUID=z.plots[z.byKey.at(a.key)].roadUID;
            for(uint64_t k:a.land){taken.insert(k);z.plots[z.byKey.at(k)].state=a.state();}
            ++it;
        }
        auto stale=[&](uint64_t k){return !lots.count(k);};
        active.erase(remove_if(active.begin(),active.end(),stale),active.end());
        pending.erase(remove_if(pending.begin(),pending.end(),stale),pending.end());
        for(size_t i=0;i<z.plots.size();i++){
            const auto &p=z.plots[i];
            if(p.use==Use::Vacant||taken.count(p.key)||!z.available(int(i)))continue;
            Site a=allocate(s,z,int(i),taken);if(a.land.empty())continue;
            // Break runs of the same facade along a block.
            for(int d=1;a.design.model<0&&d<=min(4,p.column);d++){
                auto other=lots.find(p.key-d*16);
                if(other==lots.end())continue;
                if(other->second.kind==a.kind&&a.style==other->second.style)a.style=(a.style+1)%4;
                break;
            }
            if(a.industrial()&&a.design.model<0&&specialization)a.production.recipe=specialization(a);
            a.threshold=a.entrance();
            for(auto key:a.land){taken.insert(key);z.plots[z.byKey.at(key)].state=State::Planned;}
            pending.push_back(a.key);tiles[a.tile()].insert(a.key);lots.emplace(p.key,std::move(a));
        }
    }
    void advance(Grid &z,float dt){
        if(dt<=0)return;
        // Direct orders skip market throttling. Rotate blocked parcels fairly.
        demand=min(1.f,demand+dt*3.25f);
        for(int i=0;i<6;i++)credit[i]=min(1.f,credit[i]+dt*pressure[i]*.033f);
        if(active.size()<limit&&demand>=1){
            for(size_t n=min<size_t>(48,pending.size());n>0;--n){
                auto key=pending.front();pending.pop_front();
                Site &a=lots.at(key);int group=market(a.use);
                if(!a.roadUID||(!a.paid&&(!a.design.anchor||finance)&&(pressure[group]==0||credit[group]<1))||(!a.paid&&finance&&!finance(a))){
                    pending.push_back(key);continue;
                }
                credit[group]=0;a.phase=Phase::SiteWork;active.push_back(key);mark(z,a);demand=0;
                break;
            }
        }
        for(size_t i=0;i<active.size();){
            auto &a=lots.at(active[i]);a.progress+=dt/a.seconds();
            Phase next=a.progress<.13f?Phase::SiteWork:a.progress<.28f?Phase::Base:
                a.progress<.72f?Phase::Frame:a.progress<1?Phase::Finish:Phase::Ready;
            if(a.phase!=next){a.phase=next;mark(z,a);}
            if(next==Phase::Ready){++generation;active[i]=active.back();active.pop_back();}
            else ++i;
        }
    }
    bool demolish(Grid &z,uint64_t key){
        auto it=lots.find(key);if(it==lots.end()||it->second.phase==Phase::Waiting)return false;
        retire(z,key);return true;
    }
    bool upgrade(Grid &z,uint64_t key){
        auto it=lots.find(key);if(it==lots.end()||active.size()>=limit)return false;
        auto &a=it->second;
        if(a.level>=5||a.phase!=Phase::Ready)return false;
        ++generation;++a.level;a.condition+=5;a.phase=Phase::Frame;a.progress=.34f;active.push_back(key);mark(z,a);return true;
    }
    uint64_t pick(const CameraFrame &f,float x,float y,const Surface &s)const{
        V ray=unit(f.forward+f.right*((2*x-1)*f.tx)+f.up*((1-2*y)*f.ty));
        auto hit=road::pick(s,f,x,y);
        float best=hit?road::len(*hit-f.eye)+.45f:12000.f;uint64_t result=0;
        for(auto &pair:lots){
            const Site &a=pair.second;if(a.phase==Phase::Waiting)continue;
            V delta=f.eye-a.center;float start=0,stop=best;
            auto slab=[&](V axis,float lo,float hi){
                float w=dot(ray,axis),d=dot(delta,axis);
                if(fabsf(w)<1e-6f)return d>=lo&&d<=hi;
                float t=(lo-d)/w,u=(hi-d)/w;if(t>u)swap(t,u);
                start=max(start,t);stop=min(stop,u);return start<=stop;
            };
            bool ready=a.phase==Phase::Ready;
            float half=ready?a.span()*.5f:a.width*.5f;
            V facing=a.back;
            for(int i=0;i<a.design.rotation;i++)facing=road::side(facing)*(-1);
            if(slab(road::side(facing),-half,half)&&slab(facing,ready?a.setback():-a.depth*.5f,ready?a.setback()+a.length():a.depth*.5f)
               &&slab({0,1,0},a.low-a.base,a.frameHeight()+(a.home()?1.7f:.7f))){
                best=start;result=a.key;
            }
        }
        return result;
    }
};
struct Placement {
    zone::Blueprint choice{0,0,0,0};
    Site preview;
    bool active=false,valid=false,pointed=false;
    V last{};
    const char *reason="Коснитесь земли у улицы";
    Site sample()const{
        Site a;a.kind=Kind(choice.model/4);a.style=choice.model%4;a.use=types[a.kind].use;
        a.design=choice;a.production.recipe=choice.recipe;a.width=a.depth=plotSize(a.kind)*8;
        a.phase=Phase::Ready;a.across={1,0,0};a.back={0,0,1};a.low=-.1f;
        return a;
    }
    void aim(V q,const Surface &s,Grid &z,const District &district,const road::Graph &graph){
        last=q;pointed=true;valid=false;preview=sample();preview.center=road::onGround(s,q);
        preview.center.y+=.2f;preview.base=preview.center.y;preview.low=preview.base-.25f;
        int i=z.pick(q);
        if(i<0){reason="Нет доступа к автомобильной дороге";return;}
        auto &p=z.plots[i];
        if(p.use!=Use::Vacant||p.state!=State::Unbuilt){reason="Участок занят. Сначала сотрите зону";return;}
        int n=plotSize(preview.kind);
        if(p.depth>n){reason="Нет доступа к автомобильной дороге";return;}
        for(int dy=0;dy<n&&dy<p.depth;dy++)for(int dx=0;dx<n&&dx<=p.column;dx++){
            auto it=z.byKey.find(p.key-dy-dx*16);if(it==z.byKey.end())continue;
            choice.anchor=it->first;
            auto candidate=district.allocate(s,z,it->second,{},&choice);
            if(candidate.land.empty()||find(candidate.land.begin(),candidate.land.end(),p.key)==candidate.land.end())continue;
            preview=std::move(candidate);preview.phase=Phase::Ready;
            if(!utility::allowed(choice.plant,preview.center,s)){reason=choice.plant==utility::GridGate?"Нужна граница карты · до 148 м":"Нужен подходящий берег водоёма";return;}
            if(choice.rotation&&(preview.design.parking||preview.industrial()||preview.bays())){
                V gate=preview.center-preview.facing()*(preview.depth*.5f);
                auto near=graph.closest(gate,20,true);
                if(near.index<0||!zone::accessible(graph.edges[near.index])||
                   fabsf(road::flat(near.p-gate)-graph.edges[near.index].frontage())>2||
                   dot(unit(road::horizontal(gate-near.p)),preview.facing())<.85f){
                    reason="Нет доступа к автомобильной дороге";return;
                }
                preview.streetGate=road::onGround(s,gate);preview.roadUID=graph.edges[near.index].uid;
            }
            valid=true;reason="Можно строить · подтвердите";return;
        }
        if(p.depth>1){reason="Нет доступа к автомобильной дороге";return;}
        reason=n==3?"Нужны 3 × 3 свободные клетки на ровной земле":n==2?"Нужны 2 × 2 свободные клетки на ровной земле":"Недоступный участок";
    }
    bool commit(Grid &z){
        if(!valid||!preview.roadUID||preview.key!=preview.frontageKey)return false;
        z.selectTool(zone::Single);z.setUse(preview.use);z.selected=choice;
        for(auto key:preview.land){
            auto i=z.byKey.find(key);
            if(i==z.byKey.end()||!z.available(i->second)||z.plots[i->second].state!=State::Unbuilt||z.plots[i->second].use!=Use::Vacant){z.clear();z.selected={};return false;}
            z.choose(i->second);
        }
        bool result=z.apply();z.selected={};valid=false;pointed=false;return result;
    }
};

}
