    static int group(int task){
        int tabs[]={2,1,4,3,2,5,3,3};
        return task>=0&&task<Tasks?tabs[task]:0;
    }
    int duty(const Unit &u)const{
        if(u.stage!=Idle)return u.task;
        if(!posts.count(u.base))return -1;
        for(int i=0;i<Tasks;i++)if(suitable(i,catalog[posts.at(u.base).type].role))return i;
        return -1;
    }
    bool canRelease(const Unit &u)const{
        if(u.stage!=Outbound||u.load||!calls.count(u.call))return false;
        auto &c=calls.at(u.call);
        return c.live()&&(c.type==Beat||(c.priority()<4&&u.task!=Aid&&!c.injured&&!c.fire));
    }
    bool redirect(World w,Id unit,Id to){
        if(!units.count(unit))return false;
        auto &u=units.at(unit);int job=duty(u);
        if(job<0)return false;
        if(u.stage==Idle)return to&&request(w,to,job,u.id);
        if(!canRelease(u)||u.call==to||!w.p.places.count(u.base))return false;
        Agent *v=w.agent(u.agent);
        if(!v||v->step!=traffic::Travel||v->previous>=0||v->contraflow>=0)return false;
        auto &old=calls.at(u.call);
        Incident *dest=to&&calls.count(to)?&calls.at(to):nullptr;
        if(to&&(!dest||!dest->live()||dest->priority()<old.priority()||
            dest->done[job]+dest->assigned[job]>=dest->need[job]))return false;
        life::Address start;start.doors.push_back({v->track(),v->distance});
        auto next=dest?address(w,dest->site,dest->pos,dest->road):w.p.places.at(u.base);
        auto trip=w.p.routes.best(w.sim.net,start,next,false);
        if(!trip)return false;
        if(dest&&dest->vehicle)trip.to.d=max(2.f,trip.to.d-12.f);
        if(trip.from.track==trip.to.track&&trip.to.d<=v->distance+2)return false;
        --old.assigned[job];old.state=Waiting;
        if(old.type==Beat)close(old,w.now(),false);
        v->goal=trip.to;v->hop=0;v->route=std::move(trip.path);
        v->pullOff=dest?curb(w,trip,dest->responders):w.d.lots.at(u.base).local(4,.12f,-7);
        v->urgent=dest&&job<=Help&&dest->type!=Beat;v->priority=dest?dest->priority():0;
        u.stage=dest?Outbound:Returning;u.call=to;u.target=dest?dest->site:u.base;
        u.started=w.now();u.due=w.now()+int(trip.seconds*2)+12;
        if(dest){
            ++dest->assigned[job];++dest->responders;dest->crews.push_back(unit);
            dest->state=Assigned;dest->why=0;
        }
        return true;
    }
    static float remaining(const Agent &a,const traffic::Network &net){
        if(a.standby||a.route.empty())return 0;
        float len=a.step==traffic::Travel?-a.distance:max(0.f,a.connector.length()-a.distance);
        auto dest=a.step==traffic::Leaving?a.onward:a.goal;
        if(a.step==traffic::Leaving)len-=a.goal.d;
        if(a.step!=traffic::Entering)for(size_t i=a.hop+(a.step==traffic::Turning);i<a.route.size();i++)
            len+=i+1==a.route.size()?dest.d:net.lanes[a.route[i]].length();
        return max(0.f,len);
    }
