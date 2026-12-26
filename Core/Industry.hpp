#pragma once
#include "Economy.hpp"

namespace ca::trade {
using money::Money;
using money::Economy;
using life::Key;
using life::Population;
using traffic::Simulation;
using traffic::Port;
using city::District;
struct Deposit {
    int density=0,remaining=0,last=0;
    int capacity()const{return density*40;}
    int rate()const{return density?max(1,density/6):0;}
    int cost()const{return 11-density/10;}
    void renew(int type,int day){
        if(type<=Forest&&day>last)remaining=min(capacity(),remaining+(day-last)*density/(type==Field?1:4));
        last=day;
    }
};
struct Resources {
    unordered_map<int,Deposit> changed;
    int seed=9;
    static int index(V p,int type){return zone::bucket(p,128)*8+type;}
    static V center(int cell){return {float(cell%32*128-1984),0,float(cell/32*128-1984)};}
    Deposit sample(const Surface &s,V p,int type,int day)const{
        int key=index(p,type);auto it=changed.find(key);
        if(it!=changed.end()){auto v=it->second;v.renew(type,day);return v;}
        V q=center(key/8);float h=s.ground(q.x,q.z);
        float v=noise(q.x/365+13*type+seed,q.z/365+37*type);
        if(type==Field)v=.85f-h/120+v*.45f;
        else if(type==Forest)v=h>290||h<3.2f?0:noise(q.x/224+23,q.z/224)+.36f*noise(q.x/63,q.z/63)-.20f;
        else if(type==Silica||type==Earth)v+=.2f*(1-smooth(90,430,fabsf(q.x-Surface::river(q.z))));
        v*=.01f*(type==Field?s.region.fertility:type==Forest?s.region.woods:s.region.ore);
        int d=h<.4f?0:int(100*smooth(type<2?.35f:.53f,.93f,v));
        return {d,d*40,day};
    }
};
enum Stage {Load,Drive,Unload};
inline constexpr const char *stages[]={"Погрузка","В пути","Разгрузка"};
inline constexpr const char *trucks[]={"Фургон","Бортовой","Тяжёлый","Тягач","Самосвал","Лесовоз","Цистерна","Рефрижератор","Автовоз"};
inline constexpr int payload[]={8,16,26,36,22,20,24,16,2};
inline int rigFor(int g,int n){
    if(g==MotorCar||g==EV||g==UsedCar)return 8;
    if(g==Logs)return 5;
    if(g==Oil||g==Fuel||g==Chem||g==NaturalGas)return 6;
    if(g>=Coal&&g<=Clay)return 4;
    if(g==Milk||g==Meat||g==Cheese||g==Sausage)return 7;
    return n<=8?0:n<=16?1:n<=26?2:3;
}
struct Order {
    uint32_t id=0,vehicle=0;
    Key from=0,to=0;
    int good=0,n=0,rig=0,created=0,due=0,eta=0;
    Money value=0,fee=0;
    Stage phase=Load;
};
struct Totals {
    Basket imports{},exports{},made{};
    Money spent=0,revenue=0,shipping=0;
    int mined=0,madeCount=0,delivered=0,late=0,consumed=0;
};
struct Industry {
    float harvest=1;
    // Completed field passes and prepaid supplies by farm.
    map<Key,int> passes;
    map<Key,int> fieldSize;
    void farmWork(Economy &e,Population &p,District &d){
        for(auto it=fieldSize.begin();it!=fieldSize.end();){
            auto k=it->first;
            if(!d.lots.count(k)||!e.firms.count(k)){passes.erase(k);it=fieldSize.erase(it);continue;}
            int cells=it++->second;
            if(!cells||!p.places.count(k)||p.places.at(k).closed||p.places.at(k).workers.empty())continue;
            auto &b=d.lots.at(k);auto &f=e.firms.at(k);
            if(b.meter.reliability<.15f||b.meter.ratio(1)<.2f||passes[k]>=cells*2)continue;
            if(!passes[k]){
                Money fertilizer=8+cells/3,fuel=10+cells/4;
                if(f.cash<fertilizer+fuel)continue;
                e.transfer(f.cash,e.external,fertilizer,money::Purchase,k);
                e.transfer(f.cash,e.external,fuel,money::Fuel,k);f.current.supplies+=fertilizer+fuel;
            }
            passes[k]=min(cells*2,passes[k]+max(1,int((3+min(8,int(p.places.at(k).workers.size())))*b.meter.ratio(1))));
        }
    }
    Resources resources;
    Totals totals;
    deque<Totals> history;
    unordered_map<Key,int> docks;
    unordered_map<uint32_t,Order> orders;
    array<vector<Key>,Count> suppliers;
    array<vector<Key>,30> batches;
    Basket quota{};
    Basket shortage{};
    void attach(const Surface &s,Population &p,District &d){
        d.specialization=[this,&s,&p](const city::Site &site){
            int best=23,rank=-100000;
            for(int j=0;j<stores;j++){
                auto &r=recipes[j];int density=0;
                if(r.source>=0){
                    auto v=resources.sample(s,site.center,r.source,p.day());
                    if(!v.remaining)continue;
                    density=v.rate();
                }
                int score=12*shortage[r.product]+density-(r.cost/20)+(edible(r.product)?8:0)
                         -int(suppliers[r.product].size())*4+int(scramble(uint32_t(site.key)+j)%5);
                if(score>rank){best=j;rank=score;}
            }
            return best;
        };
    }
    uint32_t serial=0;
    int last=-1,marketDay=-1,layer=0,resource=0;
    uint64_t generation=~Key(0),topology=~Key(0);
    unordered_set<Key> busy;
    vector<float> freightHeat;
    unordered_set<Key> operating;
    int previous=-1,visualMinute=-1;
    void visual(Economy &e,District &d,Simulation &sim,int minute){
        if(previous==layer&&minute==visualMinute)return;
        visualMinute=minute;
        if(previous!=layer){e.previousLayer=-1;previous=layer;}
        if(!layer)return;
        auto &net=sim.net;
        freightHeat.assign(net.heat.size(),0.f);
        unordered_map<Key,pair<int,int>> slots;
        if(layer==9)for(auto &sp:net.spaces)if(!sp.dock){
            auto &n=slots[sp.entry.site];++n.first;n.second+=!sp.owner;
        }
        if(layer==5||layer==6||layer==8)for(auto &a:sim.agents)if(a.freight&&orders.count(a.freight)){
            auto &j=orders.at(a.freight);if(layer==8&&j.from&&j.to)continue;
            for(size_t i=a.hop;i<a.route.size();i++){
                auto &v=freightHeat[net.lanes[a.route[i]].edge];
                v=layer==8?(j.from?1.f:.4f):min(1.f,v+.44f);
                if(layer==5)break;
            }
        }
        if(layer==1||layer==5||layer==6||layer==8)return;
        for(auto &entry:d.lots){
            auto &b=entry.second;int value=-2;
            if(e.firms.count(b.key)){
                auto &f=e.firms.at(b.key).goods;
                if(layer==2&&f.recipe>=0&&f.recipe<stores)value=f.state==Running?100:0;
                if(layer==3||(layer==4&&f.recipe>=stores))value=f.used()*100/f.limit;
                if(layer==7&&!b.office())value=f.state==NoInput||f.state==NoRoad||f.state==NoLand?0:100;
            }
            if(layer==9){
                auto n=slots[b.key];value=n.first?n.second*100/n.first:0;
            }
            if(value!=b.overlay){b.overlay=value;d.dirty.insert(b.tile());}
        }
    }
    void sync(Economy &e,Simulation &sim){
        if(generation==e.generation&&topology==sim.topology)return;
        generation=e.generation;topology=sim.topology;
        docks.clear();operating.clear();for(auto &b:batches)b.clear();
        for(auto &v:suppliers)v.clear();
        for(auto &sp:sim.net.spaces)if(sp.dock)docks[sp.entry.site]=sp.entry.space;
        for(auto &it:e.firms){
            Key k=it.first;auto &f=it.second.goods;
            batches[scramble(uint32_t(k)^uint32_t(k>>32))%30].push_back(k);
            if(f.recipe<0)continue;
            auto &r=recipes[f.recipe];
            for(int i=0;i<Count;i++)if(i==r.product||i==r.second||accepts(f.recipe,i))suppliers[i].push_back(k);
        }
    }
    void produce(const Surface &s,Key k,Economy &e,Population &p,District &d){
        auto &firm=e.firms.at(k);auto &f=firm.goods;auto &a=p.places.at(k);
        if(a.closed){f.state=Closed;return;}
        if(a.doors.empty()||!docks.count(k)){f.state=NoRoad;return;}
        if(f.recipe>=stores&&a.workers.empty()){f.state=NoHands;return;}
        if(f.recipe<0||f.recipe>=stores){
            f.state=f.free()<=0?Full:f.used()?Running:NoInput;
            return;
        }
        auto &r=recipes[f.recipe];auto &site=d.lots.at(k);
        if(count_if(a.workers.begin(),a.workers.end(),[&](auto id){return !p.people[id].caseID;})<r.staff){f.state=NoHands;return;}
        if(p.minute<f.next)return;
        if((r.a>=0&&f.available(r.a)<r.unitsA)||(r.b>=0&&f.available(r.b)<r.unitsB)){f.state=NoInput;return;}
        if(site.meter.reliability<.15f){f.state=NoService;return;}
        int n=r.output;
        Deposit deposit;
        if(r.source>=0){
            if(p.expanded)n=int(n*site.areaYield);
            if(r.source==Field){
                if(fieldSize.count(k)&&passes[k]<2*fieldSize.at(k))return;
                n=int(roundf(r.output*(p.expanded?site.areaYield:1.f)*harvest*site.meter.ratio(1)));
            }
            deposit=resources.sample(s,p.expanded?site.sourcePoint:site.center,r.source,p.day());
            n=min({n,deposit.remaining,deposit.rate()});
            if(!n){f.state=NoLand;return;}
        }
        int bonus=r.second>=0?n/2:0;
        if(f.free()<n+bonus){f.state=Full;return;}
        Money fee=r.cost+(r.source>=0?deposit.cost()*n:0)+f.used()/8;
        if(firm.cash<fee){f.state=NoCash;return;}
        Money cost=fee+firm.current.payroll/max(1,p.hour()/60+1);
        if(r.a>=0){cost+=r.unitsA*f.unitCost[r.a];f.consume(r.a,r.unitsA);}
        if(r.b>=0){cost+=r.unitsB*f.unitCost[r.b];f.consume(r.b,r.unitsB);}
        e.transfer(firm.cash,e.external,fee,money::Repairs,k);firm.current.supplies+=fee;
        if(r.source>=0){
            deposit.remaining-=n;totals.mined+=n;
            resources.changed[Resources::index(p.expanded?site.sourcePoint:site.center,r.source)]=deposit;
        }
        auto add=[&](int g,int units){
            f.qty[g]+=units;f.unitCost[g]=int(cost/(n+bonus));totals.made[g]+=units;
        };
        if(r.source==Field)passes.erase(k);
        add(r.product,n);if(bonus)add(r.second,bonus);
        f.produced+=n+bonus;totals.madeCount+=n+bonus;
        ++f.cycles;f.next=p.minute+int(ceilf(r.minutes/max(.15f,site.meter.reliability)));f.state=Running;
    }
    // Ports at a loading apron can leave in either legal direction. A buyer
    // reserves capacity before any stock is removed from the supplier.
    vector<Port> ports(Key k,bool origin,Simulation &sim)const{
        auto &net=sim.net;vector<Port> out;
        if(!k){
            for(auto x:origin?net.inbound:net.outbound)if(!net.lanes[x.track].foot)out.push_back(x);
        }else if(docks.count(k)){
            auto &sp=net.spaces[docks.at(k)];if(sp.owner)return out;
            for(int i:net.byEdge[net.lanes[sp.entry.track].edge]){
                auto &l=net.lanes[i];if(l.foot||l.length()<8)continue;
                out.push_back({i,clamp(l.project(sp.p),3.f,l.length()-3),k,sp.entry.space});
            }
        }
        return out;
    }
    struct Offer {life::Journey route;Money value=0,fee=0;Key from=0,to=0;};
    Offer quote(Key from,Key to,int g,int n,Economy &e,Population &p,Simulation &sim){
        Offer o;o.from=from;o.to=to;
        if((from&&busy.count(from))||(to&&busy.count(to))||from==to)return o;
        if((from&&p.places.at(from).closed)||(to&&p.places.at(to).closed))return o;
        auto dest=ports(to,false,sim);
        for(auto x:ports(from,true,sim))for(auto y:dest){
            auto route=p.routes.plan(sim.net,x,y);
            if(route.seconds<o.route.seconds)o.route=std::move(route);
        }
        if(o.route){
            o.fee=20+Money(o.route.seconds*.8f)+n;
            o.value=n*(!from?base(g)*2:!to?base(g)*3/2:e.firms.at(from).goods.price(g,e.rates[money::Industry]));
        }
        return o;
    }
    bool dispatch(Offer &o,int g,int n,Economy &e,Population &p,Simulation &sim){
        if(!o.route||orders.size()>=384||n<=0||n>payload[rigFor(g,n)])return false;
        Key src=o.from,dst=o.to;auto &net=sim.net;
        if(src&&(!e.firms.count(src)||e.firms.at(src).goods.available(g)<n))return false;
        if(!dst&&(quota[g]<n||o.value<=o.fee))return false;
        if(dst&&(e.firms.at(dst).cash<o.value+o.fee||e.firms.at(dst).goods.free()<n))return false;
        if((src&&busy.count(src))||(dst&&busy.count(dst)))return false;
        Order job;job.from=src;job.to=dst;job.good=g;job.n=n;job.id=++serial;
        job.rig=rigFor(g,n);job.created=p.minute;job.due=p.minute+6+n/4;
        job.eta=job.due+int(o.route.seconds*2)+12+n/4;job.fee=o.fee;job.value=o.value;
        if(src){
            auto &slot=net.spaces[o.route.from.space];if(slot.owner||sim.occupied(slot.p,2.6f))return false;
            traffic::Agent v;v.id=++sim.serial;v.freight=job.id;v.kind=job.rig?traffic::Lorry:traffic::Van;
            v.rig=job.rig;v.p=slot.p;v.heading=slot.axis;v.step=traffic::Parked;
            v.goal=o.route.from;v.onward=o.route.to;v.route=std::move(o.route.path);
            sim.agents.push_back(std::move(v));slot.owner=sim.serial;
            e.firms.at(src).goods.reserved[g]+=n;busy.insert(src);
        }
        if(dst){
            auto &buyer=e.firms.at(dst);buyer.goods.hold(g,n);busy.insert(dst);
            e.transfer(buyer.cash,e.escrow,o.value+o.fee,money::Reserve,job.id);
        }else quota[g]-=n;
        job.vehicle=src?sim.serial:0;orders.emplace(job.id,job);return true;
    }
    bool request(Key dst,int g,int need,Economy &e,Population &p,Simulation &sim){
        if(busy.count(dst)||need<=0)return false;
        int n=min({need,payload[rigFor(g,need)],e.firms.at(dst).goods.free()});if(n<=0)return false;
        Offer best=quote(0,dst,g,n,e,p,sim);
        auto rank=[&](const Offer &o){return o.route?double(o.fee+o.value)+o.route.seconds*(need>12?1.5:.3):1.e15;};
        int checked=0;
        for(Key src:suppliers[g]){
            if(src==dst||e.firms.at(src).goods.state==NoHands||e.firms.at(src).goods.available(g)<n)continue;
            auto local=quote(src,dst,g,n,e,p,sim);
            if(rank(local)<rank(best))best=std::move(local);
            if(++checked>=12)break;
        }
        return dispatch(best,g,n,e,p,sim);
    }
    void release(Order j,bool success,Economy &e,Population &p,District &d,Simulation &sim){
        if(!orders.erase(j.id))return;
        busy.erase(j.from);busy.erase(j.to);
        for(auto &a:sim.agents)if(a.freight==j.id){
            if(a.goal.space>=0&&sim.net.spaces[a.goal.space].owner==a.id)sim.net.spaces[a.goal.space].owner=0;
            if(a.returning&&a.onward.space>=0&&sim.net.spaces[a.onward.space].owner==a.id)sim.net.spaces[a.onward.space].owner=0;
            a.freight=0;a.step=traffic::Done;
        }
        auto buyer=e.firms.find(j.to),seller=e.firms.find(j.from);
        int g=j.good,n=j.n;
        if(buyer!=e.firms.end())buyer->second.goods.incoming[g]-=n;
        if(seller!=e.firms.end()){
            auto &f=seller->second.goods;
            if(j.phase==Load)f.reserved[g]-=n;
            else{
                f.returnSpace-=n;
                if(!success)f.qty[g]+=n;
            }
        }
        if(!success){
            if(j.to)e.transfer(e.escrow,buyer==e.firms.end()?e.external:buyer->second.cash,j.value+j.fee,money::Refund,j.id);
            else if(j.created/1440==p.day())quota[g]+=n;
            return;
        }
        Money &account=j.to?e.escrow:e.external;
        if(j.to){
            auto &b=buyer->second;auto &f=b.goods;
            f.unitCost[g]=int((f.unitCost[g]*f.qty[g]+j.value+j.fee)/(f.qty[g]+n));f.qty[g]+=n;
            b.current.supplies+=j.value+j.fee;
            e.transfer(account,e.external,j.fee,money::Fuel,j.id);
        }else{totals.exports[g]+=n;totals.revenue+=j.value;}
        if(j.from){
            auto &v=seller->second;
            e.transfer(account,v.cash,j.value,j.to?money::Sale:money::Export,j.from);v.current.sales+=j.value;
            e.taxDue(v.cash,e.sector(d.lots.at(j.from)),j.value,j.from,v.current.tax);
            if(!j.to){e.transfer(v.cash,e.external,j.fee,money::Fuel,j.id);v.current.supplies+=j.fee;}
        }else{
            e.transfer(account,e.external,j.value,money::Import,j.to);totals.imports[g]+=n;totals.spent+=j.value;
        }
        ++totals.delivered;totals.shipping+=j.fee;totals.late+=p.minute>j.eta+30;
    }
    void progress(Economy &e,Population &p,District &d,Simulation &sim){
        for(auto event:sim.deliveries){
            auto it=orders.find(event.first);if(it==orders.end())continue;
            if(!event.second){release(it->second,false,e,p,d,sim);continue;}
            if(it->second.phase!=Drive)continue;
            it->second.phase=Unload;it->second.due=p.minute+5+it->second.n/4;
        }
        sim.deliveries.clear();
        unordered_map<uint32_t,size_t> trucksById;
        for(size_t i=0;i<sim.agents.size();i++)if(sim.agents[i].freight)trucksById[sim.agents[i].freight]=i;
        for(auto it=orders.begin();it!=orders.end();){
            auto &j=(it++)->second;
            if((j.from&&!e.firms.count(j.from))||(j.to&&!e.firms.count(j.to))){
                release(j,false,e,p,d,sim);continue;
            }
            if(j.phase==Drive||p.minute<j.due)continue;
            if(j.phase==Unload){release(j,true,e,p,d,sim);continue;}
            busy.erase(j.from);busy.erase(j.to);
            if(j.from&&trucksById.count(j.id)){
                auto &truck=sim.agents[trucksById.at(j.id)];
                sim.net.spaces[truck.goal.space].owner=0;
            }
            auto offer=quote(j.from,j.to,j.good,j.n,e,p,sim);
            if(j.from)busy.insert(j.from);
            if(j.to)busy.insert(j.to);
            if(j.from&&trucksById.count(j.id)){
                auto &truck=sim.agents[trucksById.at(j.id)];
                sim.net.spaces[truck.goal.space].owner=truck.id;
                if(offer.route&&sim.depart(truck,offer.route.from,offer.route.to,std::move(offer.route.path))){
                    auto &f=e.firms.at(j.from).goods;
                    f.qty[j.good]-=j.n;f.reserved[j.good]-=j.n;f.returnSpace+=j.n;
                    j.phase=Drive;
                }
            }else if(!j.from&&offer.route&&sim.launch(offer.route.from,offer.route.to,j.rig?traffic::Lorry:traffic::Van,0,0,&offer.route.path)){
                auto &v=sim.agents.back();v.freight=j.id;v.rig=j.rig;j.vehicle=v.id;j.phase=Drive;
            }
            if(j.phase==Load&&p.minute>j.due+90)release(j,false,e,p,d,sim);
        }
    }
    void plan(Key k,Economy &e,Population &p,District &d,Simulation &sim){
        auto &f=e.firms.at(k).goods;if(busy.count(k)||!docks.count(k)||p.places.at(k).closed)return;
        if(f.recipe<0){
            if(!d.lots.at(k).shop())return;
            for(int g:{Bread,Greens,Cheese,Sausage,Food,Drink,Goods,Furniture,Clothes,Tools,Electronics})
                if(f.available(g)<3&&request(k,g,8,e,p,sim))return;
            return;
        }
        if(f.recipe>=stores){
            if(f.state==NoHands)return;
            for(int j=0;j<Count;j++){
                int g=(j+p.minute/30)%Count;
                if(accepts(f.recipe,g)&&f.available(g)<12&&request(k,g,24,e,p,sim))return;
            }
            return;
        }
        auto &r=recipes[f.recipe];
        for(int g:{r.a,r.b})if(g>=0&&f.available(g)<10&&request(k,g,16,e,p,sim))return;
        for(int g:{r.product,r.second})if(g>=0&&f.available(g)>24&&quota[g]>0){
            int n=min({f.available(g)-12,quota[g],payload[rigFor(g,32)]});
            auto offer=quote(k,0,g,n,e,p,sim);
            if(dispatch(offer,g,n,e,p,sim))return;
        }
    }
    void tick(const Surface &s,Economy &e,Population &p,District &d,Simulation &sim){
        if(!e.begun||last==p.minute)return;
        last=p.minute;sync(e,sim);
        if(marketDay!=p.day()){marketDay=p.day();quota.fill(96);}
        progress(e,p,d,sim);farmWork(e,p,d);
        for(Key k:batches[last%30]){
            auto &f=e.firms.at(k).goods;
            if(f.recipe<0&&(d.lots.at(k).design.project>=0||!d.lots.at(k).shop()))continue;
            totals.consumed+=f.retail;f.retail=0;
            produce(s,k,e,p,d);plan(k,e,p,d,sim);
            if(f.state==Running&&f.recipe>=0&&f.recipe<stores)operating.insert(k);
            else operating.erase(k);
        }
        if(last%60==0){
            int lack=0,full=0;
            shortage.fill(0);
            for(auto &v:e.firms){
                auto &f=v.second.goods;lack+=f.state==NoInput;full+=f.state==Full;
                if(f.recipe>=0&&f.recipe<stores){
                    auto &r=recipes[f.recipe];
                    for(int g:{r.a,r.b})if(g>=0&&f.available(g)+f.incoming[g]<6)++shortage[g];
                }else if(f.recipe<0&&d.lots.at(v.first).shop()&&f.available(Bread)<3)++shortage[Bread];
            }
            d.pressure[4]=Population::pct(d.pressure[4]+min(20,lack*2)-min(15,full*2)+(sim.net.outbound.empty()?-8:3));
            history.push_back(totals);if(history.size()>168)history.pop_front();
        }
    }
};
}
