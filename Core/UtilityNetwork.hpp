#pragma once
#include "Industry.hpp"

namespace ca::utility {
using life::Key;
using money::Money;
using city::Site;
using city::District;
using money::Economy;
using life::Population;
enum LineType {Cable,Feeder,High,Pipe,Trunk,Sewer,Collector};
struct Profile {const char *name;int channel,cap,price;float depth;};
inline constexpr Profile lines[]={
    {"Кабель",0,1600,5,1},{"Воздушная линия",0,2400,7,-6},{"ЛЭП высокого напряжения",3,24000,20,-12},
    {"Водопровод",1,100,6,2},{"Водовод",1,650,12,2},{"Канализация",2,120,7,3},{"Коллектор",2,750,14,3}
};
struct Run {
    V a{},b{};
    int type=0,depth=0;
    float condition=100;
    float length()const{return road::len(a-b);}
    Money quote(const Economy &e)const{return llround(length()*(lines[type].price+depth*2)*e.factor()/100);}
};
struct Arc {
    int a,b,channel,run;
    float cap,use=0;
    Key station=0;
    int street=-1;
    float load()const{return cap>0?use/cap:0;}
};
struct Node {
    V p;int channel;
    vector<int> arcs;
    int supply=-1;
    Key boost=0,filter=0;
};
struct Feed {
    Key site;int node;
    float remaining,quality=1,used=0;
    bool external=false,storage=false;
};
struct Connection {
    int point[4]={-1,-1,-1,-1};
    int street=-1;
};
struct Network {
    vector<Node> nodes;
    vector<Arc> arcs;
    unordered_map<Key,Connection> ports;
    vector<int> borders;
    vector<Feed> sources;
    vector<int> parent,marked,queue;
    int epoch=0;
    unordered_map<Key,int> spatial;
    static Key id(V v,int channel){
        auto code=[](float x){return Key(lroundf((x+2200)*16));};
        return (Key(channel)<<56)|(code(v.x)<<36)|(code(v.z)<<18)|code(v.y);
    }
    int node(V p,int ch){
        auto [it,fresh]=spatial.emplace(id(p,ch),int(nodes.size()));
        if(fresh)nodes.push_back({p,ch,{}});
        return it->second;
    }
    void link(int a,int b,float cap,int run=-1,int street=-1,Key plant=0){
        if(a==b)return;
        int i=int(arcs.size());arcs.push_back({a,b,nodes[a].channel,run,cap,0,plant,street});
        nodes[a].arcs.push_back(i);nodes[b].arcs.push_back(i);
    }
    V snap(V v,int channel,float range=14)const{
        float best=range;V result=v;
        for(auto &n:nodes)if(n.channel==channel){
            float d=road::flat(n.p-v);
            if(d<best&&fabsf(n.p.y-v.y)<6){best=d;result=n.p;}
        }
        if(max(fabsf(result.x),fabsf(result.z))>2030&&best==range){
            if(fabsf(result.x)>2030)result.x=copysignf(2047,result.x);
            if(fabsf(result.z)>2030)result.z=copysignf(2047,result.z);
        }
        return result;
    }
    // A distribution lateral joins the actual frontage segment. Nearby
    // buildings on a different road do not inherit that segment's supply.
    void build(const road::Graph &g,const District &d,const vector<Run> &runs){
        *this=Network{};
        unordered_map<Key,int> index;
        vector<array<vector<int>,3>> track(g.edges.size());
        for(int i=0;i<int(g.edges.size());i++){
            auto &e=g.edges[i];index[e.uid]=i;
            float length=road::metres(e.path);
            int steps=max(1,int(ceilf(length/14)));
            for(int j=0;j<=steps;j++){
                V v=j==0?e.path.front():j==steps?e.path.back():road::atDistance(e.path,length*j/steps);
                for(int c=0;c<3;c++)if(e.services&(1u<<c)){
                    int n=node(v,c);auto &t=track[i][c];
                    if(j)link(t.back(),n,lines[c==0?Cable:c==1?Pipe:Sewer].cap,-1,i);
                    t.push_back(n);
                }
            }
        }
        for(auto &pair:d.lots){
            auto &s=pair.second;
            if(s.phase!=city::Phase::Ready&&s.level<2)continue;
            auto &p=ports[pair.first];
            if(index.count(s.roadUID))p.street=index.at(s.roadUID);
            int type=s.design.plant;
            for(int c=0;c<3;c++){
                int n=p.point[c]=node(s.streetGate,c);
                if(p.street<0)continue;
                int next=-1;float best=23;
                for(int q:track[p.street][c]){
                    float distance=road::len(nodes[q].p-s.streetGate);
                    if(distance<best){next=q;best=distance;}
                }
                if(next>=0)link(n,next,c==0?5000:800);
            }
            if(type==Transformer||type==Distribution||type==Nuclear||type==CoalPlant||type==Gas||type==Oil||type==Hydro){
                p.point[3]=node(s.streetGate,3);
                if(type==Transformer||type==Distribution)link(p.point[3],p.point[0],catalog[type].cap,-1,-1,pair.first);
            }
        }
        for(int i=0;i<int(runs.size());++i){
            auto &r=runs[i];auto &t=lines[r.type];int a=node(r.a,t.channel),b=node(r.b,t.channel);
            link(a,b,t.cap,i);
            if(t.channel==3)for(int n:{a,b}){
                V p=nodes[n].p;
                if(max(fabsf(p.x),fabsf(p.z))>=2046&&find(borders.begin(),borders.end(),n)==borders.end())borders.push_back(n);
            }
        }
        parent.resize(nodes.size());marked.resize(nodes.size());queue.reserve(nodes.size());
    }
    void reset(){
        sources.clear();
        for(auto &n:nodes){n.supply=-1;n.boost=n.filter=0;}
        for(auto &a:arcs)a.use=0;
    }
    int feed(Feed f){
        int i=int(sources.size());sources.push_back(f);
        nodes[f.node].supply=i;return i;
    }
    // Search from the customer back to a source of power/water, or from
    // a drain to a treatment sink. Capacity is shared by both directions.
    float draw(int root,float want,District &d,float &quality,bool allowReserve=true,bool exportOnly=false){
        float given=0,pure=0;
        if(root<0||want<=0)return 0;
        for(int pass=0;pass<32&&want-given>.0001f;++pass){
            if(epoch>=2000000000){fill(marked.begin(),marked.end(),0);epoch=0;}
            ++epoch;queue.clear();queue.push_back(root);marked[root]=epoch;parent[root]=-1;
            int dest=-1;
            for(size_t h=0;h<queue.size()&&dest<0;h++){
                int here=queue[h];auto &n=nodes[here];
                if(n.supply>=0){
                    auto &s=sources[n.supply];
                    if(s.remaining>.0001f&&(!s.external||!exportOnly)&&(allowReserve||!s.storage)){dest=here;break;}
                }
                for(int i:n.arcs){
                    auto &a=arcs[i];int other=a.a==here?a.b:a.a;
                    if(marked[other]==epoch||a.cap-a.use<=.0001f)continue;
                    float rise=nodes[other].p.y-n.p.y;
                    if(n.channel==2&&rise>1.5f&&!n.boost)continue;
                    if(n.channel==1&&rise< -6&&!nodes[other].boost)continue;
                    marked[other]=epoch;parent[other]=i;queue.push_back(other);
                }
            }
            if(dest<0)break;
            auto &s=sources[nodes[dest].supply];
            float cap=s.remaining,yield=1;
            auto trace=[&](auto visit){
                for(int v=dest;v!=root;){
                    auto &a=arcs[parent[v]];visit(a,nodes[v]);v=a.a==v?a.b:a.a;
                }
            };
            trace([&](Arc &a,Node &n){
                cap=min(cap,a.cap-a.use);
                if(n.boost){
                    auto &b=d.lots.at(n.boost);auto &m=b.meter;
                    cap=min(cap,max(0.f,catalog[b.design.plant].cap*m.reliability-m.rate));
                }
                if(a.station)yield*=.97f;
            });
            if(cap<=.0001f)break;
            float amount=min(cap,(want-given)/yield);
            float clean=s.quality;
            trace([&](Arc &a,Node &n){
                a.use+=amount;
                if(a.station)d.lots.at(a.station).meter.rate+=amount;
                if(n.boost)d.lots.at(n.boost).meter.rate+=amount;
                if(n.filter&&clean<1){
                    auto &site=d.lots.at(n.filter);auto &m=site.meter;
                    float treated=clamp(catalog[Filter].cap*m.reliability-m.rate,0.f,amount);
                    m.rate+=treated;clean+=(1-clean)*.97f*treated/amount;
                }
            });
            s.remaining-=amount;s.used+=amount;given+=amount*yield;pure+=amount*yield*clean;
        }
        if(given>0)quality=pure/given;
        return given;
    }
};
}
