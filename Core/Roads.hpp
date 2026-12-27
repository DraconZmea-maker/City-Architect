#pragma once
#include <functional>
#include <unordered_map>
#include "Signal.h"
#include "World.hpp"
#include <array>
#include <deque>
#include <optional>

namespace ca::road {
struct Profile {
    const char *name;
    int lanes, speed, rate;
    float width, median, side;
    bool oneWay, express, lights;
};
inline constexpr Profile types[]={
    {"Улица · 2",2,40,32,12,0,2.5f,false,false,true},
    {"Проспект · 4",4,50,58,21,1,3,false,false,true},
    {"Бульвар · 6",6,60,85,30,3,3,false,false,true},
    {"Односторонняя",2,40,29,11,0,2,true,false,true},
    {"Трасса · 2",2,90,54,13,0,2.5f,false,true,false},
    {"Трасса · 4",4,110,92,24,2,3.5f,false,true,false},
    {"Трасса · 6",6,120,134,33,3,3.75f,false,true,false},
    {"Грунтовая",2,30,11,7,0,.6f,false,false,false},
    {"Аллея",0,5,8,4,0,.25f,false,false,true}
};
constexpr int dirt=7, walk=8;
enum Mode {Line, Curve, Chain, Free, Replace, Remove, Complex, Parallel, Circle, Clover, Diamond, Trumpet};
inline float len(V a){return sqrtf(dot(a,a));}
inline float flat(V p){return hypotf(p.x,p.z);}
inline V horizontal(V p){return {p.x,0,p.z};}
inline V side(V d){return {-d.z,0,d.x};}
inline float det(V a,V b){return a.x*b.z-a.z*b.x;}
inline V onGround(const Surface &s,V p){p.y=s.ground(p.x,p.z);return p;}
inline float fraction(V p,V a,V b){
    V d=horizontal(b-a);
    return clamp(dot(p-a,d)/max(dot(d,d),1e-8f),0.f,1.f);
}
using Path=vector<V>;
inline float metres(const Path &p){
    float sum=0;
    for(size_t i=1;i<p.size();i++)sum+=len(p[i]-p[i-1]);
    return sum;
}
// Coordinates in [0,1] from the upper left of the drawable.
inline optional<V> pick(const Surface &s,CameraFrame c,float x,float y,float lift=0){
    V d=unit(c.forward+c.right*((2*x-1)*c.tx)+c.up*((1-2*y)*c.ty));
    c.eye.y-=lift;
    float nearT=0,farT=12000;
    auto slab=[&](float v,float a){
        if(fabsf(a)<1e-7f)return fabsf(v)<=Surface::half;
        float l=(-Surface::half-v)/a,h=(Surface::half-v)/a;
        nearT=max(nearT,min(l,h));farT=min(farT,max(l,h));return nearT<=farT;
    };
    if(!slab(c.eye.x,d.x)||!slab(c.eye.z,d.z))return {};
    for(float t=nearT;t<=farT+2;t+=2){
        V p=c.eye+d*min(t,farT);
        if(p.y>max(0.f,s.ground(p.x,p.z)))continue;
        float lo=max(t-2,nearT),hi=min(t,farT);
        for(int i=0;i<14;i++){
            float mid=(lo+hi)/2;V q=c.eye+d*mid;
            if(q.y>max(0.f,s.ground(q.x,q.z)))lo=mid;else hi=mid;
        }
        return onGround(s,c.eye+d*hi);
    }
    return {};
}
struct Lane {int from,to;float offset,width;bool foot;};
enum class Rule {Open,Priority,Signal,Yield};
struct Turn { int inEdge,inLane,outEdge,outLane;Rule rule;int phase; };
struct Node {V p;vector<int> edges;};
struct Edge {
    int type,from,to;
    Path path;
    vector<Lane> lanes;
    bool ring=false;
    uint64_t uid=0;
    uint64_t origin=0; // stable parent for frontage and zoning after a split
    float startStation=0;
    unsigned services=0;
    int corridor=0; // 1 bus, 2 transit only, 3 shared rails, 4 reserved rails
    float utilityWear[3]={100,100,100};
    // Offsets from the centre line for later land, utility and transit queries.
    float frontage()const{return types[type].width*.5f;}
    bool transitEligible()const{return type!=walk&&type!=dirt;}
    float serviceOffset()const{return frontage()-types[type].side*.5f;}
    // Parameter along path in units of sample intervals, including fractional parts.
    V at(float t)const{
        size_t i=min(size_t(t),path.size()-2);
        return path[i]+(path[i+1]-path[i])*(t-i);
    }
};
struct Hit {int index=-1;float t=0,distance=1e9f;V p{};};
struct Program {
    int mode=0,kind=0,offset=0;
    float green=7.5f,cross=7.5f,yellow=1.5f,guard=1,walkTime=6;
    float minRed()const{return 3+yellow+3*guard+walkTime;}
    float red()const{return cross+yellow+3*guard+walkTime;}
    void setDuration(int tag,float seconds){
        float former=red();
        mode=1;
        if(tag==580)green=clamp(seconds,4.f,90.f);
        if(tag==582)yellow=clamp(seconds,1.f,7.f);
        if(tag==584)walkTime=clamp(seconds,4.f,35.f);
        cross=clamp((tag==581?seconds:former)-yellow-3*guard-walkTime,3.f,120.f);
    }
};
struct Graph {
    unordered_map<uint64_t,Program> programs;
    unordered_map<uint64_t,bool> signals;
    uint64_t junctionKey(int j)const{
        auto p=nodes[j].p;
        return (uint64_t(lroundf((p.x+2048)*32))<<40)|(uint64_t(lroundf((p.z+2048)*32))<<20)|uint64_t(lroundf((p.y+128)*32));
    }
    bool eligible(int j)const{
        if(j<0||j>=int(nodes.size())||nodes[j].edges.size()<3||spur(j)>=0)return false;
        for(int k:nodes[j].edges)if(edges[k].ring||types[edges[k].type].express)return false;
        return true;
    }
    bool toggleSignal(int j){
        if(!eligible(j))return false;
        bool enable=rule(j,nodes[j].edges.front())!=Rule::Signal;
        signals[junctionKey(j)]=enable;return true;
    }
    vector<Node> nodes;
    vector<Edge> edges;
    int node(V p){
        for(size_t i=0;i<nodes.size();++i)if(flat(nodes[i].p-p)<.08f&&fabsf(nodes[i].p.y-p.y)<.65f)return int(i);
        nodes.push_back({p,{}});return int(nodes.size()-1);
    }
    static uint64_t serial(uint64_t floor=0){static uint64_t counter=0;counter=max(counter,floor);return ++counter;}
    void add(int type,Path p,bool ring=false,uint64_t origin=0,float station=0){
        if(p.size()<2||metres(p)<.08f)return;
        int a=node(p.front()),b=node(p.back()),id=int(edges.size());
        p.front()=nodes[a].p;p.back()=nodes[b].p;
        nodes[a].edges.push_back(id);nodes[b].edges.push_back(id);
        Edge e{type,a,b,std::move(p),{},ring,serial()};
        e.origin=origin?origin:e.uid;e.startStation=station;
        auto k=types[type];
        float w=(k.width-2*k.side-k.median)/max(1,k.lanes);
        for(int i=0;i<k.lanes;i++){
            bool right=i>=k.lanes/2,forward=right||k.oneWay;
            float offset=(i+.5f-k.lanes*.5f)*w+(right?.5f:-.5f)*k.median;
            e.lanes.push_back({forward?a:b,forward?b:a,offset,w,false});
        }
        if(type==walk||type<=3){
            for(int sign:{-1,1}){
                float width=type==walk?k.width*.5f:k.side;
                float x=sign*(k.width-width)*.5f;
                e.lanes.push_back({sign>0?a:b,sign>0?b:a,x,width,true});
            }
        }
        edges.push_back(std::move(e));
    }
    V direction(int j,int id)const{
        const auto &e=edges[id];auto &p=e.path;
        return unit(horizontal(e.from==j?p[1]-p[0]:p[p.size()-2]-p.back()));
    }
    // A path ending on a pavement is a foot connection, not a motor junction.
    int spur(int j)const{
        auto &v=nodes[j].edges;if(v.size()!=3)return -1;
        int path=-1,a=-1,b=-1;
        for(int k:v){
            if(edges[k].type==walk)path=k;
            else if(a<0)a=k;else b=k;
        }
        if(path<0||b<0||edges[a].type!=edges[b].type||edges[a].type>3||
           dot(direction(j,a),direction(j,b))>-.97f)return -1;
        return path;
    }
    Rule rule(int j,int id)const{
        auto &n=nodes[j];
        if(n.edges.size()==2&&signals.count(junctionKey(j))&&signals.at(junctionKey(j)))return Rule::Signal;
        if(n.edges.size()<3||spur(j)>=0)return Rule::Open;
        bool round=false,express=false;float widest=0;
        for(int k:n.edges){
            round|=edges[k].ring;express|=types[edges[k].type].express;
            widest=max(widest,edges[k].frontage());
        }
        if(round)return edges[id].ring?Rule::Priority:Rule::Yield;
        auto it=signals.find(junctionKey(j));
        if(!express&&(it!=signals.end()?it->second:n.edges.size()>=4||widest>=10))return Rule::Signal;
        return edges[id].frontage()>=widest?Rule::Priority:Rule::Yield;
    }
    int phase(int j,int id)const{
        return fabsf(dot(direction(j,id),direction(j,nodes[j].edges.front())))>.72f?0:1;
    }
    vector<Turn> turns(int j)const{
        vector<Turn> out;
        for(int a:nodes[j].edges)for(int b:nodes[j].edges)if(a!=b){
            auto &in=edges[a].lanes;auto &to=edges[b].lanes;
            for(size_t i=0;i<in.size();i++)if(in[i].to==j)
                for(size_t k=0;k<to.size();k++)if(to[k].from==j&&in[i].foot==to[k].foot)
                    out.push_back({a,int(i),b,int(k),rule(j,a),phase(j,a)});
        }
        return out;
    }
    Hit closest(V p,float radius,bool select=false)const{
        Hit h;
        for(size_t j=0;j<edges.size();j++){
            auto &e=edges[j];auto &v=e.path;
            for(size_t i=1;i<v.size();i++){
                float t=fraction(p,v[i-1],v[i]);V q=v[i-1]+(v[i]-v[i-1])*t;
                float d=flat(q-p);
                if(d<=radius+(select?types[e.type].width/2:0)&&
                    (d<h.distance-.02f||(fabsf(d-h.distance)<.02f&&fabsf(q.y-p.y)<fabsf(h.p.y-p.y))))
                    h={int(j),float(i-1)+t,d,q};
            }
        }
        return h;
    }
    void reindex(){
        nodes.clear();
        for(size_t i=0;i<edges.size();++i){
            Edge &e=edges[i];int a=e.from;
            e.from=node(e.path.front());e.to=node(e.path.back());
            e.path.front()=nodes[e.from].p;e.path.back()=nodes[e.to].p;
            for(auto &lane:e.lanes){
                bool forward=lane.from==a;
                lane.from=forward?e.from:e.to;lane.to=forward?e.to:e.from;
            }
            nodes[e.from].edges.push_back(int(i));nodes[e.to].edges.push_back(int(i));
        }
    }
    int crossing(V point){
        auto h=closest(point,12,true);if(h.index<0)return -1;
        auto old=edges.at(h.index);
        if(old.ring||old.type>3)return -1;
        for(int j:{old.from,old.to})if(flat(nodes[j].p-h.p)<18){
            if(nodes[j].edges.size()!=2&&!eligible(j))return -1;
            signals[junctionKey(j)]=true;
            return j;
        }
        Path left,right;
        for(size_t i=0;i<old.path.size();i++){
            if(float(i)<h.t&&flat(old.path[i]-h.p)>.2f)left.push_back(old.path[i]);
            if(float(i)>h.t&&flat(old.path[i]-h.p)>.2f)right.push_back(old.path[i]);
        }
        left.push_back(h.p);right.insert(right.begin(),h.p);
        if(left.size()<2||right.size()<2)return -1;
        edges.erase(edges.begin()+h.index);reindex();
        for(int pass=0;pass<2;pass++){
            add(old.type,pass?right:left,false,old.origin,old.startStation+(pass?metres(left):0));
            auto &segment=edges.back();segment.services=old.services;segment.corridor=old.corridor;
            copy_n(old.utilityWear,3,segment.utilityWear);
        }
        int j=edges.back().from;signals[junctionKey(j)]=true;return j;
    }
    Graph change(int id,int type)const{
        Graph g=*this;
        g.edges.erase(g.edges.begin()+id);g.reindex();
        if(type>=0)g.add(type,edges[id].path,edges[id].ring,edges[id].origin,edges[id].startStation);
        return g;
    }
    size_t footprint()const{
        size_t bytes=edges.capacity()*sizeof(Edge)+nodes.capacity()*sizeof(Node);
        for(auto &e:edges)bytes+=e.path.capacity()*sizeof(V)+e.lanes.capacity()*sizeof(Lane);
        for(auto &n:nodes)bytes+=n.edges.capacity()*sizeof(int);
        return bytes;
    }
    // Compare projected extents of almost parallel sections. A transverse
    // intersection is a junction, but a ribbon riding on another is invalid.
    static bool ridesOn(const Path &p,const Path &q,float clearance){
        if(p.size()<2||q.size()<2)return false;
        float run=0,limit=min(24.f,min(metres(p),metres(q))*.72f);
        for(size_t i=1;i<p.size();i++){
            V v=p[i]-p[i-1],m=p[i-1]+v*.5f;
            bool touches=false;
            for(size_t j=1;j<q.size();j++){
                V w=q[j]-q[j-1];
                if(fabsf(m.x-q[j].x)>clearance+fabsf(w.x)||fabsf(m.z-q[j].z)>clearance+fabsf(w.z))continue;
                float t=fraction(m,q[j-1],q[j]);
                V d=m-(q[j-1]+w*t);
                if(flat(d)>=clearance-.04f||fabsf(d.y)>=5.5f)continue;
                if(fabsf(dot(horizontal(d),unit(horizontal(w))))>.04f)continue;
                if(fabsf(dot(unit(horizontal(v)),unit(horizontal(w))))>.9975f){touches=true;break;}
            }
            run=touches?run+flat(v):0;
            if(run>limit)return true;
        }
        return false;
    }
    // Split both centre lines at every actual crossing, including T connections.
    bool join(int type,const Path &line,const Surface &,bool ring=false){
        struct Cut {float t;V p;};
        vector<vector<Cut>> cuts(edges.size()+1);
        auto cut=[&](size_t j,float t,V p){cuts[j].push_back({t,p});};
        for(size_t j=0;j<edges.size();j++){
            const Path &p=edges[j].path;
            if(!ring&&!edges[j].ring&&ridesOn(line,p,edges[j].frontage()+types[type].width*.5f))return false;
            for(size_t a=1;a<p.size();a++){
                V u=p[a]-p[a-1];
                for(size_t b=1;b<line.size();b++){
                    V v=line[b]-line[b-1],w=line[b-1]-p[a-1];
                    if(fabsf(w.x)>fabsf(u.x)+fabsf(v.x)+.1f||fabsf(w.z)>fabsf(u.z)+fabsf(v.z)+.1f)continue;
                    float D=det(u,v);
                    if(fabsf(D)<1e-5f){
                        if(fabsf(det(u,w))<.01f*flat(u)&&fabsf(w.y)<5.5f){
                            float lo=fraction(line[b-1],p[a-1],p[a]),hi=fraction(line[b],p[a-1],p[a]);
                            if(fabsf(lo-hi)*flat(u)>.05f)return false;
                        }
                        continue;
                    }
                    float x=det(w,v)/D,y=det(w,u)/D;
                    if(x<-.0002f||y<-.0002f||x>1.0002f||y>1.0002f)continue;
                    V q=p[a-1]+u*clamp(x,0.f,1.f);
                    float height=fabsf(q.y-(line[b-1]+v*clamp(y,0.f,1.f)).y);
                    if(height>=5.5f)continue;
                    if(height>.65f)return false;
                    cut(j,a-1+clamp(x,0.f,1.f),q);cut(edges.size(),b-1+clamp(y,0.f,1.f),q);
                }
            }
            for(int i:{0,int(line.size()-1)}){
                V q=line[i];
                for(size_t k=1;k<p.size();k++){
                    float t=fraction(q,p[k-1],p[k]);
                    if(len(p[k-1]+(p[k]-p[k-1])*t-q)<.04f)cut(j,k-1+t,q);
                }
            }
        }
        const size_t oldCount=edges.size();
        Graph next;
        auto split=[&](size_t j,int kind,const Path &p){
            auto &list=cuts[j];
            bool circular=j<oldCount?edges[j].ring:ring;
            if(j<oldCount&&none_of(list.begin(),list.end(),[&](Cut c){return c.t>.001f&&c.t<float(p.size()-1)-.001f;})){
                next.edges.push_back(std::move(edges[j]));return;
            }
            list.push_back({0,p.front()});list.push_back({float(p.size()-1),p.back()});
            sort(list.begin(),list.end(),[](const Cut& a,const Cut& b){return a.t<b.t;});
            Cut last=list.front();
            uint64_t parent=j<oldCount?edges[j].origin:serial();
            float offset=j<oldCount?edges[j].startStation:0;
            vector<float> along(p.size());
            for(size_t k=1;k<p.size();k++)along[k]=along[k-1]+flat(p[k]-p[k-1]);
            for(size_t k=1;k<list.size();k++){
                Cut e=list[k];
                if(e.t-last.t<.0005f)continue;
                Path part{last.p};
                for(size_t i=size_t(last.t)+1;i<e.t;i++)
                    if(flat(p[i]-part.back())>.03f&&flat(e.p-p[i])>.03f)part.push_back(p[i]);
                part.push_back(e.p);
                size_t index=min(size_t(last.t),p.size()-2);
                float station=offset+mix(along[index],along[index+1],last.t-index);
                next.add(kind,std::move(part),circular,parent,station);last=e;
            }
        };
        for(size_t j=0;j<edges.size();j++)split(j,edges[j].type,edges[j].path);
        split(edges.size(),type,line);
        next.signals=signals;next.programs=programs;next.reindex();*this=std::move(next);return true;
    }
};
inline Path route(const Surface &s,const Path &points,Mode mode,float tension=1){
    Path result;
    if(points.empty())return result;
    auto append=[&](V p){
        if(result.empty()||flat(p-result.back())>.03f)result.push_back(onGround(s,p));
    };
    append(points.front());
    auto sample=[&](float length,auto f){
        int n=max(1,int(ceilf(length/3.f)));
        for(int i=1;i<=n;i++)append(f(float(i)/n));
    };
    if(mode==Curve&&points.size()==3){
        V a=points[0],c=points[2],mid=(a+c)*.5f,b=mid+(points[1]-mid)*tension;
        sample(flat(b-a)+flat(c-b),[&](float t){float r=1-t;return a*(r*r)+b*(2*t*r)+c*(t*t);});
    }else for(size_t i=1;i<points.size();i++){
        V b=points[i-1],c=points[i];
        if((mode==Free||mode==Complex)&&points.size()>2){
            V a=points[i<2?0:i-2],d=points[min(i+1,points.size()-1)];
            float r=flat(c-b);
            V m=unit(horizontal(c-a))*(r*tension),n=unit(horizontal(d-b))*(r*tension);
            sample(1.5f*r,[=](float t){
                float k=1-t;
                return b*(k*k*(1+2*t))+c*(t*t*(3-2*t))+m*(t*k*k)-n*(k*t*t);
            });
        }else sample(flat(c-b),[=](float t){return b+(c-b)*t;});
    }
    return result;
}
inline const char *validatePath(const Surface &s,int kind,const Path &p){
    float half=types[kind].width/2;
    if(p.size()<2||metres(p)<max(4.f,half))return "Слишком короткий участок";
    for(size_t i=0;i<p.size();i++){
        V f=unit(horizontal(p[min(i+1,p.size()-1)]-p[i?i-1:0]));
        for(float d=-half;d<=half+.01f;d+=half*.5f){
            V v=p[i]+side(f)*d;
            if(max(fabsf(v.x),fabsf(v.z))>s.region.extent-.1f)return "За границей карты";
            if(s.ground(v.x,v.z)<.12f&&p[i].y<1.f&&p[i].y>s.ground(v.x,v.z)-4.5f)
                return "Недостаточный просвет над водой";
        }
        if(i==0)continue;
        V u=p[i]-p[i-1];
        if(fabsf(u.y)>flat(u)*(types[kind].express?.16f:.32f))return "Слишком крутой склон";
        if(i>=2&&dot(unit(horizontal(u)),unit(horizontal(p[i-1]-p[i-2])))<-.77f)return "Слишком резкий поворот";
        for(size_t j=1;j+1<i;j++){
            if(flat(p[j]-p[i])>7.f)continue;
            V v=p[j]-p[j-1],w=p[j-1]-p[i-1];float h=det(u,v);
            if(fabsf(h)<1e-5f)continue;
            float a=det(w,v)/h,b=det(w,u)/h;
            if(a>=0&&a<=1&&b>=0&&b<=1)return "Линия пересекает себя";
        }
    }
    return nullptr;
}
#include "Structures.inc"
struct Editor {
    Graph graph;
    deque<Graph> history;
    Path points,draft;
    Mode mode=Line;
    unsigned services=7;
    int kind=0,selected=-1,corridor=0;
    bool snapRoad=true,grid=false,angles=false,snapNode=true,snapParallel=false,snapHeight=true;
    bool continuous=false,underground=false,automatic=false,carry=false;
    float length=0,level=0,offset=22,tension=1,angle=0,rotation=0;
    int cost=0,ringSize=1;
    vector<Link> links;
    vector<int> removed;
    const char *error=nullptr;
    bool structure()const{return mode>=Circle;}
    bool selecting()const{return mode==Replace||mode==Remove||mode==Parallel;}
    bool ready()const{
        if(error)return false;
        if(structure())return !links.empty();
        if(selecting())return selected>=0&&draft.size()>=2;
        return draft.size()>=2&&points.size()>=(mode==Curve||mode==Complex?3u:2u);
    }
    V snap(const Surface &s,V p,float radius,bool bend=false,int moved=-1)const{
        if(grid){p.x=roundf(p.x/8)*8;p.z=roundf(p.z/8)*8;}
        int last=moved<0?int(points.size())-1:moved-1;
        if(last>=0&&(angles||snapParallel)){
            V a=points[last],d=p-a;
            float base=0;
            if(last>0){V prev=a-points[last-1];base=atan2f(prev.z,prev.x);}
            float raw=atan2f(d.z,d.x);
            float dir=angles?base+roundf((raw-base)/(pi/12))*(pi/12):raw;
            if(snapParallel){
                auto hit=graph.closest(p,90,true);if(hit.index<0)hit=graph.closest(a,90,true);
                if(hit.index>=0){
                    const auto &line=graph.edges[hit.index].path;
                    V v=tangent(line,min(size_t(hit.t),line.size()-1));
                    float heading=atan2f(v.z,v.x);
                    float delta=remainderf(raw-heading,pi/2);
                    if(fabsf(delta)<.16f)dir=raw-delta;
                }
            }
            p=a+V{cosf(dir),0,sinf(dir)}*flat(d);
        }
        if(!bend&&radius>0){
            float best=radius;optional<V> goal;
            if(snapNode)for(auto &n:graph.nodes){
                float d=flat(n.p-p);
                if(d<best&&(!snapHeight||fabsf(n.p.y-p.y)<4.f)){best=d;goal=n.p;}
            }
            if(!goal&&snapRoad){
                // At high zoom a touch may already be on the pavement while
                // the screen-space snap radius is smaller than its half-width.
                auto hit=graph.closest(p,radius);
                if(hit.index<0)hit=graph.closest(p,0,true);
                if(hit.index>=0)goal=hit.p;
            }
            if(goal)return snapHeight?*goal:onGround(s,*goal);
        }
        return onGround(s,p);
    }
    void movePoint(const Surface &s,int i,V p,float radius){
        if(i<0||i>=int(points.size()))return;
        points[i]=structure()?onGround(s,p):snap(s,p,radius,mode==Curve&&i==1,i);
        carry=false;refresh(s);
    }
    void reset(){
        points.clear();draft.clear();links.clear();removed.clear();length=angle=0;cost=0;
        selected=-1;error=nullptr;automatic=carry=false;
    }
    bool integrate(Graph &next,const Surface &s)const{
        if(mode==Remove||mode==Replace){
            next=graph.change(selected,mode==Remove?-1:kind);return true;
        }
        next=graph;
        if(!removed.empty()){
            auto ids=removed;sort(ids.rbegin(),ids.rend());
            for(int id:ids)next.edges.erase(next.edges.begin()+id);
            next.reindex();
        }
        if(!links.empty()){
            for(const auto &l:links)if(!next.join(l.type,l.path,s,l.ring))return false;
            return true;
        }
        if(mode==Chain){
            size_t a=0;
            for(size_t i=1;i<points.size();i++){
                size_t b=a+1;
                while(b<draft.size()&&flat(draft[b]-points[i])>.05f)++b;
                if(b==draft.size()||!next.join(kind,Path(draft.begin()+a,draft.begin()+b+1),s))return false;
                a=b;
            }
            return true;
        }
        return next.join(kind,draft,s);
    }
    void refresh(const Surface &s){
        error=nullptr;draft.clear();links.clear();removed.clear();length=angle=0;cost=0;automatic=false;
        if(structure()){
            if(points.empty())return;
            constexpr float radii[]={14,22,34,48};
            if(mode==Circle)error=roundabout(s,graph,points.front(),radii[ringSize],links,removed);
            else interchange(s,points.front(),mode,rotation,links);
            for(auto &link:links){
                if(!error)error=validatePath(s,link.type,link.path);
                if(mode!=Circle||link.ring){
                    length+=metres(link.path);cost+=int(lroundf(metres(link.path)*types[link.type].rate));
                }
            }
            if(!error){
                Graph tmp;if(!integrate(tmp,s))error="Занято или недостаточный просвет";
            }
            return;
        }
        if(selecting()){
            if(selected<0)return;
            const Edge &e=graph.edges[selected];draft=e.path;
            if(mode==Parallel){
                draft=offsetLine(e.path,offset);
                if(fabsf(offset)<e.frontage()+types[kind].width/2+.5f)error="Увеличьте расстояние между дорогами";
                for(size_t i=0;i<draft.size();i++){
                    float delta=e.path[i].y-onGround(s,e.path[i]).y;
                    draft[i]=onGround(s,draft[i]);draft[i].y+=delta;
                }
            }
            if(mode==Replace&&types[kind].width>types[e.type].width){
                for(auto &other:graph.edges)if(other.uid!=e.uid&&!other.ring&&
                    Graph::ridesOn(e.path,other.path,types[kind].width*.5f+other.frontage()))
                    error="Ширина не помещается между дорогами";
            }
            if(mode==Replace&&e.ring&&!types[kind].oneWay)error="Кольцо должно быть односторонним";
            if(mode==Replace&&e.type==kind&&(!corridor||e.corridor==corridor))error="Выберите другой тип дороги";
        }else draft=route(s,points,mode,tension);
        if(draft.size()>4800){draft.clear();error="Разделите маршрут на несколько частей";return;}
        if(draft.size()<2){if(points.size()>=2)error="Выберите другую точку";return;}
        if(!selecting())error=vertical(s,draft,kind,level,points.front().y,points.back().y,automatic);
        if(mode==Parallel&&level!=0&&!error)error=vertical(s,draft,kind,level,draft.front().y,draft.back().y,automatic);
        if(points.size()>=3){
            auto i=points.size()-1;
            V a=unit(horizontal(points[i-1]-points[i-2])),b=unit(horizontal(points[i]-points[i-1]));
            angle=acosf(clamp(dot(a,b),-1.f,1.f))*180/pi;
        }else if(draft.size()>1){
            V a=draft.back()-draft.front();angle=atan2f(a.z,a.x)*180/pi;
        }
        length=metres(draft);
        cost=mode==Remove?0:int(lroundf(length*types[kind].rate*(automatic||level>0?1.65f:(level<0?2.15f:1))));
        if(mode!=Remove&&!error)error=validatePath(s,kind,draft);
        if(!error&&(mode==Curve||mode==Complex||mode==Free)){
            float halfWidth=types[kind].width/2;
            for(size_t i=2;i<draft.size();i++){
                V a=horizontal(draft[i-1]-draft[i-2]),b=horizontal(draft[i]-draft[i-1]);
                if(fabsf(det(unit(a),unit(b)))*halfWidth>.49f*(flat(a)+flat(b))){
                    error="Сделайте поворот плавнее";break;
                }
            }
        }
        if(!error&&ready()&&mode!=Remove&&mode!=Replace&&!graph.edges.empty()){
            Graph tmp;if(!integrate(tmp,s))error="Дорога занята или просвет меньше 5,5 м";
        }
    }
    void tap(const Surface &s,V p,float radius){
        if(structure()){points={onGround(s,p)};refresh(s);return;}
        if(selecting()){
            selected=graph.closest(p,radius,true).index;
            refresh(s);if(selected<0)error="Коснитесь существующей дороги";return;
        }
        if((mode==Line&&points.size()==2)||(mode==Curve&&points.size()==3))points.pop_back();
        if(points.size()>=128){error="Подтвердите текущий участок";return;}
        V q=snap(s,p,radius,mode==Curve&&points.size()==1);
        if(!points.empty()&&flat(q-points.back())<.5f){error="Точки совпадают";return;}
        points.push_back(q);carry=false;refresh(s);
    }
    bool commit(const Surface &s){
        if(!ready())return false;
        Graph next;
        if(!integrate(next,s)){error="Дорога занята или недостаточный просвет";return false;}
        // Preserve previously laid conduits when a road is split or widened.
        unordered_map<uint64_t,const Edge*> previous;
        for(auto &e:graph.edges)previous[e.origin]=&e;
        // Separate split sections may have different upgrades and utility wear.
        unordered_map<uint64_t,const Edge*> exact;
        for(auto &e:graph.edges)exact[e.uid]=&e;
        for(auto &e:next.edges){
            if(previous.count(e.origin)){
                auto *source=previous.at(e.origin);
                if(exact.count(e.uid))source=exact.at(e.uid);
                else for(auto &old:graph.edges)if(old.origin==e.origin&&old.startStation<=e.startStation+.01f&&
                    (old.startStation>source->startStation||source->startStation>e.startStation+.01f))source=&old;
                e.services=source->services;e.corridor=e.type<=3?source->corridor:0;
                copy_n(source->utilityWear,3,e.utilityWear);
                if(mode==Replace&&corridor&&source==&graph.edges[selected])e.corridor=corridor;
            }else{
                e.services=e.type<=3?services:0;
                if(e.type<=3&&!structure())e.corridor=corridor;
            }
        }
        bool retain=continuous&&!structure()&&!selecting();
        V last=retain?draft.back():V{};
        history.push_back(std::move(graph));
        size_t bytes=0;for(auto &g:history)bytes+=g.footprint();
        while(history.size()>1&&(history.size()>20||bytes>16*1024*1024)){
            bytes-=history.front().footprint();history.pop_front();
        }
        graph=std::move(next);reset();
        if(retain){points.push_back(last);carry=true;}
        return true;
    }
    bool undo(const Surface &s){
        if(carry)reset();
        if(!points.empty()){points.pop_back();refresh(s);return false;}
        if(selected>=0||error){reset();return false;}
        if(history.empty())return false;
        graph=std::move(history.back());history.pop_back();return true;
    }
};
}
