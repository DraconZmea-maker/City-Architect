#pragma once
#include "Roads.hpp"
#include <unordered_map>
#include <unordered_set>
#include <queue>
namespace ca::zone {
using road::flat;
using road::side;
enum class Use:uint8_t {Vacant,House,Midrise,Tower,Row,Affordable,Shop,Mall,Industry,Office,HighOffice,Mixed};
enum class Sector:uint8_t {None,Housing,Commerce,Factory,Business,Multi};
enum class State:uint8_t {Unbuilt,Planned,Building,Complete,Occupied,Abandoned};
enum class Specialization:uint8_t {General,Resource,Processing};
enum Tool {Single,Brush,Rectangle,Block,Frontage};
struct Category {
    const char *name,*detail;
    Sector sector;
    uint8_t density;
    V color;
};
inline constexpr Category catalog[]={
    {"Без зоны","Свободный участок",Sector::None,0,{.72f,.86f,.89f}},
    {"Частные дома","Малоэтажное жильё с собственным двором",Sector::Housing,1,{.47f,.91f,.35f}},
    {"Средняя плотность","Жилые дома средней этажности",Sector::Housing,2,{.17f,.81f,.36f}},
    {"Высотное жильё","Многоэтажные жилые комплексы",Sector::Housing,3,{.02f,.56f,.25f}},
    {"Таунхаусы","Ряды домов с отдельными входами",Sector::Housing,2,{.58f,.81f,.22f}},
    {"Доступное жильё","Недорогие многоквартирные дома",Sector::Housing,3,{.06f,.73f,.44f}},
    {"Магазины","Низкая плотность · местная торговля",Sector::Commerce,1,{.19f,.70f,1}},
    {"Торговые центры","Высокая плотность · крупная торговля",Sector::Commerce,3,{.10f,.33f,.96f}},
    {"Промышленность","Общее производство и складские площадки",Sector::Factory,1,{1,.79f,.10f}},
    {"Малые офисы","Низкая плотность · деловая застройка",Sector::Business,1,{.76f,.53f,1}},
    {"Бизнес-центры","Высокая плотность · офисные башни",Sector::Business,3,{.56f,.20f,.94f}},
    {"Смешанная","Внизу магазины, на верхних этажах жильё",Sector::Multi,2,{.12f,.82f,.76f}}
};
struct Plot {
    V center,axis;
    uint64_t key=0,roadUID=0;
    int column=0,depth=0,bank=0;
    float width=8,length=8,area=64;
    bool access=true,suitable=true;
    Use use=Use::Vacant;
    uint8_t density=0;
    State state=State::Unbuilt;
    Specialization specialization=Specialization::General;
    void assign(Use u){use=u;density=catalog[int(u)].density;}
    Sector groundUse()const{return use==Use::Mixed?Sector::Commerce:catalog[int(use)].sector;}
    Sector upperUse()const{return use==Use::Mixed?Sector::Housing:catalog[int(use)].sector;}
    bool contains(V p,float margin=0)const{
        V d=p-center;
        return fabsf(dot(d,axis))<=4+margin&&fabsf(dot(d,side(axis)))<=4+margin;
    }
};
struct Box {V c,u;float x,z;};
inline Box box(const Plot &p){return {p.center,p.axis,4,4};}
inline float extent(const Box &b,V u){
    return b.x*fabsf(dot(b.u,u))+b.z*fabsf(dot(side(b.u),u));
}
inline bool overlap(const Box &a,const Box &b){
    V d=a.c-b.c;
    for(V u:{a.u,side(a.u),b.u,side(b.u)})
        if(fabsf(dot(d,u))>=extent(a,u)+extent(b,u)-.0005f)return false;
    return true;
}
inline int bucket(V v,int pitch=16){
    int n=4096/pitch;
    return clamp(int((v.z+2048)/pitch),0,n-1)*n+clamp(int((v.x+2048)/pitch),0,n-1);
}
inline bool accessible(const road::Edge &e){return !e.ring&&!road::types[e.type].express&&e.type!=road::walk;}
inline bool buildable(const Surface &s,const Plot &p){
    float lo=1e5f,hi=-1e5f;
    for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++){
        V q=p.center+p.axis*float(2*i)+side(p.axis)*float(2*j);
        if(max(fabsf(q.x),fabsf(q.z))>s.region.extent)return false;
        float h=s.ground(q.x,q.z);if(h<.35f)return false;
        lo=min(lo,h);hi=max(hi,h);if(hi-lo>2.4f)return false;
    }
    return true;
}
struct Blueprint {
    int model=-1,tone=0,rotation=0;
    uint64_t anchor=0;
    int recipe=-1,parking=0,plant=-1,civic=-1,project=-1;
    bool arcade=false;
    bool operator==(Blueprint b)const{return arcade==b.arcade&&project==b.project&&civic==b.civic&&plant==b.plant&&parking==b.parking&&recipe==b.recipe&&model==b.model&&tone==b.tone&&rotation==b.rotation&&anchor==b.anchor;}
};
struct Edit {
    vector<pair<uint64_t,Blueprint>> plans;
    vector<pair<uint64_t,Use>> previous;
    vector<pair<uint64_t,unsigned>> banks;
};
struct Grid {
    vector<Plot> plots;
    Blueprint selected;
    unordered_map<uint64_t,Blueprint> plans;
    Blueprint plan(uint64_t key)const{
        auto it=plans.find(key);return it==plans.end()?Blueprint{}:it->second;
    }
    void blueprint(uint64_t key,Blueprint next){
        if(next.model<0)plans.erase(key);else plans[key]=next;
    }
    unordered_map<int,vector<int>> bins,chunks;
    unordered_map<uint64_t,Use> paint;
    unordered_map<uint64_t,unsigned> policies;
    unordered_map<uint64_t,int> byKey;
    unordered_map<uint64_t,vector<int>> byEdge;
    unordered_set<int> dirty,chosen;
    deque<Edit> history,future;
    uint64_t revision=0;
    const char *issue=nullptr;
    bool show=true,erase=false;
    int brush=2;
    Use current=Use::House;
    Tool tool=Single;
    optional<V> anchor;
    int selectedEdge=-1;
    unsigned sides=3;
    bool fullUpload=true;
    static uint64_t keyFor(uint64_t origin,int col){
        return (origin<<24)|(uint64_t(col)<<4);
    }
    unsigned mask(uint64_t key)const{
        auto i=policies.find(key&~15ULL);return i==policies.end()?3:i->second;
    }
    bool available(int i)const{
        const auto &p=plots[i];
        return p.suitable&&p.access&&(mask(p.key)&(1u<<p.bank))!=0;
    }
    void mark(int i){dirty.insert(bucket(plots[i].center,128));}
    void clear(){
        for(int i:chosen)mark(i);
        chosen.clear();anchor.reset();selectedEdge=-1;issue=nullptr;
    }
    void choose(int i){
        if(i>=0&&available(i)&&chosen.insert(i).second)mark(i);
    }
    void selectTool(Tool next){clear();tool=next;}
    void setUse(Use u){selected={};issue=nullptr;current=u;erase=false;for(int i:chosen)mark(i);}
    void toggleErase(){issue=nullptr;erase=!erase;for(int i:chosen)mark(i);}
    void toggleGrid(){show=!show;fullUpload=true;}
    template<class Fn> void nearby(V p,float radius,Fn action)const{
        int a=bucket(p-V{radius,0,radius}),b=bucket(p+V{radius,0,radius});
        for(int z=a/256;z<=b/256;z++)for(int x=a%256;x<=b%256;x++){
            auto it=bins.find(z*256+x);
            if(it!=bins.end())for(int i:it->second)action(i);
        }
    }
    int pick(V p)const{
        int found=-1;float best=1e6f;
        nearby(p,7,[&](int i){
            if(!available(i)||!plots[i].contains(p,.22f))return;
            float d=flat(p-plots[i].center);
            if(d<best){best=d;found=i;}
        });
        return found;
    }
    void rebuild(const Surface &s,const road::Graph &g){
        ++revision;clear();plots.clear();bins.clear();chunks.clear();byKey.clear();byEdge.clear();dirty.clear();fullUpload=true;
        // A road segment is inserted once per affected 16 m bucket. All
        // candidate corners are checked against the oriented road envelope.
        unordered_map<int,vector<Box>> obstacles;
        auto obstacle=[&](Box b){
            float r=hypotf(b.x,b.z)+5.66f;
            int a=bucket(b.c-V{r,0,r}),end=bucket(b.c+V{r,0,r});
            for(int z=a/256;z<=end/256;z++)for(int x=a%256;x<=end%256;x++)obstacles[z*256+x].push_back(b);
        };
        struct Column {V foot,axis;int col,bank;const road::Edge *e;bool blocked;};
        vector<Column> columns;
        for(auto &e:g.edges){
            auto &p=e.path;auto ds=road::stations(p);
            for(size_t i=1;i<p.size();i++){
                V d=p[i]-p[i-1],mid=(p[i]+p[i-1])*.5f;
                if(mid.y<s.ground(mid.x,mid.z)-5)continue;
                obstacle({mid,unit(road::horizontal(d)),flat(d)*.5f+.015f,e.frontage()});
            }
            if(!accessible(e))continue;
            const float end=e.startStation+ds.back();
            for(int k=int(ceilf((e.startStation-.001f)/8));(k+1)*8<=end+.001f;k++){
                float t=k*8-e.startStation;
                V a=road::atDistance(p,max(0.f,t)),b=road::atDistance(p,t+8),c=road::atDistance(p,t+4);
                bool grade=false;
                for(V v:{a,b,c}){
                    float h=s.ground(v.x,v.z);
                    if(h<.35f||fabsf(v.y-h)>.21f)grade=true;
                }
                if(grade||flat(b-a)<7.6f)continue;
                V axis=unit(road::horizontal(b-a));
                for(int bank=0;bank<2;bank++)columns.push_back({c,axis,k,bank,&e,false});
            }
        }
        for(int index=0;index<int(g.nodes.size());index++){
            auto &n=g.nodes[index];if(n.edges.size()<2)continue;
            if(n.edges.size()==2&&dot(g.direction(index,n.edges[0]),g.direction(index,n.edges[1]))<-.998f
               &&g.edges[n.edges[0]].type==g.edges[n.edges[1]].type)continue;
            float w=0;for(int j:n.edges)w=max(w,g.edges[j].frontage());
            if(n.p.y<s.ground(n.p.x,n.p.z)-5)continue;
            int major=n.edges.front();
            for(int id:n.edges)if(g.edges[id].frontage()>g.edges[major].frontage())major=id;
            obstacle({n.p,g.direction(index,major),w+.36f,w+.36f});
        }
        // Process front rows first. If any row loses road access, the
        // remaining plots behind it cannot jump over the obstruction.
        // Keep existing painted frontages ahead of competing new streets.
        auto preferred=[&](const Column &c){
            uint64_t k=keyFor(c.e->origin,c.col)+c.bank*8;
            for(int d=1;d<=6;d++)if(paint.count(k+d))return true;
            return false;
        };
        if(g.edges.size()>1&&!paint.empty())stable_partition(columns.begin(),columns.end(),preferred);
        size_t keep=0;
        if(!paint.empty())while(keep<columns.size()&&preferred(columns[keep]))keep++;
        // Reserve the full depth of surviving painted frontages first.
        for(int pass=0;pass<2;pass++)for(int depth=1;depth<=6;depth++)
        for(size_t idx=pass?keep:0;idx<(pass?columns.size():keep);idx++){
            auto &col=columns[idx];
            if(col.blocked)continue;
            col.blocked=true;
            auto &e=*col.e;
            V dir=side(col.axis)*(col.bank?1.f:-1.f);
            V c=col.foot+dir*(e.frontage()+4.22f+8*(depth-1));
            Plot plot{};plot.center=road::onGround(s,c);plot.axis=col.axis;
            plot.column=col.col;plot.bank=col.bank;plot.depth=depth;plot.roadUID=e.uid;
            plot.key=keyFor(e.origin,col.col)|uint64_t(col.bank*8+depth);
            plot.access=(mask(plot.key)&(1u<<plot.bank))!=0;
            auto fits=[&](){
            if(!buildable(s,plot))return false;
            bool hit=false;auto rect=box(plot);
            auto found=obstacles.find(bucket(plot.center));
            if(found!=obstacles.end())for(auto &o:found->second)if(overlap(rect,o)){hit=true;break;}
            if(hit)return false;
            nearby(plot.center,11.4f,[&](int i){if(!hit&&overlap(rect,box(plots[i])))hit=true;});
            return !hit;
            };
            if(!fits()){
                if(depth!=1)continue;
                // A tight inside bend can touch the lane envelope at one
                // corner even when the tangent is clear. Test the whole box.
                bool placed=false;
                for(float shift:{.35f,.75f,1.35f}){
                    plot.center=road::onGround(s,c+dir*shift);
                    if(fits()){col.foot=col.foot+dir*shift;c=plot.center;placed=true;break;}
                }
                if(!placed)continue;
            }
            col.blocked=false;
            int id=int(plots.size());auto z=paint.find(plot.key);
            if(z!=paint.end())plot.assign(z->second);
            bins[bucket(c)].push_back(id);chunks[bucket(c,128)].push_back(id);
            byEdge[e.uid].push_back(id);byKey[plot.key]=id;plots.push_back(plot);
        }
    }
    const char *reason(const Surface &s,const road::Graph &g,V q)const{
        if(g.edges.empty())return "Сначала постройте улицу";
        if(s.ground(q.x,q.z)<.35f)return "Вода или низкий берег";
        auto hit=g.closest(q,49,true);
        if(hit.index<0)return "Дальше шести рядов от улицы";
        auto &e=g.edges[hit.index];
        if(e.ring)return "На кольце нет выезда с участка";
        if(e.type==road::walk)return "Нужен автомобильный подъезд";
        if(road::types[e.type].express)return "Трасса без прямого доступа";
        float dy=hit.p.y-s.ground(hit.p.x,hit.p.z);
        if(fabsf(dy)>.21f)return dy>0?"Мост или пандус":"Тоннель или спуск";
        if(tool==Frontage){
            if(hit.distance>e.frontage()+3)return "Коснитесь полотна улицы";
            return "Нет места для ряда 8 × 8 м";
        }
        bool off=false;
        nearby(q,7,[&](int i){if(!available(i)&&plots[i].contains(q,.5f))off=true;});
        if(off)return "Сторона улицы отключена";
        if(hit.distance<=e.frontage())return "Выберите клетку за обочиной";
        if(road::metres(e.path)<8)return "Для участка нужно 8 м вдоль дороги";
        Plot test{};test.center=q;test.axis=road::tangent(e.path,min(size_t(hit.t),e.path.size()-1));
        if(!buildable(s,test)){
            for(int u=-2;u<=2;u++)for(int v=-2;v<=2;v++){
                V point=q+test.axis*float(2*u)+side(test.axis)*float(2*v);
                if(max(fabsf(point.x),fabsf(point.z))>Surface::half)return "Край карты";
                if(s.ground(point.x,point.z)<.35f)return "Участок заходит на берег";
            }
            return "Перепад высоты больше 2,4 м";
        }
        return "Нет места или перекрыт подъезд";
    }
    void dab(V point){
        if(brush==1){choose(pick(point));return;}
        float r=brush*8-3.9f;
        nearby(point,r+6,[&](int i){if(flat(plots[i].center-point)<=r+.7f)choose(i);});
    }
    void rectangle(V a,V b){
        int j=pick(a);V u=j>=0?plots[j].axis:V{1,0,0},v=side(u);
        float dx=dot(b-a,u),dz=dot(b-a,v);
        V center=a+(b-a)*.5f;
        nearby(center,flat(b-a)/2+5,[&](int i){
            V d=plots[i].center-center;
            if(fabsf(dot(d,u))<=fabsf(dx)*.5f+4&&fabsf(dot(d,v))<=fabsf(dz)*.5f+4)choose(i);
        });
    }
    void flood(int first){
        if(first<0)return;
        deque<int> todo{first};choose(first);
        while(!todo.empty()){
            int i=todo.front();todo.pop_front();
            const Plot &a=plots[i];
            nearby(a.center,11.6f,[&](int j){
                if(chosen.count(j)||!available(j))return;
                auto &b=plots[j];V d=b.center-a.center;
                if(flat(d)>11.55f)return;
                if(a.roadUID==b.roadUID&&a.bank!=b.bank)return;
                float x=fabsf(dot(d,a.axis)),z=fabsf(dot(d,side(a.axis)));
                if(min(x,z)>5.8f)return;
                choose(j);todo.push_back(j);
            });
        }
    }
    void preview(V p,const road::Graph &g){
        issue=nullptr;
        if(tool==Rectangle){
            if(!anchor){clear();anchor=p;choose(pick(p));}
            else{V a=*anchor;clear();rectangle(a,p);}
            return;
        }
        if(tool==Frontage){
            clear();selectedEdge=g.closest(p,3,true).index;
            if(selectedEdge<0)return;
            auto it=byEdge.find(g.edges[selectedEdge].uid);
            if(it==byEdge.end()){selectedEdge=-1;return;}
            sides=mask(plots[it->second.front()].key);
            for(int i:it->second){chosen.insert(i);mark(i);}
            return;
        }
        int i=pick(p);
        if(tool==Single){
            if(i<0)return;
            if(chosen.erase(i))mark(i);else choose(i);
        }else if(tool==Brush)dab(i<0?p:plots[i].center);
        else if(tool==Block){clear();flood(i);}
    }
    void setBanks(unsigned value){sides=value;for(int i:chosen)mark(i);}
    int area()const{
        if(tool!=Frontage)return int(chosen.size())*64;
        int count=0;for(int i:chosen)if(sides&(1u<<plots[i].bank))count++;
        return count*64;
    }
    void write(uint64_t key,Use value){
        if(value==Use::Vacant)paint.erase(key);else paint[key]=value;
        auto it=byKey.find(key);if(it!=byKey.end()){plots[it->second].assign(value);mark(it->second);}
    }
    void applyBank(uint64_t key,unsigned value){
        if(value==3)policies.erase(key);else policies[key]=value;
        for(int bit=1;bit<=14;bit++){
            auto it=byKey.find(key|uint64_t(bit));
            if(it==byKey.end())continue;
            Plot &p=plots[it->second];p.access=(value&(1u<<p.bank))!=0;
            mark(it->second);
        }
    }
    bool apply(){
        if(anchor)return false;
        Edit change;
        for(int i:chosen){
            auto &p=plots[i];
            if(tool==Frontage){
                uint64_t key=p.key&~15ULL;
                if(mask(key)!=sides){change.banks.push_back({key,mask(key)});applyBank(key,sides);}
            }else if(available(i)){
                Use desired=erase?Use::Vacant:current;
                Blueprint next=erase?Blueprint{}:selected;
                if(desired==p.use&&plan(p.key)==next)continue;
                change.plans.push_back({p.key,plan(p.key)});blueprint(p.key,next);
                change.previous.push_back({p.key,p.use});write(p.key,desired);
            }
        }
        clear();if(change.previous.empty()&&change.banks.empty())return false;
        if(history.size()==20)history.pop_front();
        history.push_back(std::move(change));future.clear();++revision;return true;
    }
    bool transfer(deque<Edit> &from,deque<Edit> &to){
        if(from.empty())return false;
        clear();Edit change=std::move(from.back());from.pop_back();
        for(auto &v:change.plans){
            auto before=plan(v.first);blueprint(v.first,v.second);v.second=before;
        }
        for(auto &v:change.previous){
            auto it=paint.find(v.first);Use before=it==paint.end()?Use::Vacant:it->second;
            write(v.first,v.second);v.second=before;
        }
        for(auto &v:change.banks){
            unsigned before=mask(v.first);applyBank(v.first,v.second);v.second=before;
        }
        to.push_back(std::move(change));++revision;return true;
    }
    bool undo(){
        if(!chosen.empty()||anchor){clear();return true;}
        return transfer(history,future);
    }
    bool redo(){return transfer(future,history);}
};
}
