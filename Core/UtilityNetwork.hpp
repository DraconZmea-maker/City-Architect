#pragma once
#include "Industry.hpp"

namespace ca::utility {
using life::Key;
using money::Money;
using city::Site;
using city::District;
using money::Economy;
using life::Population;
enum LineType {Cable,Feeder,High,Pipe,Trunk,Sewer,Collector,Low,HighCable,Drop,WaterS,WaterL,Tap,DrainS,DrainL,Lateral,LineCount};
struct Profile {const char *name;int channel,cap,price;float depth;};
inline constexpr Profile lines[]={
    {"Кабель",0,1600,5,1},{"Средневольтная ВЛ",0,2400,7,-6},{"ЛЭП высокого напряжения",3,24000,20,-12},
    {"Водопровод",1,100,6,2},{"Водовод",1,650,12,2},{"Канализация",2,120,7,3},{"Коллектор",2,750,14,3},
    {"Низковольтная ВЛ",0,420,4,-4},{"Кабель ВН",3,18000,26,1},{"Ввод в здание",0,180,2,1},
    {"Малый водопровод",1,35,3,2},{"Большой водопровод",1,350,10,2},{"Ввод воды",1,14,2,2},
    {"Малая канализация",2,40,4,3},{"Большая канализация",2,390,11,3},{"Выпуск здания",2,16,2,3}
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
    float flow=0;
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
    // Transient topology index. Rebuilt with the graph, never serialized.
    unordered_set<int> sourceComponents;
    vector<Node> nodes;
    vector<Arc> arcs;
    unordered_map<Key,Connection> ports;
    vector<int> borders;
    vector<int> lighting;
    vector<Feed> sources;
    vector<int> parent,marked,queue,component;
    vector<double> supplyLeft;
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
        if(best>.6f)for(auto &arc:arcs)if(arc.run>=0&&arc.channel==channel){
            V a=nodes[arc.a].p,b=nodes[arc.b].p;
            V point=a+(b-a)*road::fraction(road::horizontal(v),road::horizontal(a),road::horizontal(b));
            float dist=road::flat(point-v);
            if(dist<best){result=point;best=dist;}
        }
        if(max(fabsf(result.x),fabsf(result.z))>2030&&best==range){
            if(fabsf(result.x)>2030)result.x=copysignf(2047,result.x);
            if(fabsf(result.z)>2030)result.z=copysignf(2047,result.z);
        }
        return result;
    }
    V connect(V point,int channel,const District &d)const{
        for(auto &it:ports){
            if(it.second.point[channel]<0||!d.lots.count(it.first))continue;
            auto &s=d.lots.at(it.first);V offset=point-s.center;
            if(fabsf(dot(s.back,offset))<=s.depth*.5f&&fabsf(dot(s.across,offset))<=s.width*.5f)
                return nodes[it.second.point[channel]].p;
        }
        return snap(point,channel);
    }
    // A distribution lateral joins the actual frontage segment. Nearby
    // buildings on a different road do not inherit that segment's supply.
    void build(const road::Graph &g,const District &d,const vector<Run> &runs){
        *this=Network{};
        unordered_map<Key,int> index;
        lighting.assign(g.edges.size(),-1);
        vector<array<vector<int>,3>> track(g.edges.size());
        for(int i=0;i<int(g.edges.size());i++){
            auto &e=g.edges[i];index[e.uid]=i;
            float length=road::metres(e.path);
            int steps=max(1,int(ceilf(length/14)));
            for(int j=0;j<=steps;j++){
                V v=j==0?e.path.front():j==steps?e.path.back():road::atDistance(e.path,length*j/steps);
                for(int c=0;c<3;c++)if(e.services&(1u<<c)){
                    int n=node(v,c);auto &t=track[i][c];
                    if(!c&&j==steps/2)lighting[i]=n;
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
            else if(s.roadUID){
                // A retained gate can refer to the parent edge of a split street.
                // Do not borrow supply across parallel roads or bridge decks.
                float best=24;
                for(int i=0;i<int(g.edges.size());i++){
                    auto &e=g.edges[i];if(e.origin!=s.roadUID)continue;
                    for(size_t j=1;j<e.path.size();j++){
                        V a=e.path[j-1],b=e.path[j];
                        V hit=a+(b-a)*road::fraction(s.streetGate,a,b);
                        float delta=road::flat(hit-s.streetGate);
                        if(delta<best&&fabsf(hit.y-s.streetGate.y)<4){best=delta;p.street=i;}
                    }
                }
            }
            int type=s.design.plant;
            for(int c=0;c<3;c++){
                int n=p.point[c]=node(s.streetGate,c);
                if(p.street<0)continue;
                int next=-1;float best=max(23.f,g.edges[p.street].frontage()+12.f);
                for(int q:track[p.street][c]){
                    float distance=road::flat(nodes[q].p-s.streetGate);
                    if(distance<best){next=q;best=distance;}
                }
                if(next>=0)link(n,next,c==0?5000:800);
            }
            if(high(type)){
                p.point[3]=node(s.streetGate,3);
                if(type==GridGate)borders.push_back(p.point[3]);
                if(station(type))link(p.point[3],p.point[0],catalog[type].cap,-1,-1,pair.first);
            }
        }
        // Taps split the parent line only in the working graph. This keeps edit IDs stable.
        array<vector<int>,4> junctions;
        for(auto &r:runs)for(V v:{r.a,r.b})junctions[lines[r.type].channel].push_back(node(v,lines[r.type].channel));
        // Split a manual pipe or cable at the nearest service entrance.
        // Bucket entrances to avoid a scan of every lot for each run.
        unordered_map<int,vector<int>> waiting;
        auto bin=[](float v){return int(floorf(v/32));};
        for(auto &entry:ports)for(int c=0;c<3;c++){
            int id=entry.second.point[c];auto &n=nodes[id];
            if(n.arcs.empty())waiting[bin(n.p.x)*4096+bin(n.p.z)].push_back(id);
        }
        map<int,pair<float,V>> tapsNeeded;
        for(auto &r:runs){
            int ch=lines[r.type].channel;if(ch>2)continue;
            int steps=max(1,int(ceilf(road::len(r.b-r.a)/16)));
            for(int i=0;i<=steps;++i){
                V v=r.a+(r.b-r.a)*(float(i)/steps);
                for(int x=bin(v.x)-1;x<=bin(v.x)+1;x++)for(int z=bin(v.z)-1;z<=bin(v.z)+1;z++){
                    auto hit=waiting.find(x*4096+z);if(hit==waiting.end())continue;
                    for(int id:hit->second){
                        auto &n=nodes[id];if(n.channel!=ch)continue;
                        V tap=r.a+(r.b-r.a)*road::fraction(n.p,r.a,r.b);
                        float distance=road::len(tap-n.p);
                        if(distance<=12&&fabsf(tap.y-n.p.y)<5&&(!tapsNeeded.count(id)||distance<tapsNeeded[id].first))
                            tapsNeeded[id]={distance,tap};
                    }
                }
            }
        }
        for(auto &item:tapsNeeded){
            int id=item.first,ch=nodes[id].channel,tap=node(item.second.second,ch);
            if(find(junctions[ch].begin(),junctions[ch].end(),tap)==junctions[ch].end())junctions[ch].push_back(tap);
            link(id,tap,ch?800:5000);
        }
        for(int i=0;i<int(runs.size());++i){
            auto &r=runs[i];auto &t=lines[r.type];int a=node(r.a,t.channel),b=node(r.b,t.channel);
            vector<pair<float,int>> taps;
            for(int j:junctions[t.channel]){
                if(j==a||j==b)continue;
                V q=nodes[j].p;
                float z=road::fraction(q,r.a,r.b);
                if(z>.001f&&z<.999f&&road::len(q-r.a-(r.b-r.a)*z)<.12f)taps.push_back({z,j});
            }
            sort(taps.begin(),taps.end());
            int end=a;for(auto v:taps){link(end,v.second,t.cap,i);end=v.second;}
            link(end,b,t.cap,i);
            if(t.channel==3)for(int n:{a,b}){
                V p=nodes[n].p;
                if(max(fabsf(p.x),fabsf(p.z))>=2046&&find(borders.begin(),borders.end(),n)==borders.end())borders.push_back(n);
            }
        }
        // Stable structural components exclude isolated customers from flow searches.
        component.assign(nodes.size(),-1);
        for(int root=0;root<int(nodes.size());++root)if(component[root]<0){
            int id=int(supplyLeft.size());supplyLeft.push_back(0);
            queue.clear();queue.push_back(root);component[root]=id;
            for(size_t j=0;j<queue.size();++j)for(int i:nodes[queue[j]].arcs){
                int to=arcs[i].a==queue[j]?arcs[i].b:arcs[i].a;
                if(component[to]<0){component[to]=id;queue.push_back(to);}
            }
        }
        queue.clear();
        parent.resize(nodes.size());marked.resize(nodes.size());queue.reserve(nodes.size());
    }
    void reset(){
        sourceComponents.clear();sources.clear();fill(supplyLeft.begin(),supplyLeft.end(),0.);intakeBudget.clear();wells.clear();
        for(auto &n:nodes){n.supply=-1;n.boost=n.filter=0;}
        for(auto &a:arcs)a.flow=a.use=0;
    }
    int feed(Feed f){
        sourceComponents.insert(component[f.node]);
        int i=int(sources.size());sources.push_back(f);
        supplyLeft[component[f.node]]+=f.remaining;nodes[f.node].supply=i;return i;
    }
    // Trace backwards from a meter. Prefer paths that carried this interval's flow.
    vector<int> pathToSupply(int origin,int channel,int omitted=-2,bool flowing=false)const{
        if(origin<0||origin>=int(nodes.size()))return {};
        vector<int> via(nodes.size(),-1),open{origin};via[origin]=origin;
        for(size_t h=0;h<open.size();++h){
            int n=open[h],src=nodes[n].supply;
            if(src>=0&&(!flowing||sources[src].used>0)){
                vector<int> path{n};
                while(n!=origin){n=via[n];path.push_back(n);}
                return path;
            }
            for(int idx:nodes[n].arcs){
                auto &e=arcs[idx];if(e.run==omitted||e.cap<=0)continue;
                int next=e.a==n?e.b:e.a;
                if(via[next]>=0)continue;
                if(flowing&&e.flow*(n==e.a?1:-1)*(channel==2?1:-1)<=0)continue;
                via[next]=n;open.push_back(next);
            }
        }
        return {};
    }
    float head=0;
    vector<float> pressure;
    unordered_map<Key,int> wells;
    unordered_map<int,float> intakeBudget;
    // Search from the customer back to a source of power/water, or from
    // a drain to a treatment sink. Capacity is shared by both directions.
    float draw(int root,float want,District &d,float &quality,bool allowReserve=true,bool exportOnly=false){
        float given=0,pure=0;head=0;
        if(root<0||want<=0||supplyLeft[component[root]]<.00001)return 0;
        for(int pass=0;pass<32&&want-given>.0001f;++pass){
            if(epoch>=2000000000){fill(marked.begin(),marked.end(),0);epoch=0;}
            ++epoch;queue.clear();queue.push_back(root);marked[root]=epoch;parent[root]=-1;
            int dest=-1;
            for(size_t h=0;h<queue.size()&&dest<0;h++){
                int here=queue[h];auto &n=nodes[here];
                if(n.supply>=0){
                    auto &s=sources[n.supply];
                    if(s.remaining>.0001f&&(n.channel!=1||s.storage||!wells.count(s.site)||intakeBudget.at(wells.at(s.site))>.0001f)&&(!s.external||!exportOnly)&&(allowReserve||!s.storage)){dest=here;break;}
                }
                for(int i:n.arcs){
                    auto &a=arcs[i];int other=a.a==here?a.b:a.a;
                    if(marked[other]==epoch||a.cap-a.use<=.0001f)continue;
                    float rise=nodes[other].p.y-n.p.y;
                    if(n.channel==2&&rise>1.5f&&!n.boost&&!nodes[other].boost)continue;
                    if(n.channel==1){
                        if(pressure.size()!=nodes.size())pressure.resize(nodes.size());
                        if(here==root)pressure[here]=0;
                        float resistance=road::len(nodes[other].p-n.p)*(.008f+.015f*a.load());
                        pressure[other]=max(0.f,pressure[here]+resistance-rise-(nodes[other].boost?32:0));
                        if(pressure[other]>40)continue;
                    }
                    marked[other]=epoch;parent[other]=i;queue.push_back(other);
                }
            }
            if(dest<0)break;
            auto &s=sources[nodes[dest].supply];
            float cap=s.remaining,yield=1;
            if(nodes[root].channel==1&&wells.count(s.site)&&!s.storage)cap=min(cap,intakeBudget.at(wells.at(s.site)));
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
                if(a.channel==0||a.channel==3)yield*=max(.93f,1.f-road::len(nodes[a.a].p-nodes[a.b].p)*.000025f);

            });
            if(cap<=.0001f)break;
            if(nodes[root].channel==1){
                float available=40.f-(root==dest?0:pressure[dest]);
                head=max(head,available);
                want=min(want,want*clamp(available/9,0.f,1.f)+given);
                if(want-given<.0001f)break;
            }
            float amount=min(cap,(want-given)/yield);
            float clean=s.quality;
            trace([&](Arc &a,Node &n){
                a.use+=amount;a.flow+=(a.a==int(&n-nodes.data())?1.f:-1.f)*(a.channel==2?-amount:amount);
                if(a.station)d.lots.at(a.station).meter.rate+=amount;
                if(n.boost)d.lots.at(n.boost).meter.rate+=amount;
                if(n.filter&&clean<1){
                    auto &site=d.lots.at(n.filter);auto &m=site.meter;
                    float treated=clamp(catalog[Filter].cap*m.reliability-m.rate,0.f,amount);
                    m.rate+=treated;clean+=(1-clean)*.97f*treated/amount;
                }
            });
            if(nodes[root].channel==1&&!s.storage&&wells.count(s.site))intakeBudget.at(wells.at(s.site))-=amount;
            supplyLeft[component[root]]-=amount;s.remaining-=amount;s.used+=amount;given+=amount*yield;pure+=amount*yield*clean;
        }
        if(given>0)quality=pure/given;
        return given;
    }
};
}
