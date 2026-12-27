    bool autoFiber=true,autoHeat=true,autoTowers=true;
    vector<pair<V,V>> heatRuns;
    int subscribers[3]{},missingInternet=0,temperature=8,heatTariff=4;
    float heatOutput=0,heatUsed=0,heatLoss=0,heatDemand=0;
    long long heatCost=0;
    // Components join only streets with ducts. Explicit links can bridge components.
    void digital(World w){
        vector<int> parent(w.g.edges.size());
        vector<bool> fiber(parent.size(),false);
        unordered_map<int,int> node;
        auto root=[&](int i){
            while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}return i;
        };
        auto join=[&](int a,int b){if(a>=0&&b>=0)parent[root(a)]=root(b);};
        for(int i=0;i<int(parent.size());i++){
            parent[i]=i;auto &edge=w.g.edges[i];if(!autoFiber||edge.type>3)continue;
            fiber[i]=true;
            for(int j:{edge.from,edge.to})join(i,node.emplace(j,i).first->second);
        }
        for(auto &run:land.fiber){
            int a=w.g.closest(run.first,18,true).index,b=w.g.closest(run.second,18,true).index;
            if(a>=0&&b>=0){fiber[a]=fiber[b]=true;join(a,b);}
        }
        auto region=[&](Key k){
            int i=w.p.places.at(k).edge;
            return i<0||i>=int(parent.size())||!fiber[i]?-1:root(i);
        };
        auto supply=[&](Key k){
            auto &b=w.d.lots.at(k);auto &m=b.meter;
            if(!m.enabled||m.fault||m.wear<=0||m.ratio(0)<.5f||w.p.places.at(k).closed)return 0;
            int t=project(w,k),workers=int(w.p.places.at(k).workers.size());
            float staff=min(1.f,1.8f*workers/max(1,list[t].jobs));
            if(generationOf(t)||t==Exchange||t==Relay||t==Hub||t==FiberNode)staff=max(.55f,staff);
            return int(list[t].capacity*staff*m.ratio(0)*w.e.efficiency(19));
        };
        for(auto k:byGroup[Radio])if(project(w,k)==FiberNode&&supply(k)){
            int i=w.p.places.at(k).edge;if(i<0||i>=int(parent.size()))continue;
            fiber[i]=true;
            for(int j:{w.g.edges[i].from,w.g.edges[i].to})
                for(int adjacent:w.g.nodes[j].edges)if(fiber[adjacent])join(i,adjacent);
        }
        map<int,int> capacity,remaining;
        map<int,int> local;
        // A distribution hub can extend an existing backbone but cannot originate traffic.
        for(auto k:byGroup[Compute])if(region(k)>=0)local[region(k)]+=supply(k);
        map<Key,int> free;
        unordered_map<int,vector<Key>> grid;
        auto bin=[](V q){return int(floorf(q.z/400))*64+int(floorf(q.x/400));};
        for(auto k:byGroup[Radio]){
            int t=project(w,k),j=region(k),available=supply(k);sites[k].load=0;
            if(!available||(j<0&&!generationOf(t)))continue;
            if(t==Exchange||t==Provider||t==Telecom)capacity[j]+=available;
            if(t==Hub||t==Server)local[j]+=available;
            if(generationOf(t)){free[k]=available;grid[bin(gate(w,k))].push_back(k);}
        }
        for(auto &entry:capacity)entry.second+=min(entry.second,local[entry.first]);
        map<Key,int> uplink;
        for(auto k:byGroup[Radio])if(project(w,k)==Relay&&supply(k)&&capacity[region(k)])
            for(auto &it:free)if(!capacity[region(it.first)]&&flat(gate(w,k)-gate(w,it.first))<radius(Relay)){
                uplink[it.first]=region(k);it.second=min(it.second,supply(k));
            }
        // Radio backhaul shares the upstream subscriber budget. Isolated
        // providers can serve wireless clients without creating a wired island.
        if(autoTowers){
            int isolated=-2;
            map<Key,int> hubs;
            for(Key k:byGroup[Radio]){
                int type=project(w,k),link=region(k),available=supply(k);
                if(!available)continue;
                if(type==Exchange||type==Provider||type==Telecom){
                    if(link<0){link=isolated--;capacity[link]=available;}
                }else if(type!=FiberNode&&type!=Hub)continue;
                if(capacity[link]>0&&link!=-1)hubs[k]=link;
            }
            for(auto &slot:free){
                Key k=slot.first;
                if(capacity[region(k)]||uplink.count(k))continue;
                float best=1e9f;
                for(auto [hub,link]:hubs){
                    float distance=road::len(gate(w,k)-gate(w,hub));
                    if(distance<best){best=distance;uplink[k]=link;}
                }
                if(uplink.count(k))slot.second=min(slot.second,max(1,int(slot.second*max(.2f,.75f-.4f*best/1200))));
            }
        }
        remaining=capacity;online=netUse=missingInternet=0;fill_n(subscribers,3,0);
        for(auto &it:sites){
            Key k=it.first;auto &m=it.second;int j=region(k);auto &a=w.p.places.at(k);
            bool client=w.d.lots.at(k).demand().internet;
            int users=max(1,a.occupied+int(a.workers.size())),unserved=client?users:0;
            V pos=gate(w,k);int cell=bin(pos);m.mobile=0;m.wired=0;m.speed=0;m.coverage.fill(0);
            int old=m.signal;float quality=0;
            auto &power=w.d.lots.at(k).meter;
            bool powered=power.enabled&&!power.fault&&power.ratio(0)>=.5f;
            if(!powered)unserved=0;
            // Allocate a single subscriber once. Mobile users fall back to slower radios.
            struct Candidate{int rank,gen,strength,network;Key key;};
            vector<Candidate> options;
            if(!free.empty())for(int dz=-2;dz<=2;dz++)for(int dx=-2;dx<=2;dx++){
                auto f=grid.find(cell+dz*64+dx);if(f==grid.end())continue;
                for(auto tower:f->second){
                    int t=project(w,tower),g=generationOf(t),link=uplink.count(tower)?uplink[tower]:region(tower);
                    if(!capacity[link])continue;
                    V delta=gate(w,tower)-pos;
                    float loss=flat(delta)/radius(t)+fabsf(delta.y)/150.f+min(.25f,users*.0008f);
                    int strength=int(100*(1-loss));if(strength<=0)continue;
                    m.coverage[g-3]=max(m.coverage[g-3],strength);
                    options.push_back({100*g+strength,g,strength,link,tower});
                }
            }
            sort(options.begin(),options.end(),[](auto &a,auto &b){return a.rank>b.rank;});
            for(auto q:options){
                int n=min({unserved,free[q.key],remaining[q.network]});if(n<=0)continue;
                unserved-=n;remaining[q.network]-=n;free[q.key]-=n;
                sites[q.key].load+=n;subscribers[q.gen-3]+=n;
                m.mobile=max(m.mobile,q.gen);quality+=n*q.strength;
                m.speed+=n*q.strength*(q.gen==5?9.f:q.gen==4?1.5f:.15f);
            }
            int wire=min(remaining[j],unserved);remaining[j]-=wire;unserved-=wire;
            m.wired=wire*100/users;m.speed=(m.speed+wire*300)/users;m.signal=min(100,int(quality/users)+m.wired);
            auto &building=w.d.lots.at(k);
            auto &meter=building.meter;
            int type=project(w,k);
            bool tower=generationOf(type)!=0;
            m.connectionIssue=meter.fault?1:!meter.enabled||meter.ratio(0)<.5f?2:
                tower&&!free.count(k)?3:tower&&!capacity[j]&&!uplink.count(k)?4:
                tower&&free[k]==0?5:m.signal?0:!options.empty()||capacity[j]?5:j<0?4:free.empty()?6:7;
            if(m.connectionIssue==1||m.connectionIssue==2)m.signal=m.speed=m.mobile=m.wired=0;
            building.internet=m.signal;
            if(tower&&powered&&free.count(k)&&(capacity[j]||uplink.count(k))){
                m.signal=m.coverage[generationOf(type)-3];
                m.connectionIssue=free[k]?0:5;
                building.internet=m.signal;
            }
            if(!client)continue;
            if(!powered)unserved=users;
            online+=a.occupied*(users-unserved)/users;missingInternet+=unserved;netUse+=(users-unserved)*m.speed;
            if(!old&&m.signal&&a.occupied&&w.now()>60&&!a.families.empty()&&
               (feed.empty()||feed.front().when!=w.now())){
                auto &family=w.p.families[a.families[0]];
                if(family.count)message(family.members[0],k,w.now(),3,"Дома снова работает интернет. Спасибо за подключение!");
            }
            if(m.signal&&w.now()%1440==0&&a.jobs&&w.e.firms.count(k)){
                auto &firm=w.e.firms.at(k);
                Money charge=min(max(0LL,firm.cash),1LL*tariff*int(a.workers.size())*m.signal/100);
                w.e.transfer(firm.cash,w.e.cash,charge,money::Sale,k);firm.current.care+=charge;
            }
            if(m.signal&&w.now()%1440==0)for(Id id:a.families)if(id<w.e.budgets.size()){
                auto &h=w.e.budgets[id];auto charge=min(max(0LL,h.cash),1LL*tariff*m.signal/100);
                w.e.transfer(h.cash,w.e.cash,charge,money::Sale,k);h.goods+=max(0LL,charge);
            }
        }
        for(auto [k,slots]:free)if(!slots)sites[k].connectionIssue=5;
    }
    void heating(World w){
        heatOutput=heatUsed=heatLoss=heatDemand=0;heatCost=0;
        using Hop=pair<float,int>;
        int n=int(w.g.edges.size());
        vector<vector<Hop>> links(n);
        auto link=[&](int a,int b,float length){
            if(a<0||b<0||a>=n||b>=n)return;
            links[a].emplace_back(length,b);links[b].emplace_back(length,a);
        };
        if(autoHeat)for(auto &node:w.g.nodes)for(int a:node.edges)for(int b:node.edges)if(a<b){
            auto &x=w.g.edges[a],&y=w.g.edges[b];
            if(x.type<=3&&y.type<=3)link(a,b,(road::metres(x.path)+road::metres(y.path))*.5f);
        }
        for(auto &line:heatRuns)link(w.g.closest(line.first,18,true).index,w.g.closest(line.second,18,true).index,flat(line.second-line.first));
        vector<int> component(n,-1);vector<float> distance(n,1e9f);
        vector<float> available(n),transfer(n),pump(n),used(n);
        priority_queue<Hop,vector<Hop>,greater<Hop>> q;
        for(int i=0;i<n;i++)if(component[i]<0){
            vector<int> todo{i};component[i]=i;
            for(size_t h=0;h<todo.size();h++)for(auto [len,j]:links[todo[h]])if(component[j]<0){
                component[j]=i;todo.push_back(j);
            }
        }
        map<Key,float> sources;
        for(auto k:byGroup[Heat]){
            auto &m=sites.at(k);m.load=0;
            int t=project(w,k),edge=w.p.places.at(k).edge;if(edge<0||edge>=n||!w.e.firms.count(k))continue;
            auto &site=w.d.lots.at(k);auto &v=list[t];auto &stock=w.e.firms.at(k).goods;
            auto &meter=site.meter;int id=component[edge];
            float out=v.capacity*effect(w,k)*.01f*min(meter.ratio(0),meter.ratio(1))*meter.wear*.01f;
            if(meter.fault)out=0;
            if(!autoHeat&&links[edge].empty())out=0;
            if(t==HeatPoint||t==HeatPump){
                if(t==HeatPump)pump[id]+=out;else transfer[id]+=out;
                if(out>0){distance[edge]=0;q.emplace(0,edge);}continue;
            }
            if(t==Recovery){
                bool near=false;for(auto f:w.market.operating)if(w.d.lots.count(f)&&flat(w.d.lots.at(f).center-site.center)<240){near=true;break;}
                if(!near)out=0;
            }
            if(v.good>=0)out=min(out,max(0,stock.available(v.good))*1000.f);
            if(out>0){sources[k]=out;available[id]+=out;heatOutput+=out;distance[edge]=0;q.emplace(0,edge);}
            heatCost+=w.e.quote(site).upkeep/720;
        }
        while(!q.empty()){
            auto [len,i]=q.top();q.pop();if(len>distance[i])continue;
            for(auto [cost,j]:links[i])if(len+cost<distance[j]){
                distance[j]=len+cost;q.emplace(distance[j],j);
            }
        }
        for(auto &it:sites){
            auto &m=it.second;auto &b=w.d.lots.at(it.first);auto &a=w.p.places.at(it.first);
            m.warmth=100;m.heat=0;int t=b.design.project;
            if(!b.demand().heat||(t>=0&&list[t].group==Heat)||(!a.occupied&&!a.jobs)||temperature>=18)continue;
            float demand=(18-temperature)*(.0045f*b.width*b.depth*b.floors()+.09f*a.occupied)*(1.1f-b.level*.06f);
            heatDemand+=demand;
            if(a.edge>=0&&a.edge<n){
                int j=component[a.edge];
                float loss=clamp(.035f+distance[a.edge]*(pump[j]? .000045f:.0001f)+(100-b.condition)*.001f,.01f,.55f);
                float gross=min({demand/(1-loss),available[j]-used[j],transfer[j]});
                gross=max(0.f,gross);used[j]+=gross;transfer[j]-=gross;m.heat=gross*(1-loss);heatLoss+=gross*loss;
            }
            if(b.home()&&m.heat<demand&&b.meter.ratio(0)>.98f&&b.meter.need[0]>0)
                m.heat+=min(demand-m.heat,b.meter.got[0]*.45f);
            heatUsed+=m.heat;m.warmth=clamp(int(100*m.heat/max(.01f,demand)),0,100);
            if(!a.families.empty()&&m.heat>0)for(Id id:a.families)if(id<w.e.budgets.size()){
                auto &h=w.e.budgets[id];auto charge=min(max(0LL,h.cash),llround(m.heat*heatTariff/(24*a.families.size())));
                w.e.transfer(h.cash,w.e.cash,charge,money::Sale,it.first);h.goods+=max(0LL,charge);
            }
        }
        for(auto [k,power]:sources){
            int j=component[w.p.places.at(k).edge],fuel=list[project(w,k)].good;
            float output=power*used[j]/available[j];sites.at(k).load=int(output);
            if(fuel>=0&&output>0){
                auto &stock=w.e.firms.at(k).goods;auto &remainder=sites.at(k).fuel;
                remainder+=output/1000.f;
                int units=min(int(remainder),stock.available(fuel));
                if(units>0&&stock.consume(fuel,units))remainder-=units;
            }
        }
    }
