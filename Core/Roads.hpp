#pragma once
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
enum Mode {Line, Curve, Chain, Free, Replace, Remove};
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
inline optional<V> pick(const Surface &s,CameraFrame c,float x,float y){
    V d=unit(c.forward+c.right*((2*x-1)*c.tx)+c.up*((1-2*y)*c.ty));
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
struct Node {V p;vector<int> edges;};
struct Edge {
    int type,from,to;
    Path path;
    vector<Lane> lanes;
    // Parameter along path in units of sample intervals, including fractional parts.
    V at(float t)const{
        size_t i=min(size_t(t),path.size()-2);
        return path[i]+(path[i+1]-path[i])*(t-i);
    }
};
struct Hit {int index=-1;float t=0,distance=1e9f;V p{};};
struct Graph {
    vector<Node> nodes;
    vector<Edge> edges;
    int node(V p){
        for(size_t i=0;i<nodes.size();++i)if(flat(nodes[i].p-p)<.08f)return int(i);
        nodes.push_back({p,{}});return int(nodes.size()-1);
    }
    void add(int type,Path p){
        if(p.size()<2||metres(p)<.08f)return;
        int a=node(p.front()),b=node(p.back()),id=int(edges.size());
        p.front()=nodes[a].p;p.back()=nodes[b].p;
        nodes[a].edges.push_back(id);nodes[b].edges.push_back(id);
        Edge e{type,a,b,std::move(p),{}};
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
    Hit closest(V p,float radius,bool select=false)const{
        Hit h;
        for(size_t j=0;j<edges.size();j++){
            auto &e=edges[j];auto &v=e.path;
            for(size_t i=1;i<v.size();i++){
                float t=fraction(p,v[i-1],v[i]);V q=v[i-1]+(v[i]-v[i-1])*t;
                float d=flat(q-p);
                if(d<=radius+(select?types[e.type].width/2:0)&&d<h.distance)h={int(j),float(i-1)+t,d,q};
            }
        }
        return h;
    }
    Graph change(int id,int type)const{
        Graph g;
        for(size_t i=0;i<edges.size();i++){
            if(int(i)==id&&type<0)continue;
            g.add(int(i)==id?type:edges[i].type,edges[i].path);
        }
        return g;
    }
    // Split both centre lines at every actual crossing, including T connections.
    bool join(int type,const Path &line,const Surface &s){
        struct Cut {float t;V p;};
        vector<vector<Cut>> cuts(edges.size()+1);
        auto cut=[&](size_t j,float t,V p){cuts[j].push_back({t,onGround(s,p)});};
        for(size_t j=0;j<edges.size();j++){
            const Path &p=edges[j].path;
            for(size_t a=1;a<p.size();a++){
                V u=p[a]-p[a-1];
                for(size_t b=1;b<line.size();b++){
                    V v=line[b]-line[b-1],w=line[b-1]-p[a-1];
                    if(fabsf(w.x)>fabsf(u.x)+fabsf(v.x)+.1f||fabsf(w.z)>fabsf(u.z)+fabsf(v.z)+.1f)continue;
                    float D=det(u,v);
                    if(fabsf(D)<1e-5f){
                        if(fabsf(det(u,w))<.01f*flat(u)){
                            float lo=fraction(line[b-1],p[a-1],p[a]),hi=fraction(line[b],p[a-1],p[a]);
                            if(fabsf(lo-hi)*flat(u)>.05f)return false;
                        }
                        continue;
                    }
                    float x=det(w,v)/D,y=det(w,u)/D;
                    if(x<-.0002f||y<-.0002f||x>1.0002f||y>1.0002f)continue;
                    V q=p[a-1]+u*clamp(x,0.f,1.f);
                    cut(j,a-1+clamp(x,0.f,1.f),q);cut(edges.size(),b-1+clamp(y,0.f,1.f),q);
                }
            }
            for(int i:{0,int(line.size()-1)}){
                V q=line[i];
                for(size_t k=1;k<p.size();k++){
                    float t=fraction(q,p[k-1],p[k]);
                    if(flat(p[k-1]+(p[k]-p[k-1])*t-q)<.04f)cut(j,k-1+t,q);
                }
            }
        }
        Graph next;
        auto split=[&](size_t j,int kind,const Path &p){
            auto &list=cuts[j];
            list.push_back({0,p.front()});list.push_back({float(p.size()-1),p.back()});
            sort(list.begin(),list.end(),[](const Cut& a,const Cut& b){return a.t<b.t;});
            Cut last=list.front();
            for(size_t k=1;k<list.size();k++){
                Cut e=list[k];
                if(e.t-last.t<.0005f)continue;
                Path part{last.p};
                for(size_t i=size_t(last.t)+1;i<e.t;i++)
                    if(flat(p[i]-part.back())>.03f&&flat(e.p-p[i])>.03f)part.push_back(p[i]);
                part.push_back(e.p);next.add(kind,std::move(part));last=e;
            }
        };
        for(size_t j=0;j<edges.size();j++)split(j,edges[j].type,edges[j].path);
        split(edges.size(),type,line);
        *this=std::move(next);return true;
    }
};
inline Path route(const Surface &s,const Path &points,Mode mode){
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
        V a=points[0],b=points[1],c=points[2];
        sample(flat(b-a)+flat(c-b),[&](float t){float r=1-t;return a*(r*r)+b*(2*t*r)+c*(t*t);});
    }else for(size_t i=1;i<points.size();i++){
        V b=points[i-1],c=points[i];
        if(mode==Free&&points.size()>2){
            V a=points[i<2?0:i-2],d=points[min(i+1,points.size()-1)];
            float r=flat(c-b);
            V m=unit(horizontal(c-a))*r,n=unit(horizontal(d-b))*r;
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
            if(max(fabsf(v.x),fabsf(v.z))>Surface::half-.1f)return "За границей карты";
            if(s.ground(v.x,v.z)<.12f)return "Здесь потребуется мост";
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
struct Editor {
    Graph graph;
    deque<Graph> history;
    Path points,draft;
    Mode mode=Line;
    int kind=0,selected=-1;
    bool snapRoad=true,grid=false,angles=false;
    float length=0;
    int cost=0;
    const char *error=nullptr;
    bool ready()const{return !error&&(mode>=Replace?selected>=0:points.size()>=(mode==Curve?3u:2u));}
    V snap(const Surface &s,V p,float radius,bool bend=false)const{
        if(grid){p.x=roundf(p.x/8)*8;p.z=roundf(p.z/8)*8;}
        if(angles&&!points.empty()){
            V a=points.back(),d=p-a;
            float base=0;
            if(points.size()>1){
                V prev=a-points[points.size()-2];base=atan2f(prev.z,prev.x);
            }
            float angle=base+roundf((atan2f(d.z,d.x)-base)/(pi/12))*(pi/12);
            p=a+V{cosf(angle),0,sinf(angle)}*flat(d);
        }
        if(snapRoad&&!bend){
            float best=radius;optional<V> goal;
            for(auto &n:graph.nodes)if(flat(n.p-p)<best){best=flat(n.p-p);goal=n.p;}
            if(goal)return *goal;
            auto h=graph.closest(p,radius);if(h.index>=0)return onGround(s,h.p);
        }
        return onGround(s,p);
    }
    void reset(){points.clear();draft.clear();length=0;cost=0;selected=-1;error=nullptr;}
    void refresh(const Surface &s){
        error=nullptr;draft.clear();length=0;cost=0;
        if(mode>=Replace){
            if(selected<0)return;
            const Edge &e=graph.edges[selected];draft=e.path;
            if(mode==Replace&&e.type==kind)error="Выберите другой тип дороги";
        }else draft=route(s,points,mode);
        if(draft.size()>4800){
            draft.clear();error="Разделите маршрут на несколько частей";return;
        }
        if(draft.size()<2){if(points.size()>=2)error="Выберите другую точку";return;}
        length=metres(draft);cost=mode==Remove?0:int(lroundf(length*types[kind].rate));
        if(mode!=Remove&&!error)error=validatePath(s,kind,draft);
        if(!error&&(mode==Curve||mode==Free)){
            float halfWidth=types[kind].width/2;
            for(size_t i=2;i<draft.size();i++){
                V a=horizontal(draft[i-1]-draft[i-2]),b=horizontal(draft[i]-draft[i-1]);
                float d=fabsf(det(unit(a),unit(b)));
                if(d*halfWidth>.49f*(flat(a)+flat(b))){
                    error="Сделайте поворот плавнее";break;
                }
            }
        }
    }
    void tap(const Surface &s,V p,float radius){
        if(mode>=Replace){
            selected=graph.closest(p,radius,true).index;
            refresh(s);if(selected<0)error="Коснитесь существующей дороги";return;
        }
        if((mode==Line&&points.size()==2)||(mode==Curve&&points.size()==3))points.pop_back();
        if(points.size()>=128){error="Подтвердите текущий участок";return;}
        V q=snap(s,p,radius,mode==Curve&&points.size()==1);
        if(!points.empty()&&flat(q-points.back())<.5f){error="Точки совпадают";return;}
        points.push_back(q);refresh(s);
    }
    bool commit(const Surface &s){
        if(!ready())return false;
        Graph next;
        if(mode>=Replace)next=graph.change(selected,mode==Remove?-1:kind);
        else {
            next=graph;
            if(mode==Chain){
                for(size_t i=1;i<points.size();i++){
                    Path part=route(s,{points[i-1],points[i]},Line);
                    error=validatePath(s,kind,part);
                    if(error)return false;
                    if(!next.join(kind,part,s)){error="Участок уже занят";return false;}
                }
            }else if(!next.join(kind,draft,s)){error="Участок уже занят";return false;}
        }
        if(history.size()>=20)history.pop_front();
        history.push_back(std::move(graph));graph=std::move(next);reset();return true;
    }
    bool undo(const Surface &s){
        if(!points.empty()){points.pop_back();refresh(s);return false;}
        if(selected>=0||error){reset();return false;}
        if(history.empty())return false;
        graph=std::move(history.back());history.pop_back();return true;
    }
};
}
