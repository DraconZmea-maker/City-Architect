// Methods of Geometry. Adjacent arms stop at a common paved polygon.
    float trim(const Graph &g,int id,int node)const{
        auto &n=g.nodes[node];
        if(n.edges.size()<2)return 0;
        float radius=0;
        for(int i:n.edges)radius=max(radius,g.edges[i].frontage());
        return min(radius*1.23f+1.4f,metres(g.edges[id].path)*.42f);
    }
    Path trimmed(const Graph &g,int id)const{
        auto &e=g.edges[id];auto &p=e.path;auto ds=stations(p);
        float a=min(ds.back()*.43f,trim(g,id,e.from));
        float b=ds.back()-min(ds.back()*.43f,trim(g,id,e.to));
        Path out{atDistance(p,a)};
        for(size_t i=1;i+1<p.size();i++)if(ds[i]>a+.05f&&ds[i]<b-.05f)out.push_back(p[i]);
        out.push_back(atDistance(p,b));return out;
    }
    struct Arm {V p,d,n;float w,foot,az;int id;};
    V floorPoint(V center,float offset)const{
        float diff=center.y-onGround(s,center).y;
        if(fabsf(diff)<.22f)center=onGround(s,center);
        return center+V{0,.145f+offset+(state?.22f:0.f),0};
    }
    V roadPoint(V center,V delta,float height)const{
        V v=center+delta;
        float diff=fabsf(center.y-onGround(s,center).y);
        v.y=mix(s.ground(v.x,v.z),center.y,smooth(.025f,.48f,diff));
        v.y+=.145f+height+(state?.22f:0.f);
        return v;
    }
    void tile(V a,V b,V c,V d,Material m){
        uint32_t j=uint32_t(vertices.size());
        for(auto p:{a,b,c,d})vert(p,{0,1,0},p.x,p.z,m);
        quad(j,j+1,j+2,j+3);
    }
    void junction(const Graph &g,int j){
        const auto &node=g.nodes[j];if(node.edges.size()<2)return;
        size_t first=indices.size();vector<Arm> arms;
        int primary=node.edges.front();
        for(int id:node.edges){
            auto &e=g.edges[id];Path v=trimmed(g,id);
            if(e.to==j)reverse(v.begin(),v.end());
            V dir=unit(horizontal(v[1]-v[0]));
            arms.push_back({v[0],dir,side(dir),e.frontage(),e.type<=3?types[e.type].side:0,atan2f(dir.z,dir.x),id});
            if(e.frontage()>g.edges[primary].frontage())primary=id;
        }
        setup(g.edges[primary].type,0);
        sort(arms.begin(),arms.end(),[](const Arm&a,const Arm&b){return a.az<b.az;});
        V center=floorPoint(node.p,0);
        auto fan=[&](V a,V b){
            int n=max(1,int(ceilf(flat((a+b)*.5f-center)/1.5f)));
            V left=center,right=center;
            for(int k=1;k<=n;k++){
                float t=float(k)/n;
                V l=center+(a-center)*t,r=center+(b-center)*t;
                if(k<n){
                    l.y=max(l.y,s.ground(l.x,l.z)+.145f);
                    r.y=max(r.y,s.ground(r.x,r.z)+.145f);
                    if(center.y<s.ground(center.x,center.z)-1){
                        l.y=mix(center.y,a.y,t);r.y=mix(center.y,b.y,t);
                    }
                }
                tile(left,right,l,r,Hub);left=l;right=r;
            }
        };
        V up{0,1,0};
        for(size_t k=0;k<arms.size();k++){
            auto &a=arms[k];auto &b=arms[(k+1)%arms.size()];
            const Edge &e=g.edges[a.id];
            float lane=a.w-a.foot;
            for(int u=0;u<12;u++){
                V l=roadPoint(a.p,a.n*(lane*(u/6.f-1)),0);
                V r=roadPoint(a.p,a.n*(lane*((u+1)/6.f-1)),0);fan(l,r);
            }
            V x=roadPoint(a.p,a.n*lane,0),y=roadPoint(b.p,b.n*(b.foot-b.w),0);
            V outerA=roadPoint(a.p,a.n*a.w,0),outerB=roadPoint(b.p,b.n*(-b.w),0);
            V l=x,o=outerA;
            for(int i=1;i<=9;i++){
                float t=i/9.f;
                V inward=(a.d+b.d)*(min(2.0f,.15f*flat(x-y))*t*(1-t)*2);
                V r=x+(y-x)*t-inward,outer=outerA+(outerB-outerA)*t-inward;
                if(i<9&&fabsf(node.p.y-onGround(s,node.p).y)<.5f){
                    r.y=s.ground(r.x,r.z)+.145f;outer.y=s.ground(outer.x,outer.z)+.145f;
                }
                fan(l,r);
                if(a.foot+b.foot>0){
                    tile(l+up*.16f,r+up*.16f,o+up*.16f,outer+up*.16f,Slab);
                    tile(l,r,l+up*.16f,r+up*.16f,Kerb);
                }
                l=r;o=outer;
            }
            if(arms.size()<3||e.ring||e.type==walk)continue;
            Rule rule=g.rule(j,a.id);
            if(a.foot>0){
                for(float x=-lane+.4f;x<lane-.42f;x+=1.1f){
                    V m=roadPoint(a.p,a.n*x,.048f);
                    box(m-a.d*1.28f,a.n,.5f,.045f,2.1f,Paint);
                }
            }
            bool incoming=false;
            for(auto &ln:e.lanes)if(!ln.foot&&ln.to==j)incoming=true;
            if(!incoming)continue;
            V pole=roadPoint(a.p,a.n*(-lane-.55f),.15f);
            box(pole+up*1.65f,a.n,.125f,3.3f,.125f,Steel);
            if(rule==Rule::Signal){
                box(pole+up*3.38f,a.n,.56f,1.48f,.38f,Steel);
                int phase=g.phase(j,a.id);
                for(int m=0;m<3;m++)
                    box(pole+up*(3.85f-m*.47f)+a.d*.208f,a.n,.335f,.335f,.08f,Material(int(Red0)+phase*3+m));
            }else if(rule==Rule::Yield){
                for(int m=0;m<8;m++){
                    float size=.16f+.126f*m;
                    box(pole+up*(2.72f+.12f*m),a.n,size,.13f,.09f,RedSign);
                    if(m>1&&m<7)box(pole+up*(2.72f+.12f*m)+a.d*.06f,a.n,size-.26f,.13f,.04f,Paint);
                }
            }else{
                for(int m=-5;m<=5;m++){
                    float size=1.18f-.20f*abs(m);
                    box(pole+up*(3.16f+.10f*m),a.n,size,.11f,.09f,Paint);
                    if(abs(m)<4)box(pole+up*(3.16f+.10f*m)+a.d*.06f,a.n,size-.38f,.11f,.04f,GoldSign);
                }
            }
        }
        finish(first);
    }
    void segment(const Graph &g,int id){
        auto &e=g.edges[id];setup(e.type,0);
        ribbon(trimmed(g,id),0,0,false,&g,id);
    }
    void structures(const Path &v,const vector<V> &axes,const vector<float> &ds,const Graph *g,int id){
        V up{0,1,0};float half=types[kind].width*.5f;
        float lastPier=-30,lastLight=-16,lastPost=-4;
        bool buried=false;
        for(size_t i=1;i<v.size();i++){
            V a=v[i-1],b=v[i],n=unit(axes[i]),prev=unit(axes[i-1]);
            float da=a.y-onGround(s,a).y,db=b.y-onGround(s,b).y;
            if(max(da,db)>.28f){
                for(float sign:{-1.f,1.f}){
                    V l=roadPoint(a,prev*(half*sign),0),r=roadPoint(b,n*(half*sign),0);
                    tile(l,r,l-up*.94f,r-up*.94f,Concrete);
                    for(float h:{.48f,1.06f})tile(l+up*h,r+up*h,l+up*(h+.13f),r+up*(h+.13f),Steel);
                    if(ds[i]-lastPost>3.4f)box(r+up*.56f,n,.14f,1.14f,.14f,Steel);
                }
                if(ds[i]-lastPost>3.4f)lastPost=ds[i];
                tile(a-prev*half-up*.795f,a+prev*half-up*.795f,b-n*half-up*.795f,b+n*half-up*.795f,Concrete);
                if(db>2&&ds[i]-lastPier>=27&&ds.back()-ds[i]>5){
                    bool clear=true;
                    if(g)for(size_t q=0;q<g->edges.size()&&clear;q++)if(int(q)!=id){
                        const auto &other=g->edges[q];
                        for(auto p:other.path)if(p.y<b.y-1&&p.y>onGround(s,p).y-.5f&&flat(p-b)<other.frontage()+half*.46f+2){clear=false;break;}
                    }
                    if(clear){
                        box(b-up*(db*.5f+.38f),n,max(1.2f,.7f*half),db-.54f,1.9f,Concrete);
                        box(b-up*1.18f,n,1.65f*half,.86f,2.45f,Concrete);lastPier=ds[i];
                    }
                }
                if(!types[kind].lights&&ds[i]-lastLight>28){light(b,n,half-.46f);lastLight=ds[i];}
            }
            if(min(da,db)<-.25f){
                for(float sign:{-1.f,1.f}){
                    V l=roadPoint(a,prev*(half*sign),0),r=roadPoint(b,n*(half*sign),0);
                    tile(l,r,l+up*5.3f,r+up*5.3f,Concrete);
                    tile(l+up*.83f,r+up*.83f,l+up*1.06f,r+up*1.06f,GoldSign);
                    if(ds[i]-lastLight>=12)box(r+up*4.6f-n*(sign*.3f),n,.6f,.24f,2.8f,Bulb);
                }
                if(ds[i]-lastLight>=12)lastLight=ds[i];
                if(db< -5.1f&&da< -5.1f)
                    tile(a-prev*half+up*5.3f,a+prev*half+up*5.3f,b-n*half+up*5.3f,b+n*half+up*5.3f,Roof);
                if((db< -5.1f)!=buried){
                    for(float sign:{-1.f,1.f})box(b+n*(sign*half)+up*2.6f,n,1.1f,5.5f,1.95f,Concrete);
                    box(b+up*5.52f,n,2*half+1.1f,.84f,2.1f,Concrete);
                    buried=db< -5.1f;
                }
            }
        }
    }
