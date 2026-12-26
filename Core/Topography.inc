    Region region;
    vector<float> original;
    float generated(float x,float z)const{
        auto &r=region;
        if(!r.kind)return height(x,z);
        float a=noise(x/420+r.seed,z/420+7),b=noise(x/125,z/125+r.seed);
        float h=6+2*b+r.relief*.01f*(14*a+3*b+r.mountains*3.5f*powf(smooth(.32f,.99f,a),2.f));
        float coast=4000;
        if(r.kind==1||r.kind==6)coast=(r.kind==1?z:-x)+780+380*a;
        if(r.kind==4)coast=(a-.49f)*550+70*(b-.5f);
        if(r.kind==9)coast=1180-z+300*b;
        for(int i=0;i<r.rivers;i++){
            float mid=river(z+i*590+r.seed)+(i-(r.rivers-1)*.5f)*(r.kind==9?max(0.f,z+1250)*.31f:820);
            coast=min(coast,abs(x-mid)-48-30*b);
        }
        for(int i=0;i<r.lakes;i++)
            coast=min(coast,hypotf(x+3400*(hash2(i,r.seed)-.5f),z+3400*(hash2(r.seed,i)-.5f))-90-135*b);
        return mix(-10.f,4.f,smooth(-40,5,coast))+smooth(0,180,coast)*(h-4);
    }
    void refresh(int key){
        int i=key%(cells+1),j=key/(cells+1);
        auto &v=land.vertices[key];
        v.n=unit({at(max(i-1,0),j)-at(min(i+1,cells),j),2*step,at(i,max(j-1,0))-at(i,min(j+1,cells))});
        float rock=max(smooth(.12f,.36f,1-v.n.y),smooth(223,384,v.p.y));
        float tint=noise(v.p.x/87+10,v.p.z/87)+.44f*noise(v.p.x/21,v.p.z/21);
        V c=region.kind==7?V{.72f,.55f,.31f}:V{.237f,.437f,.227f};
        v.color=(c+V{.158f,.123f,.028f}*tint)*(1-rock)+V{.52f,.51f,.469f}*rock;
        float grass=smooth(.3f,4.4f,v.p.y);
        v.color=v.color*grass+V{.78f,.705f,.50f}*(1-grass);
        float snow=smooth(100,250,v.p.y)*(region.kind==8);
        v.color=v.color*(1-snow)+V{.87f,.91f,.97f}*snow;
    }
    using Changes=vector<pair<int,float>>;
    Changes changes()const{
        Changes result;
        for(int i=0;i<int(original.size());i++)if(original[i]!=land.vertices[i].p.y)result.emplace_back(i,land.vertices[i].p.y);
        return result;
    }
    void deform(const Changes &patch){
        if(patch.empty())return;
        for(auto [k,h]:patch)land.vertices[k].p.y=h;
        for(auto [k,h]:patch)for(int d:{0,-1,1,-cells-1,cells+1})
            if(unsigned(k+d)<original.size())refresh(k+d);
        for(auto &t:trees)t.placement.y=ground(t.placement.x,t.placement.z)-.65f;
    }
