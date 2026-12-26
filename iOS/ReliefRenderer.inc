    Earthworks earth,roadGrade;
    bool grading=false;
    void previewEarth(){
        // A separate Metal buffer keeps in-flight frames and the simulation unchanged.
        auto &v=surface.land.vertices;
        land.vertices=[dev newBufferWithBytes:v.data() length:v.size()*sizeof(Vertex) options:MTLResourceStorageModeShared];
        if(!land.vertices)return;
        Vertex *out=(Vertex*)land.vertices.contents;
        for(auto [k,h]:earth.patch){
            out[k].p.y=h;
            out[k].color=earth.ready()&&economy.afford(earth.cost)?V{.1f,.85f,.34f}:V{1,.08f,.03f};
        }
    }
    void afterEarth(){
        networks.last=-1;resourceDay=overlayMinute=-1;
        for(auto &tree:growth.land.trees)tree.p.y=surface.ground(tree.p.x,tree.p.z);
        for(auto &kv:growth.land.areas)for(auto &p:kv.second.cells)p.y=surface.ground(p.x,p.z);
        reloadForest();earth.clear();grading=false;previewEarth();
    }
    void aimBuilding(V q){
        auto &a=placement;
        if(grading){earth.clear();grading=false;previewEarth();}
        a.aim(q,surface,zones,district,editor.graph);
        if(a.valid)return;
        if(!a.pointed)return;
        auto hit=editor.graph.closest(q,36,true);
        if(hit.index<0)return;
        Earthworks work;work.reference=3;work.radius=city::plotSize(a.sample().kind)*8+12;
        work.plan(surface,editor.graph,district,{q},economy.unlimited());
        if(!work.ready())return;
        Surface::Changes old;
        for(auto [key,h]:work.patch)old.push_back({key,surface.land.vertices[key].p.y});
        surface.deform(work.patch);
        auto grid=zones;grid.rebuild(surface,editor.graph);
        auto trial=a;trial.aim(q,surface,grid,district,editor.graph);
        surface.deform(old);
        if(!trial.valid)return;
        a=trial;earth=std::move(work);grading=true;previewEarth();
    }
