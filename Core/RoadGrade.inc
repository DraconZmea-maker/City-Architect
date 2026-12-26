    // Prepare an earthwork quote only for a straight, dry road rejected on grade.
    bool gradeRoad(Surface &s,road::Editor &r,const city::District &d,bool free){
        clear();
        if(!r.error||string(r.error)!="Слишком крутой склон"||r.mode!=road::Line||
            r.level!=0||r.points.size()!=2||r.automatic)return false;
        V a=r.points.front(),b=r.points.back();
        float length=road::flat(b-a);
        if(length<8||abs(b.y-a.y)>length*(road::types[r.kind].express?.14f:.25f))return false;
        float half=road::types[r.kind].width*.5f+9;
        V dir=unit(road::horizontal(b-a)),side=road::side(dir);
        double sum=0;
        Surface::Changes old;
        for(int j=max(1,int((min(a.z,b.z)+2048-half-12)/8));j<=min(511,int((max(a.z,b.z)+2048+half+12)/8));j++)
        for(int i=max(1,int((min(a.x,b.x)+2048-half-12)/8));i<=min(511,int((max(a.x,b.x)+2048+half+12)/8));i++){
            int key=j*513+i;V p=s.land.vertices[key].p;float u=dot(p-a,dir);
            float offset=abs(dot(p-a,side));
            if(u< -8||u>length+8||offset>=half+8)continue;
            if(p.y<.4f||r.graph.closest(p,8,true).index>=0)continue;
            for(auto &it:d.lots){
                auto &site=it.second;
                if(road::flat(site.center-p)<hypotf(site.width,site.depth)*.5f+10){clear();return false;}
            }
            float h=mix(p.y,mix(a.y,b.y,u/length),1-smooth(half,half+8,offset));
            float diff=abs(h-p.y);
            if(diff>14||h<.4f){clear();return false;}
            if(diff<.0001f)continue;
            sum+=64*(.5+diff*(1+smooth(40,200,p.y))+max(0.f,diff-4));
            old.emplace_back(key,p.y);patch.emplace_back(key,h);
        }
        if(patch.empty())return false;
        s.deform(patch);r.refresh(s);s.deform(old);
        if(!r.ready()){clear();return false;}
        cost=free?0:llround(sum);return true;
    }
    bool buildRoad(Surface &s,road::Editor &r,money::Economy &e){
        if(!ready())return e.build(r,s);
        Surface::Changes old;
        for(auto [key,h]:patch)old.emplace_back(key,s.land.vertices[key].p.y);
        s.deform(patch);
        if(!e.afford(e.quote(r,s).price+cost)||!e.build(r,s)){s.deform(old);return false;}
        if(cost)e.spend(cost,money::Road);
        clear();return true;
    }
