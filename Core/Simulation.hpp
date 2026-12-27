#include <map>
#pragma once
#include "Traffic.hpp"
namespace ca::traffic {
enum Step {Travel,Turning,Entering,Parked,Leaving,Done};
struct Agent {
    uint32_t unit=0;
    int special=-1;
    bool urgent=false,standby=false,disabled=false,loaded=false;
    V pullOff{};
    void apron(V end,Step phase,const Track &lane){
        connector={};step=phase;distance=0;speed=0;reversing=false;
        V start=p,delta=end-start;
        V control=phase==Leaving?end-lane.axis(goal.d)*min(3.f,flat(delta)*.35f):start+heading*min(3.f,flat(delta)*.35f);
        for(int i=0;i<=12;++i){
            float f=i/12.f;
            connector.add(start*((1-f)*(1-f))+control*(2*f*(1-f))+end*(f*f));
        }
    }
    uint32_t id=0,driverOf=0,person=0;
    uint32_t family=0,freight=0;int passengers=0,rig=-1;
    bool externalTaxi=false;int pickupCount=0;vector<int> taxiRoute;
    Port onward;bool returning=false;int kind=0;
    bool foot=false,braking=false;
    Step step=Travel;
    Port goal;
    vector<int> route;
    size_t hop=0;
    float distance=0,speed=0,travelled=0,pause=0,wait=0,blend=0,cooldown=0;
    int previous=-1,indicator=0;
    int contraflow=-1,delayCause=0,priority=0;
    float leaveAt=0,mergeAt=0,recheck=0,deferred=0,queueTime=0;
    unsigned searches=0;
    size_t crossing=0;bool onRoad=false;
    Trace connector;
    Trace arrival;
    float sidewalkDistance=0;
    bool doorstep()const{return foot&&(step==Leaving||step==Entering);}
    float reverseEnd=0;bool reversing=false;
    V p{},heading{1,0,0},trailer{};
    float steering=0;
    int track()const{return route[hop];}
    int next()const{return hop+1<route.size()?route[hop+1]:-1;}
    float length()const{return foot?.5f:rig==3?10.8f:rig==8?9.f:rig==2?8.5f:body(kind);}
};
struct Request {V start,dest;bool foot;uint32_t id;int kind;uint32_t person;};
struct Statistics {
    int moving=0,walking=0,parked=0,queued=0,drawCars=0,drawPeople=0,drawParked=0;
    float kmh=0;
};
struct Simulation {
    Network net;
    Settings settings;
    Statistics stats;
    vector<Agent> agents,displaced;
    // Keep ownership even when the underlying parking lot is redeveloped.
    void rehouse(){
        for(auto it=displaced.begin();it!=displaced.end();){
            int slot=-1;float best=80;
            for(auto &bay:net.spaces)if(!bay.owner&&!bay.dock){
                float d=flat(bay.p-it->p);
                if(d<best){best=d;slot=bay.entry.space;}
            }
            if(slot<0){++it;continue;}
            auto &b=net.spaces[slot];b.owner=it->id;
            it->p=b.p;it->heading=b.axis;it->goal=b.entry;it->step=Parked;
            it->route={b.entry.track};it->hop=0;it->previous=-1;it->returning=false;it->driverOf=0;
            agents.push_back(std::move(*it));it=displaced.erase(it);
        }
    }
    deque<Request> reroute;
    struct Event {uint32_t person;bool success;int space;};
    vector<Event> events;
    vector<pair<uint32_t,bool>> deliveries;
    int findSlot(V p,uint64_t site)const{
        for(auto &sp:net.spaces)if(!sp.dock&&sp.entry.site==site&&flat(sp.p-p)<.2f)return sp.entry.space;
        return -1;
    }
    int findSpace(V p,bool dock)const{
        for(auto &sp:net.spaces)if(!sp.owner&&sp.dock==dock&&flat(sp.p-p)<.2f)return sp.entry.space;
        return -1;
    }
    bool depart(Agent &a,Port start,Port dest,vector<int> path){
        if(a.step!=Parked||a.returning||path.empty()||start.space<0)return false;
        if(dest.space>=0){
            auto &to=net.spaces[dest.space];if(to.owner)return false;
            to.owner=a.id;
        }
        a.goal=start;a.onward=dest;a.route=std::move(path);a.hop=0;a.pause=0;a.returning=true;return true;
    }
    bool slowFreight=false,speedZone=false,limitThrough=false;
    bool testTraffic=false,showUnits=true,unitAnimations=true;
    uint64_t topology=0;
    vector<float> background;
    vector<vector<int>> nearLane;
    uint32_t serial=0,rng=8675309;
    int changes=0,finished=0,arrivals=0,departures=0,walkTrips=0,stops=0;
    float time=0,accum=0,recheckSeconds=12;
    int redirects=0,routeBudget=0;
    // Lane-pair conflicts are stable until the street mesh changes.
    unordered_map<uint64_t,float> conflicts;
    unordered_map<int,vector<int>> walkersAt,approaching;
    // The crossing index distinguishes several zebra crossings on one walking route.
    std::map<std::array<int,5>,std::pair<float,float>> walkZones;
    std::pair<float,float> walkZone(int i,int j,const Agent &ped,const Surface &s){
        std::array<int,5> key{i,j,ped.track(),ped.next(),int(ped.crossing)};
        auto hit=walkZones.find(key);
        if(hit!=walkZones.end())return hit->second;
        auto &path=curve(i,j,s);
        auto [lo,hi]=ped.connector.crossings[ped.crossing];
        return walkZones[key]={lastOverlap(path,0,path.length(),ped.connector,lo,hi,2.25f),
                              lastOverlap(ped.connector,lo,hi,path,0,path.length(),2.25f)};
    }
    // Only the remaining part of the occupied path can hold up a newcomer.
    static float lastOverlap(const Trace &a,float lo,float hi,const Trace &b,float begin,float end,float width){
        for(float v=end;;v=max(begin,v-.75f)){
            V pos=b.pos(v);
            for(float u=lo;;u=min(hi,u+.75f)){
                if(flat(a.pos(u)-pos)<width)return v;
                if(u>=hi)break;
            }
            if(v<=begin)break;
        }
        return -1;
    }
    unordered_map<uint64_t,Trace> curves;
    const Trace &curve(int i,int j,const Surface &s){
        auto key=(uint64_t(i)<<32)|uint32_t(j);
        auto it=curves.find(key);if(it!=curves.end())return it->second;
        return curves.emplace(key,net.turn(i,j,s)).first->second;
    }
    float conflictEnd(int i,int j,const Agent &b,const Surface &s){
        uint64_t k=(uint64_t(i)<<48)|(uint64_t(j)<<32)|(uint64_t(b.track())<<16)|b.next();
        bool cache=max({i,j,b.track(),b.next()})<65536;
        float last;
        auto it=conflicts.find(k);
        if(cache&&it!=conflicts.end())last=it->second;
        else{
            const auto &a=curve(i,j,s);
            const auto &other=curve(b.track(),b.next(),s);
            last=lastOverlap(a,0,a.length(),other,0,other.length(),2.8f);
            if(cache)conflicts[k]=last;
        }
        return last;
    }
    bool compatible(int i,int j,const Agent &b,const Surface &s,float length){
        if(i==b.track()&&j==b.next())return b.distance>(length+b.length())*.5f+2.5f;
        if(j==b.next())return false; // Merging paths share their exit until the leader clears it.
        float last=conflictEnd(i,j,b,s);
        return last<0||b.distance>last+.5f*b.length()+1;
    }
    // Reserve storage for every predecessor on the same connector.
    bool exitSpace(const Agent &a,float buffer) const {
        int lane=a.next();
        float required=a.length()+buffer;
        for(int idx:nearLane[lane]){
            const auto &b=agents[idx];
            if(b.id==a.id||b.step==Done||b.step==Parked)continue;
            if(b.step==Turning&&b.track()==a.track()&&b.next()==lane)
                required+=b.length()+buffer;
        }
        for(int idx:nearLane[lane]){
            const auto &b=agents[idx];
            if(b.id==a.id||b.step==Done||b.step==Parked)continue;
            if(b.step==Turning&&b.track()==a.track()&&b.next()==lane)continue;
            float d=b.step==Turning?(b.track()==lane?net.lanes[lane].length()+b.distance:0):
                (b.step==Entering||b.step==Leaving?b.goal.d:b.distance);
            // A rolling exit is not a queue. Count only the space a moving
            // leader will clear even under hard braking, bounded by its goal.
            if(b.step==Travel&&!b.disabled&&b.track()==lane&&b.speed>0){
                float end=b.next()<0?b.goal.d:net.lanes[lane].length();
                d+=min(max(0.f,end-d),b.speed*b.speed/14.f);
            }
            if(d<required+b.length()*.5f)return false;
        }
        return true;
    }
    bool freeTurn(const Agent &a,const Junction &node,const Surface &s){
        int hub=net.lanes[a.track()].to;
        if(node.walkers&&walkersAt.count(hub))for(int idx:walkersAt.at(hub)){
            auto &ped=agents[idx];
            if(!ped.onRoad||ped.crossing>=ped.connector.crossings.size())continue;
            float last=walkZone(a.track(),a.next(),ped,s).first;
            if(last>=0&&ped.distance<=last+1)return false;
        }
        for(int idx:node.crossing){
            auto &b=agents[idx];
            if(b.step==Turning&&!compatible(a.track(),a.next(),b,s,a.length()))return false;
        }
        return true;
    }
    uint32_t tickNumber=0;
    uint64_t generation=0;
    uint32_t randomIndex(size_t n){rng=scramble(rng+1);return n?rng%n:0;}
    bool night=false,adaptive=false,priorityLights=false,fastUnits=false;
    float cycle()const{return fmodf(time,48.f);}
    bool green(int i)const{
        auto &l=net.lanes[i];
        auto &node=net.nodes[l.to];if(!node.signal||!node.powered)return true;
        float t=node.phaseTime(time);
        return l.foot?walkAspect(t):roadAspect(t,l.phase)==2;
    }
    struct Access {V door,gate,center,axis,front;float radius;};
    unordered_map<uint64_t,Access> entrances;
    void indexEntrances(const city::District &district){
        entrances.clear();
        for(auto &entry:district.lots){
            auto &b=entry.second;if(b.phase!=city::Phase::Ready)continue;
            entrances[entry.first]={b.entrance(),b.streetGate,b.center,b.across,b.back,min(b.width,b.depth)*.5f-.48f};
        }
    }
    Trace approach(Port port,bool exit)const{
        Trace path;if(!port.site||!entrances.count(port.site))return path;
        auto &a=entrances.at(port.site);V curb=net.lanes[port.track].pos(port.d);
        if(flat(a.door-a.gate)>90||flat(curb-a.gate)>30)return path;
        path.add(curb);path.add(a.gate);
        float side=dot(a.door-a.center,a.axis)>=0?1.f:-1.f;
        V offset=a.axis*(side*a.radius);
        if(flat(a.center-a.gate)>a.radius+5)path.add(a.gate+offset);
        path.add(a.center-a.front*a.radius+(flat(a.center-a.gate)>a.radius+5?offset:V{}));
        if(dot(a.door-a.center,a.front)>-.1f){
            path.add(a.center-a.front*a.radius+offset);
            path.add(a.center+offset+a.front*dot(a.door-a.center,a.front));
            if(fabsf(dot(a.door-a.center,a.axis))<.1f){
                path.add(a.center+offset+a.front*a.radius);
                path.add(a.center+a.front*a.radius);
            }
        }
        path.add(a.door);
        if(!exit)return path;
        Trace reverse;for(auto i=path.p.rbegin();i!=path.p.rend();++i)reverse.add(*i);return reverse;
    }
    void rebuild(const Surface &s,const Graph &g,const zone::Grid &grid,const city::District &district){
        ++topology;
        auto old=std::move(agents);agents.clear();
        conditions.clear();recurring.clear();blockedCount=0;curves.clear();conflicts.clear();walkZones.clear();Network prior=std::move(net);net.build(s,g);net.sensitivity=prior.sensitivity;net.endpoints(g,grid,district);indexEntrances(district);
        nearLane.clear();nearLane.resize(net.lanes.size());
        for(auto &a:old){
            if(a.step==Done)continue;
            a.contraflow=-1;
            if(a.unit){
                Port from=locate(a.p,false);
                if(from.track<0)continue;
                auto dest=locate(a.pullOff,false);
                auto path=dest.track<0?vector<int>{}:net.route(from,dest);
                a.previous=-1;a.hop=0;a.distance=from.d;
                if(path.empty()||a.standby){a.route={from.track};a.goal=from;a.step=Parked;a.standby=true;}
                else{a.route=std::move(path);a.goal=dest;a.step=Travel;}
                agents.push_back(std::move(a));continue;
            }
            if(a.step==Parked&&!a.returning){
                int slot=findSpace(a.p,a.freight!=0);
                if(slot>=0){
                    auto &sp=net.spaces[slot];sp.owner=a.id;a.goal=sp.entry;
                    a.route={sp.entry.track};a.hop=0;a.previous=-1;agents.push_back(std::move(a));
                }else if(a.freight)deliveries.push_back({a.freight,false});
                else if(a.family)displaced.push_back(std::move(a));
                continue;
            }
            Port target=a.returning?a.onward:a.goal;
            V goal=prior.lanes[target.track].pos(target.d);
            Port end=locate(goal,a.foot),start=locate(a.p,a.foot);
            if(target.space>=0){
                auto &bay=prior.spaces[target.space];int slot=findSpace(bay.p,bay.dock);
                end=slot>=0?net.spaces[slot].entry:Port{};
            }
            Port resume;vector<int> onward;
            if(a.externalTaxi&&!a.taxiRoute.empty()&&end.track>=0){
                for(auto boundary:net.outbound)if(!net.lanes[boundary.track].foot){
                    onward=net.route(end,boundary);
                    if(!onward.empty()){resume=boundary;break;}
                }
                if(a.pickupCount&&onward.empty()){events.push_back({a.person,false,-1});continue;}
            }
            if(start.track>=0&&end.track>=0&&launch(start,end,a.kind,a.id,a.person)){
                auto &next=agents.back();next.onward=resume;next.taxiRoute=std::move(onward);next.externalTaxi=a.externalTaxi;next.pickupCount=a.pickupCount;next.family=a.family;next.passengers=a.passengers;
                next.rig=a.rig;next.freight=a.freight;next.speed=a.speed;next.disabled=a.disabled;
            }else if(a.freight)deliveries.push_back({a.freight,false});
            else if(a.person)events.push_back({a.person,false,-1});
        }
        rehouse();index();
        background.assign(net.lanes.size(),0);
        generation=district.generation;
        stats={};
    }
    void updatePorts(const Graph &g,const zone::Grid &grid,const city::District &district){
        if(generation==district.generation)return;
        generation=district.generation;
        auto old=std::move(net.spaces);net.spaces.clear();
        net.entries.clear();net.walks.clear();
        for(int i=0;i<int(net.lanes.size());i++){
            auto &l=net.lanes[i];if(l.length()<=10)continue;
            auto &v=l.foot?net.walks:net.entries;
            if(net.nodes[l.from].arms.size()==1)v.push_back({i,2});
            if(net.nodes[l.to].arms.size()==1)v.push_back({i,l.length()-2});
        }
        net.endpoints(g,grid,district);indexEntrances(district);
        for(auto &a:agents)if(a.step!=Done&&a.goal.space>=0){
            if(a.returning&&a.onward.space>=0){
                auto &dest=old[a.onward.space];int slot=findSpace(dest.p,dest.dock);
                if(slot<0){
                    if(a.freight)deliveries.push_back({a.freight,false});
                    else if(a.person)events.push_back({a.person,false,-1});
                    a.step=Done;a.person=a.freight=0;a.goal.space=a.onward.space=-1;continue;
                }
                a.onward=net.spaces[slot].entry;net.spaces[slot].owner=a.id;
            }
            auto &b=old[a.goal.space];
            a.goal.space=-1;
            for(auto &sp:net.spaces)if(!sp.owner&&sp.dock==b.dock&&flat(sp.p-b.p)<.1f){
                sp.owner=a.id;a.goal.space=sp.entry.space;break;
            }
            if(a.goal.space<0){
                if(a.returning&&a.onward.space>=0)net.spaces[a.onward.space].owner=0;
                if(a.freight)deliveries.push_back({a.freight,false});
                else if(a.person&&a.step!=Parked)events.push_back({a.person,false,-1});
                if(a.step==Parked&&a.family&&!a.returning)displaced.push_back(a);
                a.person=0;
                a.freight=0;a.step=Done;
            }
        }
        rehouse();
    }
    bool occupied(V p,float radius,uint32_t ignore=0)const{
        for(auto &v:agents)if(!v.foot&&v.step!=Done&&v.id!=ignore&&flat(v.p-p)<radius&&fabsf(v.p.y-p.y)<3)return true;
        return false;
    }
    bool room(int i,float d,float radius,uint32_t ignore=0)const{
        for(int j:nearLane[i]){
            auto &a=agents[j];
            if(a.id==ignore||a.step==Parked||a.step==Done)continue;
            float where=a.step==Turning?(a.track()==i?net.lanes[i].length():0):a.distance;
            if(a.step==Leaving||a.step==Entering)where=a.goal.d;
            if(fabsf(where-d)<radius+.5f*a.length())return false;
        }
        return true;
    }
    bool launch(Port a,Port b,int kind,uint32_t reuse=0,uint32_t person=0,const vector<int> *cached=nullptr){
        if(a.track<0||b.track<0)return false;
        bool walking=net.lanes[a.track].foot;
        if(!walking&&!reuse&&person&&a.space<0&&a.d>.01f)return false;
        if(!room(a.track,a.d,walking?.55f:body(kind)*.5f+2))return false;
        if(a.track!=b.track&&net.lanes[a.track].length()-a.d<(walking?.7f:body(kind)*.5f+.38f))return false;
        if(b.space>=0&&(net.spaces[b.space].owner||(!net.spaces[b.space].dock&&body(kind)>4.95f)))return false;
        auto path=cached?*cached:net.route(a,b);if(path.empty())return false;
        Agent v;v.person=person;v.id=reuse?reuse:++serial;v.kind=kind;v.foot=walking;v.route=std::move(path);v.goal=b;
        v.distance=a.d;v.p=net.lanes[a.track].pos(a.d);v.heading=net.lanes[a.track].axis(a.d);
        if(walking&&person){
            v.arrival=approach(b,false);v.connector=approach(a,true);
            if(v.connector.length()>.1f){
                v.sidewalkDistance=a.d;v.step=Leaving;v.distance=0;v.p=v.connector.pos(0);v.heading=v.connector.axis(0);
            }
        }
        if(b.space>=0)net.spaces[b.space].owner=v.id;
        nearLane[a.track].push_back(int(agents.size()));agents.push_back(std::move(v));return true;
    }
    Port locate(V q,bool foot)const{
        Port hit;float best=24;
        for(int i=0;i<int(net.lanes.size());i++){
            auto &l=net.lanes[i];if(l.foot!=foot||l.length()<4)continue;
            float t=clamp(l.project(q),1.f,l.length()-1.f),d=road::len(q-l.pos(t));
            if(d<best){best=d;hit={i,t};}
        }
        return hit;
    }
    void rerouteOne(){
        if(!reroute.empty()){
            auto r=reroute.front();reroute.pop_front();
            if(!launch(locate(r.start,r.foot),locate(r.dest,r.foot),r.kind,r.id,r.person)&&r.person)
                events.push_back({r.person,false,-1});
            return;
        }
    }
    void cancel(uint32_t person){
        for(auto &a:agents)if(a.step!=Done&&a.person==person){
            if(a.step==Parked&&a.family&&!a.returning){a.driverOf=0;continue;}
            if(a.returning&&a.onward.space>=0)net.spaces[a.onward.space].owner=0;
            if(a.goal.space>=0)net.spaces[a.goal.space].owner=0;
            a.person=0;a.step=Done;
        }
        reroute.erase(remove_if(reroute.begin(),reroute.end(),[&](auto &r){return r.person==person;}),reroute.end());
    }
    // Build once when the first vehicle manoeuvres in a parking area.
    // Coordinates are local to the 4096 m map. Indices expire each tick.
    unordered_map<int,vector<int>> parkingGrid;
    bool parkingIndexed=false;
    static int parkingCell(V p){return int(floorf(p.x/24))+1024*int(floorf(p.z/24));}
    void index(){
        for(auto &v:nearLane)v.clear();
        walkersAt.clear();approaching.clear();
        for(auto &n:net.nodes){n.waiting=0;n.walkers=0;n.crossing.clear();n.priorityUnit=0;n.priorityPhase=-1;n.queue[0]=n.queue[1]=0;n.delay=0;}
        for(int k=0;k<int(agents.size());k++){
            auto &a=agents[k];if(a.step==Done||a.step==Parked||a.doorstep())continue;
            auto &lane=net.lanes[a.track()];auto &node=net.nodes[lane.to];
            nearLane[a.track()].push_back(k);
            if(a.step==Turning){
                if(a.foot){if(a.onRoad){node.walkers++;walkersAt[lane.to].push_back(k);}}
                else node.crossing.push_back(k);
                nearLane[a.next()].push_back(k);
            }
            if(a.previous>=0)nearLane[a.previous].push_back(k);
            if(a.step==Travel&&a.next()>=0&&lane.length()-a.distance<14){
                if(a.urgent&&!a.disabled&&(!node.priorityUnit||a.priority>node.rank||(a.priority==node.rank&&a.id<node.priorityUnit))){
                    node.priorityUnit=a.id;node.priorityPhase=lane.phase;node.rank=a.priority;
                }
                if(!a.foot&&a.speed<.7f)node.queue[lane.phase]++;
                node.waiting+=a.speed<.7f;
                if(!a.foot&&(lane.rule==Rule::Priority||a.urgent))approaching[lane.to].push_back(k);
            }
        }
    }
    float clearance(const Agent &a,int lane,float at)const{
        float gap=1e5f;
        for(int k:nearLane[lane]){
            auto &b=agents[k];if(b.id==a.id||b.step==Parked||b.step==Done)continue;
            float v=b.distance;
            if(b.step==Turning){
                // Incoming connectors lie behind the entrance of the receiving lane.
                if(b.track()!=lane)continue;
                v=net.lanes[lane].length()+b.distance;
            }else if(b.step==Travel&&b.track()!=lane){
                if(b.previous!=lane)continue;
                v=net.lanes[lane].project(b.p);
            }
            if(b.step==Entering||b.step==Leaving)v=min(b.goal.d,net.lanes[lane].project(b.p));
            if(v>at||(v==at&&b.id<a.id))gap=min(gap,v-at-.5f*(a.length()+b.length()));
        }
        return gap;
    }
    bool change(int k,int target){
        Agent &a=agents[k];auto &old=net.lanes[a.track()];auto &lane=net.lanes[target];
        if((a.externalTaxi&&a.next()<0)||a.previous>=0||a.step!=Travel||a.foot||a.cooldown>0||a.contraflow>=0||old.edge!=lane.edge||old.from!=lane.from)return false;
        if(lane.closed||(lane.reserved&&(!a.urgent||lane.train)))return false;
        if(find(old.adjacent.begin(),old.adjacent.end(),target)==old.adjacent.end())return false;
        if(a.next()>=0&&find(lane.next.begin(),lane.next.end(),a.next())==lane.next.end())return false;
        float d=lane.project(a.p);
        if(d<10||lane.length()-d<25||!room(target,d,max(9.f,a.speed*1.25f),a.id))return false;
        if(a.next()<0&&(a.goal.space>=0||a.goal.d-a.distance<32))return false;
        a.previous=a.track();a.route[a.hop]=target;a.distance=d;a.blend=0;a.cooldown=6;
        if(a.next()<0){a.goal.track=target;a.goal.d=lane.project(old.pos(a.goal.d));}
        a.indicator=dot(lane.pos(d)-a.p,side(a.heading))>0?1:-1;
        nearLane[target].push_back(k);changes++;return true;
    }
    void parkingPath(Agent &a,bool entering){
        auto &sp=net.spaces[a.goal.space];auto &l=net.lanes[a.track()];
        a.connector={};a.distance=0;
        V p=l.pos(a.goal.d),u=l.axis(a.goal.d);
        a.reversing=!entering;a.reverseEnd=0;
        float radius=clamp(a.length()*.72f,1.7f,6.5f);
        auto curve=[&](V x,V f,V y,V h){
            float r=min(radius,flat(y-x)*.42f);
            for(int i=0;i<=24;i++){
                float t=i/24.f,c=1-t;
                a.connector.add(x*(c*c*c)+(x+f*r)*(3*t*c*c)+(y-h*r)*(3*t*t*c)+y*(t*t*t));
            }
        };
        V join=entering?p:l.pos(max(0.f,a.goal.d-radius));
        V dir=entering?u:l.axis(max(0.f,a.goal.d-radius));
        auto leg=[&](V x,V f,V y,V h){
            if(entering)curve(x,f,y,h);else curve(y,h*(-1),x,f*(-1));
        };
        if(sp.parking){
            V mid=sp.gate+sp.axis*8;mid.y=sp.p.y;
            if(entering)leg(join,dir,sp.gate,sp.axis);
            else leg(mid,sp.axis,sp.p,sp.axis);
            leg(sp.gate,sp.axis,mid,sp.axis);
            if(entering)leg(mid,sp.axis,sp.p,sp.axis);
            else leg(join,dir,sp.gate,sp.axis);
        }else leg(join,dir,sp.p,sp.axis);
        if(!entering){
            a.reverseEnd=a.connector.length();
            curve(join,dir,p,u);
        }
        a.step=entering?Entering:Leaving;
    }
#include "Routing.inc"
    void move(int k,float dt,const Surface &s,V eye){
        auto &a=agents[k];if(a.step==Done||a.disabled||a.standby)return;
        auto &l=net.lanes[a.track()];auto &node=net.nodes[l.to];
        if(a.doorstep()){
            float step=min(dt*1.35f,a.connector.length()-a.distance);
            a.distance+=step;a.travelled+=step;a.speed=1.35f;
            a.p=a.connector.pos(a.distance);a.heading=a.connector.axis(a.distance);
            if(a.distance+.001f>=a.connector.length()){
                if(a.step==Entering){a.step=Done;finished++;}
                else{a.step=Travel;a.distance=a.sidewalkDistance;}
            }
            return;
        }
        if(a.step==Parked){
            if((!testTraffic||a.person||a.family||a.freight)&&!a.returning)return;
            a.pause-=dt;if(a.pause>0||a.goal.space<0)return;
            if(!room(a.track(),a.goal.d,9,a.id))return;
            nearLane[a.track()].push_back(k);parkingPath(a,false);return;
        }
        a.cooldown=max(0.f,a.cooldown-dt);
        if(a.step==Travel){
            // Pick a through lane without losing the next legal turn or a parking destination.
            if(!a.foot&&!a.unit&&a.hop+2<a.route.size()&&l.length()-a.distance<85&&
               (tickNumber+a.id)%12==0&&a.previous<0&&a.contraflow<0){
                int best=a.next(),after=a.route[a.hop+2];
                auto score=[&](int id){
                    auto &v=net.lanes[id];
                    return (v.closed?10000.f:0.f)+net.load[id]*14+flat(l.p.back()-v.p.front())+
                        (room(id,0,a.length()+2,a.id)?0.f:16.f);
                };
                float cost=score(best);
                for(int id:l.next){
                    auto &v=net.lanes[id];
                    if(v.edge!=net.lanes[best].edge||v.closed||v.reserved||v.train||
                       find(v.next.begin(),v.next.end(),after)==v.next.end())continue;
                    float price=score(id);
                    if(price+2<cost){cost=price;best=id;}
                }
                a.route[a.hop+1]=best;
            }
            bool rescue=a.urgent&&a.wait>=30;
            if(rescue&&a.wait-dt<30){a.recheck=time;a.cooldown=0;}
            float gap=clearance(a,a.track(),a.distance);
            if(!a.foot&&a.next()>=0&&a.previous<0&&a.contraflow<0&&time>=a.recheck&&routeBudget>0&&
               (a.wait>(a.urgent?2:8)||net.load[a.next()]>(a.urgent?.42f:.72f)||net.lanes[a.next()].closed||net.lanes[a.next()].condition<1))detour(a);
            if(a.previous>=0){
                float prev=clearance(a,a.previous,net.lanes[a.previous].project(a.p));
                if(a.blend<.75f)gap=min(gap,prev);
            }
            bool far=flat(a.p-eye)>420;
            bool yielding=false;
            if(!a.foot&&!a.urgent)for(int other:nearLane[a.track()]){
                auto &b=agents[other];if(!b.urgent||b.step!=Travel)continue;
                if(a.distance>b.distance&&a.distance-b.distance<40){yielding=true;break;}
            }
            if((rescue||gap<max(23.f,a.speed*3.5f)||yielding)&&a.cooldown<=0&&!a.foot&&a.previous<0&&(!far||settings.mode>0||a.urgent||yielding)){
                for(int target:l.adjacent)if((yielding||rescue||clearance(a,target,net.lanes[target].project(a.p))>gap+7)&&change(k,target))return;
            }
            float end=a.next()<0?a.goal.d:l.length(),remain=max(0.f,end-a.distance);
            if(a.urgent&&a.contraflow<0&&(gap<24||rescue)&&a.previous<0)passQueue(a,l,end);
            float cap=a.foot?1.06f+.09f*(a.id%9):l.limit*l.hazard;
            if(a.urgent)cap=min(27.f,cap*(fastUnits?1.38f:1.25f));
            if(a.contraflow>=0){
                cap=min(cap,8.f);gap=1e5f;
                for(int idx:nearLane[a.track()]){
                    auto &v=agents[idx];if(v.id==a.id||v.step!=Travel)continue;
                    if(v.distance>=a.mergeAt-4&&v.distance>a.distance)
                        gap=min(gap,v.distance-a.distance-(v.length()+a.length())*.5f);
                }
            }
            if(!a.foot&&a.contraflow<0)for(int other:net.byEdge[l.edge])if(net.lanes[other].from!=l.from)
                for(int idx:nearLane[other]){
                    auto &v=agents[idx];if(v.contraflow!=a.track())continue;
                    float stop=l.project(net.lanes[other].pos(v.mergeAt));
                    if(stop>=a.distance)gap=min(gap,stop-a.distance-6);
                }
            if(!a.foot&&!a.urgent){
                if(speedZone)cap=min(cap,40.f/3.6f);
                if((slowFreight&&a.freight)||(limitThrough&&a.externalTaxi))cap=min(cap,30.f/3.6f);
            }
            if(yielding)cap*=.55f;
            if(!a.foot&&settings.mode>=2){
                float bend=fabsf(road::det(l.axis(a.distance),l.axis(min(end,a.distance+10))));
                cap=min(cap,sqrtf(36.f/max(.014f,bend)));
            }
            float buffer=a.foot?.24f:1.45f,brake=a.foot?2.8f:4.6f*l.hazard;
            float allowed=gap-buffer;
            bool permit=true;
            if(a.next()>=0){
                auto &exit=net.lanes[a.next()];
                bool red=!green(a.track());
                bool clear=a.foot||remain>42||freeTurn(a,node,s);
                bool open=a.foot||(!red||a.urgent||remain<a.length()*.5f+.28f);
                if(a.urgent&&red&&remain<22)cap=min(cap,3.8f);
                if(!a.foot&&remain<32&&approaching.count(l.to))for(int idx:approaching.at(l.to)){
                    auto &other=agents[idx];
                    if(other.step!=Travel||other.track()==a.track()||other.next()<0||other.disabled)continue;
                    bool emergency=other.urgent&&node.priorityUnit==other.id&&(!a.urgent||other.priority>a.priority);
                    if(!emergency&&(a.urgent||l.rule!=Rule::Yield||a.wait>=8||other.speed<.2f))continue;
                    if(a.next()==other.next()||conflictEnd(a.track(),a.next(),other,s)>=0){open=false;break;}
                }
                permit=open&&clear&&!exit.closed&&(a.foot?room(a.next(),0,a.length()+buffer,a.id):exitSpace(a,buffer));

                if(!permit)allowed=min(allowed,remain-a.length()*.5f-.36f);
                a.delayCause=a.delayCause==11&&a.speed<.1f&&time<a.recheck?11:exit.closed?4:gap<4?1:!open?2:!clear?3:!permit?1:0;
                if(!a.foot&&remain<25&&a.speed<.7f)a.queueTime+=dt;
                if(remain<18&&!a.foot){
                    float turn=road::det(l.axis(l.length()),exit.axis(0));
                    if(fabsf(turn)>.25f){a.indicator=turn>0?1:-1;cap=min(cap,6.1f);}
                }
            }else if(a.goal.space>=0)allowed=min(allowed,remain+.25f);
            float want=min(cap,sqrtf(2*brake*max(0.f,allowed)));
            if(gap<1e4)want=min(want,max(0.f,(gap-buffer)/(a.foot?.48f:1.14f)));
            float old=a.speed;
            a.speed=clamp(want,max(0.f,a.speed-brake*dt),a.speed+(a.foot?2.f:2.75f)*dt);
            float advance=min({remain,a.speed*dt,max(0.f,allowed)});
            // A segment boundary clips the step, not the velocity. Keep braking
            // only for a real obstacle or a final destination.
            if(a.next()<0||!permit||allowed<remain)a.speed=min(a.speed,advance/dt);
            a.braking=a.speed<old-.01f||a.speed<.1f;
            if(a.speed<.1f){if(a.wait==0)stops++;a.wait+=dt;}else a.wait=0;
            a.distance+=advance;a.travelled+=advance;
            V origin=a.p;
            a.p=l.pos(a.distance);V heading=l.axis(a.distance);
            if(a.contraflow>=0){
                const auto &passing=net.lanes[a.contraflow];
                float f=smooth(a.leaveAt,a.leaveAt+8,a.distance)*(1-smooth(a.mergeAt-8,a.mergeAt,a.distance));
                a.p=a.p+(passing.pos(passing.project(a.p))-a.p)*f;
                if(advance>.001f)heading=unit(a.p-origin);
                if(a.distance>=a.mergeAt){a.contraflow=-1;a.cooldown=2;}
            }
            if(a.previous>=0){
                auto &prev=net.lanes[a.previous];a.blend+=max(advance/15.f,dt*.38f);
                V start=prev.pos(prev.project(a.p));
                a.p=start+(a.p-start)*smooth(0,1,a.blend);
                heading=unit(heading+side(heading)*(.29f*a.indicator*sinf(pi*min(a.blend,1.f))));
                if(a.blend>=1){a.previous=-1;a.indicator=0;}
            }
            a.steering=road::det(a.heading,heading);a.heading=heading;
            if(end-a.distance>.003f||!permit)return;
            if(a.next()<0){
                if(a.externalTaxi&&!a.taxiRoute.empty()){
                    if(a.pickupCount)a.passengers=a.pickupCount;
                    else{events.push_back({a.person,true,-1});a.person=0;a.passengers=0;}
                    a.route.swap(a.taxiRoute);a.taxiRoute.clear();a.goal=a.onward;
                    a.hop=0;a.speed=0;a.wait=0;return;
                }
                if(a.foot&&a.arrival.length()>.1f){
                    a.step=Entering;a.connector=std::move(a.arrival);a.distance=0;return;
                }
                if(a.unit)a.apron(a.pullOff,Entering,l);else if(a.goal.space>=0)parkingPath(a,true);else{a.step=Done;finished++;}
                return;
            }
            a.connector=net.turn(a.track(),a.next(),s);
            a.step=Turning;a.distance=0;
            if(!a.foot){
                node.crossing.push_back(k);node.totalWait+=a.queueTime;a.queueTime=0;++node.passed;
            }
            a.crossing=0;a.onRoad=false;
            nearLane[a.next()].push_back(k);return;
        }
        float pace=a.step==Turning?(a.foot?1.45f:min(l.limit*l.hazard,net.lanes[a.next()].limit*net.lanes[a.next()].hazard)):1.65f;
        if(!a.foot&&a.step==Turning){
            float look=clamp(a.length()*.5f,1.5f,5.f);
            V nose=a.connector.axis(a.distance),ahead=a.connector.axis(a.distance+look);
            float curvature=flat(ahead-nose)/look;
            if(curvature>.0001f)pace=min(pace,sqrtf(2.4f/curvature));
        }
        float stopAt=a.reversing?a.reverseEnd:a.connector.length();
        if(a.step!=Turning){
            float bend=1-dot(a.connector.axis(a.distance),a.connector.axis(min(stopAt,a.distance+1)));
            pace=min(pace/(1+max(0.f,bend)*a.length()),sqrtf(3.6f*max(0.f,stopAt-a.distance)));
        }
        a.braking=a.speed>pace;a.speed=min(pace,a.speed+dt*(a.step==Turning?2.9f:1.55f));
        float delta=a.speed*dt;
        if(a.step==Turning&&!a.foot){
            float left=stopAt-a.distance;
            for(int idx:nearLane[a.next()]){
                const auto &b=agents[idx];
                if(b.id==a.id||b.step!=Travel||b.track()!=a.next())continue;
                delta=min(delta,max(0.f,left+b.distance-(a.length()+b.length())*.5f-1.5f));
            }
        }
        if(a.step==Turning&&!a.foot)for(int idx:node.crossing){
            auto &b=agents[idx];
            if(b.step==Turning&&a.track()==b.track()&&a.next()==b.next()&&b.distance>a.distance)
                delta=min(delta,max(0.f,b.distance-a.distance-(a.length()+b.length())*.5f-1.6f));
        }
        if(a.foot&&a.step==Turning&&a.crossing<a.connector.crossings.size()){
            auto [begin,end]=a.connector.crossings[a.crossing];
            if(!a.onRoad&&a.distance+delta>=begin){
                bool occupied=false;
                for(int idx:node.crossing){
                    auto &car=agents[idx];if(car.step!=Turning)continue;
                    float last=walkZone(car.track(),car.next(),a,s).second;
                    if(last>=0&&car.distance<=last+car.length()*.5f+1){occupied=true;break;}
                }
                if(node.priorityUnit&&approaching.count(l.to))for(int idx:approaching.at(l.to)){
                    auto &car=agents[idx];
                    if(car.id==node.priorityUnit&&car.step==Travel&&car.next()>=0&&
                       walkZone(car.track(),car.next(),a,s).second>=0){occupied=true;break;}
                }
                if(occupied||!green(a.track())){
                    a.distance=begin;a.p=a.connector.pos(begin);a.speed=0;a.wait+=dt;return;
                }
                a.onRoad=true;node.walkers++;walkersAt[l.to].push_back(k);
            }
            if(a.onRoad&&a.distance+delta>=end){
                a.onRoad=false;node.walkers--;a.crossing++;
            }
        }
        if(a.step==Turning&&delta<a.speed*dt){
            a.speed=delta/dt;a.braking=true;
        }
        float nextD=min(stopAt,a.distance+delta);
        V nextP=a.connector.pos(nextD),dir=a.connector.axis(nextD);
        if(a.step!=Turning){
            V diff=horizontal(nextP-a.p);
            if(flat(diff)>.00001f)dir=unit(diff)*(a.reversing?-1.f:1.f);
            else dir=a.heading;
            if(!parkingIndexed){
                parkingGrid.clear();
                for(int i=0;i<int(agents.size());++i)if(!agents[i].foot&&agents[i].step!=Done)
                    parkingGrid[parkingCell(agents[i].p)].push_back(i);
                parkingIndexed=true;
            }
            int cell=parkingCell(nextP);
            for(int dz=-1;dz<=1;dz++)for(int dx=-1;dx<=1;dx++){
                auto bin=parkingGrid.find(cell+dx+1024*dz);if(bin==parkingGrid.end())continue;
                for(int index:bin->second){
                auto &other=agents[index];
                if(other.id==a.id||other.foot||other.step==Done||fabsf(other.p.y-nextP.y)>2.6f||flat(other.p-nextP)>13)continue;
                auto box=[](const Agent &v,V p,V h){return zone::Box{p,h,v.length()*.48f,v.kind==Bike?.28f:v.kind==Lorry?1.16f:.92f};};
                if(zone::overlap(box(a,nextP,dir),box(other,other.p,other.heading))&&flat(other.p-nextP)<flat(other.p-a.p)){
                    a.speed=0;a.braking=true;return;
                }
                }
            }
        }
        a.travelled+=(nextD-a.distance)*(a.reversing?-1:1);a.distance=nextD;a.p=nextP;
        if(a.reversing&&a.distance>=stopAt){a.speed=0;a.reversing=false;}
        a.steering=road::det(a.heading,dir);a.heading=dir;
        if(a.distance<a.connector.length())return;
        if(a.step==Turning){
            a.hop++;a.step=Travel;a.distance=0;a.indicator=0;
            a.heading=net.lanes[a.track()].axis(0);
        }else if(a.unit){
            if(a.step==Entering){a.step=Parked;a.standby=true;a.speed=0;a.urgent=false;}
            else{a.step=Travel;a.distance=a.goal.d;a.goal=a.onward;a.returning=false;}
        }else if(a.step==Entering){
            auto &b=net.spaces[a.goal.space];a.p=b.p;a.heading=b.axis;a.speed=0;a.step=Parked;
            arrivals++;
            if(a.freight){deliveries.push_back({a.freight,true});return;}
            if(a.person){events.push_back({a.person,true,a.goal.space});return;}
            if(!testTraffic)return;
            a.pause=14+randomIndex(22);
            auto &foot=net.lanes[b.sidewalk];float d=foot.project(b.p);
            if(foot.length()-d>4){
                Port start{b.sidewalk,d},end{b.sidewalk,foot.length()-.4f};
                uint32_t car=a.id;
                for(auto &gate:net.walks)if(gate.site&&gate.track==b.sidewalk&&gate.d>d+3&&gate.d<end.d)end=gate;
                if(launch(start,end,0)){agents.back().driverOf=car;walkTrips++;}
            }
        }else{
            net.spaces[a.goal.space].owner=0;departures++;
            a.distance=a.goal.d;
            if(a.returning){
                a.goal=a.onward;a.returning=false;
            }else a.goal={a.track(),l.length()};a.step=Travel;a.indicator=0;
        }
    }
    struct Congestion{
        int vehicles=0,queued=0;
        float speed=0,queueLength=0,delay=0;
        bool obstruction=false,closed=false,signal=false;
    };
    vector<Congestion> conditions;
    void measure(){
        conditions.assign(net.byEdge.size(),{});
        int dc=stats.drawCars,dp=stats.drawPeople,dk=stats.drawParked;
        stats={};stats.drawCars=dc;stats.drawPeople=dp;stats.drawParked=dk;
        for(size_t i=0;i<net.load.size();++i)net.load[i]=background[i];
        fill(net.heat.begin(),net.heat.end(),0);
        for(auto &a:agents){
            if(a.step==Done)continue;
            if(a.foot){stats.walking++;continue;}
            if(a.step==Parked){stats.parked++;continue;}
            stats.moving++;stats.kmh+=a.speed*3.6f;stats.queued+=a.wait>.5f;
            auto &l=net.lanes[a.track()];
            auto &c=conditions[l.edge];++c.vehicles;c.speed+=a.speed*3.6f;
            c.obstruction|=a.disabled;c.signal|=a.delayCause==2&&a.wait>0;
            if(a.wait>.5f||a.disabled){++c.queued;c.queueLength+=a.length()+1.5f;c.delay+=a.wait;}
            float slow=1-clamp(a.speed/max(1.f,l.limit),0.f,1.f);
            float jam=a.disabled?1.f:slow*min(.99f,.22f+min(30.f,a.wait)*.025f);
            net.heat[l.edge]=max(net.heat[l.edge],jam);
            net.load[a.track()]+=(a.length()+2.4f)/max(4.f,l.length());
        }
        if(stats.moving)stats.kmh/=stats.moving;
        for(size_t i=0;i<net.lanes.size();i++){
            auto j=net.lanes[i].edge;
            if(net.lanes[i].closed){conditions[j].closed=true;net.heat[j]=1;}
            net.heat[j]=max(net.heat[j],min(1.f,net.load[i]));
        }
    }
    vector<float> recurring;
    unsigned blockedCount=0;
    int reason(const Agent &a)const{
        if(a.disabled)return 5;
        if(a.step==Parked)return 9;
        if(a.step==Entering||a.step==Leaving)return 10;
        if(a.step==Done||a.route.empty())return 8;
        if(a.previous>=0)return 6;
        if(a.speed>.15f)return 0;
        if(a.delayCause==11)return 11;
        if(a.next()>=0&&net.lanes[a.next()].closed)return 4;
        if(a.delayCause==2)return 2;
        if(a.wait>20&&a.searches&&size_t(a.goal.track)<net.lanes.size()&&net.lanes[a.goal.track].closed)return 8;
        if(a.wait>30&&a.delayCause==3)return 7;
        if(a.wait>20&&a.searches&&a.delayCause==4)return 11;
        return a.delayCause>0&&a.delayCause<=11?a.delayCause:1;
    }
    const char *status(const Agent &a)const{
        static const char *names[]={"В движении","Очередь","Ждёт сигнала или спецтехнику","Пропускает пересекающий поток","Полоса перекрыта","ДТП или поломка","Перестроение","Возможная взаимная блокировка","Цель недоступна","На стоянке","Манёвр у здания","Маршрут заблокирован"};
        return names[reason(a)];
    }
    void step(const Surface &s,float dt,V eye,bool processQueue=true){
        time+=dt;routeBudget=4;index();
        if(int(time/2)!=int((time-dt)/2)){
            recurring.resize(net.byEdge.size());blockedCount=0;
            for(float &n:recurring)n*=.91f;
            for(auto &v:agents)if(!v.foot&&v.step==Travel&&v.wait>=8&&reason(v)!=2){
                auto &value=recurring[net.lanes[v.track()].edge];
                value=min(1.f,value+.18f);++blockedCount;
            }
        }
        for(auto &node:net.nodes)if(node.signal)node.adapt(time,night,adaptive,priorityLights);
        if(processQueue&&!reroute.empty())rerouteOne();
        size_t n=agents.size();
        parkingIndexed=false;
        ++tickNumber;
        for(size_t k=0;k<n;k++){
            auto &a=agents[k];
            if(settings.mode<2&&a.step==Travel&&a.previous<0&&
               flat(a.p-eye)>(settings.mode==0?280:550)&&net.lanes[a.track()].length()-a.distance>25&&
               nearLane[a.track()].size()==1&&(tickNumber+a.id)%2&&a.deferred==0){
                a.deferred=dt;continue;
            }
            float elapsed=dt+a.deferred;a.deferred=0;
            V before=a.p,forward=a.heading;
            bool reverseMotion=a.reversing,vehicle=!a.foot;
            V hitch=a.p+a.heading*2.15f;
            V tail=flat(a.trailer)>.5f?a.trailer:a.heading;
            bool articulated=a.rig==3;
            move(int(k),elapsed,s,eye);
            // Use the signed displacement after lane blending, including the last step
            // of a connector. move() can append a walker and reallocate agents.
            auto &moved=agents[k];
            V shift=horizontal(moved.p-before);
            if(vehicle&&flat(shift)>.0001f){
                moved.heading=unit(shift)*(reverseMotion?-1.f:1.f);
                moved.steering=road::det(forward,moved.heading);
            }
            if(articulated){
                // Constrain the trailer axle to a fixed drawbar length.
                auto &truck=agents[k];
                V newHitch=truck.p+truck.heading*2.15f;
                V direction=unit(horizontal(newHitch-hitch+tail*5.7f));
                float yaw=clamp(atan2f(road::det(truck.heading,direction),dot(truck.heading,direction)),-1.15f,1.15f);
                truck.trailer=truck.heading*cosf(yaw)+side(truck.heading)*sinf(yaw);
            }
        }
        for(auto &a:agents)if(a.step==Done&&a.freight)deliveries.push_back({a.freight,true});
        for(auto &a:agents)if(a.step==Done&&a.person)events.push_back({a.person,true,-1});
        agents.erase(remove_if(agents.begin(),agents.end(),[](auto &a){return a.step==Done;}),agents.end());
        index();measure();
    }
    void advance(const Surface &s,float dt,V eye){
        constexpr float hz[]={8,14,22,30};
        float tick=1/hz[settings.mode];accum+=dt;
        for(int n=0;n<21&&accum>=tick;n++){step(s,tick,eye);accum-=tick;}
    }
};
}
