#pragma once
#include "RoadMesh.hpp"
#include "Buildings.hpp"
namespace ca::traffic {
using road::flat;
using road::horizontal;
using road::side;
using road::Path;
using road::Graph;
using road::Rule;
enum Vehicle {Compact,Sedan,Hatch,Wagon,SUV,Pickup,Van,Lorry,Bike,Taxi,Bus,Police,Ambulance,Fire,Utility};
inline float body(int kind){
    constexpr float sizes[]={3.6f,4.56f,3.95f,4.8f,4.7f,5.24f,5.32f,7.35f,2.17f,4.48f};
    return sizes[kind%10];
}
struct Settings {
    int cars=100,people=100,parked=100,carRange=720,walkRange=360,vehicles=2,humans=2,mode=1;
    bool animate=true,automatic=true;
    float factor=1;
    void measure(float fps){
        if(!automatic)factor=1;
        else if(fps>1&&fps<22)factor=max(.3f,factor-.1f);
        else if(fps>29)factor=min(1.f,factor+.05f);
    }
    bool shown(uint32_t id,bool foot,bool stationary,float dist)const{
        int share=foot?people:(stationary?parked:cars);
        return dist<=(foot?walkRange:carRange)&&scramble(id)%10000<share*100*(automatic?factor:1.f);
    }
};
struct Trace {
    Path p;
    vector<float> ds;
    vector<pair<float,float>> crossings;
    void add(V v){
        float d=p.empty()?0:road::len(v-p.back());
        if(!p.empty()&&d<.002f)return;
        ds.push_back(p.empty()?0:ds.back()+d);p.push_back(v);
    }
    float length()const{return ds.empty()?0:ds.back();}
    V pos(float d)const{
        if(p.empty())return {};
        if(d<=0)return p.front();
        if(d>=length())return p.back();
        size_t i=upper_bound(ds.begin(),ds.end(),d)-ds.begin();
        return p[i-1]+(p[i]-p[i-1])*((d-ds[i-1])/(ds[i]-ds[i-1]));
    }
    V axis(float d)const{
        d=clamp(d,0.f,length());
        return unit(horizontal(pos(d+.4f)-pos(d-.4f)));
    }
    float project(V q)const{
        float best=1.e9f,station=0;
        for(size_t i=1;i<p.size();i++){
            float t=road::fraction(q,p[i-1],p[i]);
            V diff=p[i-1]+(p[i]-p[i-1])*t-q;
            if(dot(diff,diff)<best){best=dot(diff,diff);station=mix(ds[i-1],ds[i],t);}
        }
        return station;
    }
};
struct Track:Trace {
    int edge=0,lane=0,from=0,to=0,phase=0;
    float baseLimit=0,limit=0,offset=0,condition=100;
    float hazard=1;
    bool closed=false,foot=false,reserved=false,rails=false,train=false;
    Rule rule=Rule::Open;
    vector<int> next,adjacent;
};
struct Port {int track=-1;float d=0;uint64_t site=0;int space=-1;};
struct Space {V p,axis;Port entry;uint32_t owner=0;int sidewalk=-1;bool curb=false,municipal=false,dock=false;
    int parking=0;V gate{};};
struct Arm {int edge;V center,out;float width,walk;};
struct Junction {
    vector<Arm> arms;
    bool signal=false;
    int waiting=0,walkers=0;
    vector<int> crossing;
    uint32_t priorityUnit=0,passed=0;
    float totalWait=0;
    int queue[2]{},priorityPhase=-1,rank=0;
    bool powered=true;
    road::Program plan;
    float wave=0;int transitPhase=-1;
    float bias=0,lastCycle=-1;
    float period()const{return plan.green+plan.cross+2*plan.yellow+3*plan.guard+plan.walkTime;}
    // Map custom timing into the canonical shader phase coordinates.
    float phaseTime(float t)const{
        float n=fmodf(t+plan.offset+wave,period());
        for(int group=0;group<2;++group){
            float g=group?plan.cross-bias:plan.green+bias;
            if(n<g)return 10*group+3;
            n-=g;if(n<plan.yellow)return 10*group+8;
            n-=plan.yellow;if(n<plan.guard)return 27;
            n-=plan.guard;
        }
        return n<plan.walkTime?21:27;
    }
    void adapt(float time,bool night,bool adaptive,bool emergency){
        float pass=floorf((time+plan.offset+wave)/period());
        if(lastCycle==pass)return;
        lastCycle=pass;bias=0;
        if(plan.mode==2||(plan.mode==0&&adaptive)||(plan.mode==4&&night))bias=(queue[0]-queue[1])*1.5f;
        if(plan.mode==5&&transitPhase>=0)bias=transitPhase?-5:5;
        if((plan.mode==6||emergency)&&priorityPhase>=0)bias=priorityPhase?-6:6;
        bias=clamp(bias,3-plan.green,plan.cross-3);
    }
    float delay=0;
};
struct Network {
    float sensitivity=1;
    vector<Track> lanes;
    vector<Junction> nodes;
    vector<vector<int>> byEdge;
    unordered_map<uint64_t,int> lookup;
    vector<Port> entries,walks,inbound,outbound;
    unordered_set<int> spurs;
    vector<Space> spaces;
    vector<float> load,heat;
    unordered_map<uint64_t,int> junctionMap;
    void build(const Surface &s,const Graph &g){
        *this=Network{};
        nodes.resize(g.nodes.size());byEdge.resize(g.edges.size());heat.resize(g.edges.size());
        road::Geometry geom(s);
        for(int e=0;e<int(g.edges.size());e++){
            auto &edge=g.edges[e];lookup[edge.uid]=e;
            auto p=geom.trimmed(g,e);
            auto &k=road::types[edge.type];
            for(int end:{edge.from,edge.to}){
                bool forward=end==edge.from;V q=forward?p.front():p.back();
                V axis=unit(horizontal((forward?p[1]:p[p.size()-2])-q));
                nodes[end].arms.push_back({e,q,axis,edge.frontage(),edge.type<=3?k.side:0});
                if(g.spur(end)>=0)spurs.insert(end);
                nodes[end].signal|=g.rule(end,e)==Rule::Signal;
                auto key=g.junctionKey(end);junctionMap[key]=end;
                if(g.programs.count(key))nodes[end].plan=g.programs.at(key);
            }
            for(int j=0;j<int(edge.lanes.size());j++){
                auto &l=edge.lanes[j];
                Track a;a.edge=e;a.lane=j;a.from=l.from;a.to=l.to;a.foot=l.foot;a.offset=l.offset;
                a.rails=edge.corridor>=3&&!l.foot;
                if(!l.foot&&edge.corridor){
                    bool outer=true,inner=true;
                    for(auto &other:edge.lanes)if(!other.foot&&other.from==l.from){
                        if(fabsf(other.offset)>fabsf(l.offset))outer=false;
                        if(fabsf(other.offset)<fabsf(l.offset))inner=false;
                    }
                    a.train=edge.corridor>=5&&inner;
                    a.rails=a.rails&&inner&&!a.train;
                    a.reserved=edge.corridor==2||(edge.corridor==1&&outer)||(edge.corridor>=4&&inner);
                }
                a.baseLimit=a.limit=l.foot?1.6f:k.speed/3.6f;a.rule=g.rule(l.to,e);a.phase=g.phase(l.to,e);
                for(size_t i=0;i<p.size();i++){
                    size_t q=l.from==edge.from?i:p.size()-1-i;
                    a.add(geom.roadPoint(p[q],side(road::tangent(p,q))*l.offset,l.foot&&edge.type<=3?.17f:.015f));
                }
                if(a.length()<.10f)continue;
                int idx=int(lanes.size());byEdge[e].push_back(idx);
                if(a.length()>10){
                    auto border=[&](int node){
                        V q=g.nodes[node].p;return g.nodes[node].edges.size()==1&&max(fabsf(q.x),fabsf(q.z))>=s.region.extent-12;
                    };
                    if(border(a.from))inbound.push_back({idx,0});
                    if(border(a.to))outbound.push_back({idx,a.length()});
                    auto &ports=l.foot?walks:entries;
                    if(g.nodes[a.from].edges.size()==1)ports.push_back({idx,2});
                    if(g.nodes[a.to].edges.size()==1)ports.push_back({idx,a.length()-2});
                }
                lanes.push_back(std::move(a));
            }
        }
        for(auto &node:nodes)sort(node.arms.begin(),node.arms.end(),[](const Arm &a,const Arm &b){
            return atan2f(a.out.z,a.out.x)<atan2f(b.out.z,b.out.x);
        });
        for(int i=0;i<int(lanes.size());i++){
            auto &a=lanes[i];
            for(int e:g.nodes[a.to].edges)for(int k:byEdge[e]){
                auto &b=lanes[k];if(b.from!=a.to||a.foot!=b.foot||a.edge==b.edge)continue;
                // No U turns, no reversing into one-way lanes, no walk links through express roads.
                if(dot(a.axis(a.length()),b.axis(0))<-.965f)continue;
                if(spurs.count(a.to)){
                    if(a.foot&&flat(a.p.back()-b.p.front())>8)continue;
                    if(!a.foot&&flat(a.p.back()-b.p.front())>1.8f)continue;
                }else if(a.foot){
                    bool blocked=false;
                    for(int between:corners(i,k))if(nodes[a.to].arms[between].walk<=0)blocked=true;
                    if(blocked)continue;
                }
                if(!a.foot&&g.nodes[a.to].edges.size()==2&&g.edges[a.edge].type!=g.edges[b.edge].type){
                    int inCount=0,outCount=0,inRank=0,outRank=0;
                    for(int id:byEdge[a.edge])if(!lanes[id].foot&&lanes[id].to==a.to){
                        ++inCount;inRank+=fabsf(lanes[id].offset)<fabsf(a.offset);
                    }
                    for(int id:byEdge[b.edge])if(!lanes[id].foot&&lanes[id].from==b.from){
                        ++outCount;outRank+=fabsf(lanes[id].offset)<fabsf(b.offset);
                    }
                    if(!road::types[g.edges[a.edge].type].oneWay&&!road::types[g.edges[b.edge].type].oneWay&&
                       (inCount>=outCount?min(inRank,outCount-1)!=outRank:min(outRank,inCount-1)!=inRank))continue;
                }
                a.next.push_back(k);
            }
            for(int k:byEdge[a.edge]){
                auto &b=lanes[k];
                if(!a.foot&&!b.foot&&i!=k&&b.from==a.from&&fabsf(b.offset-a.offset)<4.6f)a.adjacent.push_back(k);
            }
        }
        load.resize(lanes.size());
    }
    vector<int> corners(int i,int k)const{
        auto &a=lanes[i];auto &b=lanes[k];auto &arms=nodes[a.to].arms;
        vector<int> out;
        if(spurs.count(a.to))return out;
        for(int j=0;j<int(arms.size());j++)if(arms[j].edge==a.edge){
            for(int step=1;step<int(arms.size());step++){
                int m=(j+int(arms.size())-step)%int(arms.size());
                if(arms[m].edge==b.edge)break;
                out.push_back(m);
            }
            break;
        }
        return out;
    }
    Trace turn(int i,int k,const Surface &s)const{
        Trace path;auto &a=lanes[i];auto &b=lanes[k];
        V x=a.p.back(),y=b.p.front(),u=a.axis(a.length()),v=b.axis(0);
        path.add(x);
        auto arc=[&](V end,V incoming,V outgoing,float scale){
            V start=path.p.back();float r=min(flat(end-start)*scale,24.f);
            int count=clamp(int(flat(end-start)/.65f),4,64);
            for(int j=1;j<count;j++){
                float t=float(j)/count,c=1-t;
                V q=start*(c*c*c)+(start+incoming*r)*(3*t*c*c)+(end-outgoing*r)*(3*t*t*c)+end*(t*t*t);
                if(start.y>=s.ground(start.x,start.z)-.25f&&end.y>=s.ground(end.x,end.z)-.25f)
                    q.y=max(q.y,s.ground(q.x,q.z)+(a.foot?.30f:.16f));
                path.add(q);
            }
            path.add(end);
        };
        if(a.foot){
            for(int m:corners(i,k)){
                auto &arm=nodes[a.to].arms[m];V d=arm.out,n=side(d);
                float w=arm.width-arm.walk*.5f;
                V left=arm.center+n*w,right=arm.center-n*w;
                left.y+=.31f;right.y+=.31f;
                arc(left,u,d,.35f);float start=path.length();
                for(int j=0;j<=12;j++){
                    V q=left+(right-left)*(float(j)/12)-d*1.62f;
                    float h=s.ground(q.x,q.z);
                    if(fabsf(arm.center.y-h)<1)q.y=h+.20f;
                    path.add(q);
                }
                path.add(right);path.crossings.emplace_back(start,path.length());u=d*(-1);
            }
        }
        arc(y,u,v,a.foot?.35f:.44f);return path;
    }
    vector<int> route(Port a,Port dest,int permit=0)const{
        if(a.track<0||dest.track<0||a.track>=int(lanes.size())||dest.track>=int(lanes.size()))return {};
        auto allowed=[&](int i){auto &l=lanes[i];
            if(l.closed&&i!=a.track&&i!=dest.track)return false;
            if(permit==4)return !l.foot&&!l.train;
            if(permit==2)return l.rails;
            if(permit==3)return l.train;
            return !l.reserved||(permit==1&&!l.rails&&!l.train);};
        if(!allowed(a.track)||!allowed(dest.track))return {};
        if(a.track==dest.track)return dest.d>a.d+3?vector<int>{a.track}:vector<int>{};
        if(lanes[a.track].foot!=lanes[dest.track].foot)return {};
        using Choice=pair<float,int>;
        priority_queue<Choice,vector<Choice>,greater<Choice>> open;
        vector<float> cost(lanes.size(),1.e20f);
        vector<int> parent(lanes.size(),-1);
        cost[a.track]=0;open.emplace(0,a.track);
        while(!open.empty()){
            auto [t,i]=open.top();open.pop();
            if(t>cost[i])continue;
            if(i==dest.track){
                vector<int> result;
                for(int j=i;j>=0;j=parent[j])result.push_back(j);
                reverse(result.begin(),result.end());return result;
            }
            auto &l=lanes[i];
            for(int j:l.next){
                if(!allowed(j))continue;
                auto &b=lanes[j];
                float len=j==dest.track?dest.d:b.length();
                float wait=l.rule==Rule::Signal?5:l.rule==Rule::Yield?2:0;
                float risk=b.foot?0.f:(b.condition<1?90.f:(100-b.condition)*.09f);
                float c=t+(len/max(.2f,b.limit*b.hazard))*(1+4*sensitivity*load[j])*(b.reserved?.65f:1.f)+risk+wait*(permit==4?.25f:1.f)+flat(l.p.back()-b.p.front())/min(b.limit,7.f);
                if(c>=cost[j])continue;
                cost[j]=c;parent[j]=i;open.emplace(c,j);
            }
        }
        return {};
    }
    int outer(int edge,bool foot,V q)const{
        float best=1e9;int result=-1;
        for(int i:byEdge[edge]){
            auto &l=lanes[i];if(l.foot!=foot||l.length()<12)continue;
            float t=l.project(q);float d=road::len(l.pos(t)-q);
            if(d<best){best=d;result=i;}
        }
        return result;
    }
    void endpoints(const Graph &g,const zone::Grid &grid,const city::District &city){
        auto port=[&](int e,V q,bool ped,uint64_t site){
            int i=outer(e,ped,q);if(i<0)return Port{};
            float t=clamp(lanes[i].project(q),3.f,lanes[i].length()-3);
            Port p{i,t,site};(ped?walks:entries).push_back(p);return p;
        };
        auto bay=[&](int e,V p,V axis,Port link,bool curb){
            if(link.track<0)return;
            int foot=outer(e,true,p);if(foot<0)return;
            auto &l=lanes[link.track];
            if(link.d<5||l.length()-link.d<5)return;
            if(dot(p-l.pos(link.d),side(l.axis(link.d)))<0&&road::types[g.edges[e].type].lanes>2)return;
            link.space=int(spaces.size());spaces.push_back({p,axis,link,0,foot,curb});
        };
        for(auto &pair:city.lots){
            auto &b=pair.second;
            if(b.phase!=city::Phase::Ready||!lookup.count(b.roadUID))continue;
            int e=lookup.at(b.roadUID);
            port(e,b.streetGate,true,b.key);port(e,b.streetGate,false,b.key);
            if(b.design.parking){
                auto entry=port(e,b.ramp(),false,b.key);int sidewalk=outer(e,true,b.ramp());
                if(entry.track>=0&&sidewalk>=0)for(int j=0;j<b.bays();j++){
                    entry.space=int(spaces.size());
                    spaces.push_back({b.stall(j),b.facing(),entry,0,sidewalk,false,false,false,b.design.parking,b.ramp()});
                }
                continue;
            }
            float plaza=b.depth*.5f+b.setback();
            if((b.industrial()||b.shop())&&b.key==b.frontageKey&&b.width>=16&&plaza>=3.45f){
                V p=b.local(-b.width*.20f,.055f,b.setback()-plaza*.5f);
                auto entry=port(e,p,false,b.key);
                if(entry.track>=0){
                    int sidewalk=outer(e,true,p);entry.space=int(spaces.size());
                    V axis=side(b.facing())*(-1);
                    if(dot(lanes[entry.track].axis(entry.d),axis)<0)axis=axis*(-1);
                    spaces.push_back({p,axis,entry,0,sidewalk,false,false,true});
                }
            }
            if(b.bays()){
                int n=b.bays();
                for(int j=0;j<n;j++){
                    V p=b.local(b.width*.264f+(j+.5f-n*.5f)*2.48f,.06f,b.setback()-plaza*.5f);
                    bay(e,p,b.facing(),port(e,p,false,b.key),false);
                }
            }
        }
        // Small corner shops use a designated off-street receiving bay
        // on vacant frontage. Never create a road-centre loading point.
        unordered_set<uint64_t> served;
        for(auto &sp:spaces)if(sp.dock)served.insert(sp.entry.site);
        unordered_map<int,vector<const city::Site*>> missing;
        for(auto &item:city.lots){
            auto &b=item.second;
            if(b.phase!=city::Phase::Ready||b.design.parking||served.count(b.key)||
               !lookup.count(b.roadUID)||(!b.shop()&&!b.industrial()))continue;
            missing[lookup.at(b.roadUID)].push_back(&b);
        }
        for(auto &p:grid.plots){
            if(p.depth!=1||p.state!=zone::State::Unbuilt||p.use!=zone::Use::Vacant||!p.access||p.column%3!=1||!lookup.count(p.roadUID))continue;
            int e=lookup.at(p.roadUID);if(g.edges[e].type>3)continue;
            V q=p.center-side(p.axis)*(p.bank?2.52f:-2.52f);
            int i=outer(e,false,q);if(i<0)continue;
            float d=lanes[i].project(q);
            if(fabsf(q.y-lanes[i].pos(d).y)>.55f)continue;
            const city::Site *receiver=nullptr;float best=44;
            if(missing.count(e))for(auto b:missing.at(e)){
                float range=flat(b->streetGate-q);
                if(!served.count(b->key)&&range<best&&dot(b->back,q-lanes[i].pos(d))>0){best=range;receiver=b;}
            }
            if(receiver){
                int sidewalk=outer(e,true,p.center);
                if(sidewalk>=0){
                    Port link{i,d,receiver->key,int(spaces.size())};
                    spaces.push_back({p.center+V{0,.08f,0},lanes[i].axis(d),link,0,sidewalk,false,false,true});
                    served.insert(receiver->key);continue;
                }
            }
            bay(e,q,lanes[i].axis(d),{i,d},true);
        }
    }
};
}
