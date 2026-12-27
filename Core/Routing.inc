    // Keep the current lane and position until a legal exit can be used.
    void detour(Agent &a){
        --routeBudget;++a.searches;a.recheck=time+(a.urgent?.35f:1.f)*recheckSeconds;
        bool extended=a.urgent&&a.wait>=30;
        if(extended)a.recheck=time+2;
        auto path=net.route({a.track(),a.distance},a.goal,a.urgent?4:0);
        if(path.size()<2){a.delayCause=11;return;}
        auto cost=[&](auto it,auto end){
            float n=0;
            while(it!=end){
                int j=*it++;auto &l=net.lanes[j];
                n+=(l.closed?1e6f:l.condition<1?90.f:0.f)+l.length()*(1+4*net.sensitivity*net.load[j])/max(.2f,l.limit*l.hazard);
            }
            return n;
        };
        if(cost(path.begin()+1,path.end())+(extended?0:3)>=(extended?1.f:.92f)*cost(a.route.begin()+a.hop+1,a.route.end()))return;
        a.route=std::move(path);a.hop=0;++redirects;a.recheck+=recheckSeconds;
    }
    void passQueue(Agent &a,const Track &lane,float end){
        if(a.cooldown>0||a.distance<4||end-a.distance<32||lane.train)return;
        float limit=a.distance+min(a.wait>=30?115.f:70.f,end-a.distance-9.f),tail=0;
        for(int k:nearLane[a.track()]){
            auto &b=agents[k];if(b.id==a.id||b.distance<a.distance||b.distance>limit)continue;
            if(b.step!=Travel||b.urgent||b.speed>1.3f||b.previous>=0)return;
            if(b.distance-a.distance<8+(a.length()+b.length())*.5f)return;
            tail=max(tail,b.distance+b.length()*.5f);
        }
        if(!tail||tail+13>limit)return;
        for(int i:net.byEdge[lane.edge]){
            auto &opp=net.lanes[i];if(opp.foot||opp.train||opp.closed||opp.from==lane.from)continue;
            if(flat(opp.pos(opp.project(a.p))-a.p)>4.4f)continue;
            float begin=opp.project(lane.pos(tail+13)),finish=opp.project(a.p);
            bool safe=true;
            for(int k:nearLane[i]){
                auto &v=agents[k];float at=opp.project(v.p);
                if(at<finish+10&&at>begin-15-v.speed*max(4.f,(tail+13-a.distance)/6.f+2))safe=false;
            }
            if(safe){a.contraflow=i;a.leaveAt=a.distance;a.mergeAt=tail+13;return;}
        }
    }
