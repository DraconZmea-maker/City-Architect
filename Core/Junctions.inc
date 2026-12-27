// Methods of Geometry. Adjacent arms stop at a common paved polygon.
    float trim(const Graph &g,int id,int node)const{
        auto &n=g.nodes[node];
        if(n.edges.size()<2)return 0;
        const Edge &e=g.edges[id];float length=0;
        for(size_t k=1;k<e.path.size();k++)length+=flat(e.path[k]-e.path[k-1]);
        int other=e.from==node?e.to:e.from;
        float cap=length*(g.nodes[other].edges.size()>1?.48f:.88f);
        V d=g.direction(node,id);
        int spur=g.spur(node);
        if(spur>=0){
            if(spur!=id)return min(cap,.35f);
            int main=n.edges[0]==id?n.edges[1]:n.edges[0];
            return min(cap,g.edges[main].frontage()/max(.25f,fabsf(det(d,g.direction(node,main))))+1.2f);
        }
        float result=n.edges.size()==2?1.5f:4.f;
        for(int adj:n.edges)if(adj!=id){
            V v=g.direction(node,adj);
            float c=clamp(dot(d,v),-1.f,1.f);
            float sn=max(.045f,fabsf(det(d,v)));
            float meeting=(g.edges[adj].frontage()+e.frontage()*c)/sn;
            if(n.edges.size()==2&&c<-.12f&&e.type!=g.edges[adj].type)
                result=max(result,5.f+2.4f*fabsf(e.frontage()-g.edges[adj].frontage())+sn*e.frontage());
            if(c<-.985f)meeting=1.25f*fabsf(e.frontage()-g.edges[adj].frontage());
            result=max(result,meeting+(n.edges.size()>2?3.4f:1.2f));
        }
        // Check the actual cross section on curves, where the tangent at
        // the node alone can underestimate the setback.
        result=min(result,cap);
        for(int attempt=0;attempt<12&&result<cap;attempt++){
            float t=e.from==node?result:length-result;
            V q=atDistance(e.path,t);
            V dir=unit(horizontal(atDistance(e.path,min(length,t+.5f))-atDistance(e.path,max(0.f,t-.5f))));
            if(e.to==node)dir=dir*(-1);
            bool clear=true;
            for(int adj:n.edges)if(id!=adj){
                V v=g.direction(node,adj);
                V point=q+side(dir)*(det(dir,v)>0?e.frontage():-e.frontage())-n.p;
                if(dot(point,v)>0&&fabsf(det(point,v))<g.edges[adj].frontage()+.25f)clear=false;
            }
            if(clear)break;
            result=min(result+max(.65f,result*.09f),cap);
        }
        return result;
    }
    Path trimmed(const Graph &g,int id)const{
        auto &e=g.edges[id];auto &p=e.path;auto ds=stations(p);
        float a=trim(g,id,e.from),b=ds.back()-trim(g,id,e.to);
        Path out{atDistance(p,a)};
        for(size_t i=1;i+1<p.size();i++)if(ds[i]>a+.05f&&ds[i]<b-.05f)out.push_back(p[i]);
        out.push_back(atDistance(p,b));return out;
    }
    struct Arm {V p,d,n;float w,foot,az;int id;};
    float previewLift()const{return state&&!ghost?.22f:0.f;}
    V floorPoint(V center,float offset)const{
        float diff=center.y-onGround(s,center).y;
        if(fabsf(diff)<.22f)center=onGround(s,center);
        return center+V{0,.145f+offset+previewLift(),0};
    }
    V roadPoint(V center,V delta,float height)const{
        V v=center+delta;
        float diff=fabsf(center.y-onGround(s,center).y);
        v.y=mix(s.ground(v.x,v.z),center.y,smooth(.025f,.48f,diff));
        v.y+=.145f+height+previewLift();
        return v;
    }
    void tile(V a,V b,V c,V d,Material m){
        uint32_t j=uint32_t(vertices.size());
        V n=unit(cross(b-a,c-a));if(n.y<0)n=n*(-1);
        if(fabsf(n.y)>.45f||dot(n,n)<.9f)n={0,1,0};
        for(auto p:{a,b,c,d})vert(p,n,p.x,p.z,m);
        quad(j,j+1,j+2,j+3);
    }
    // Loft two trimmed cross sections along a tangent-continuous centreline.
    void transition(const Graph &g,Arm a,Arm b){
        auto &x=types[g.edges[a.id].type];auto &y=types[g.edges[b.id].type];
        float span=flat(a.p-b.p);int count=clamp(int(ceilf(span/1.1f)),2,96);
        V h=a.p-a.d*(span*.34f),k=b.p-b.d*(span*.34f);
        auto point=[&](float t){
            float u=1-t;V p=a.p*(u*u*u)+h*(3*u*u*t)+k*(3*u*t*t)+b.p*(t*t*t);
            float height=mix(a.p.y-onGround(s,a.p).y,b.p.y-onGround(s,b.p).y,t);
            p.y=mix(onGround(s,p).y+height,p.y,smooth(.08f,.9f,fabsf(height)));
            return p;
        };
        for(int sign:{-1,1}){
            array<V,18> prev{};
            for(int i=0;i<=count;i++){
                float t=float(i)/count,v=smooth(0,1,t);
                V p=i==0?a.p:i==count?b.p:point(t);
                V n=side(unit(horizontal(point(t+.001f)-point(t-.001f))));
                if(!i)n=a.n*(-1);
                if(i==count)n=b.n;
                n=n*float(sign);
                float w=mix(a.w,b.w,v),drive=w-mix(x.side,y.side,v);
                float lift=mix(a.foot?.16f:x.express?-.035f:0.f,b.foot?.16f:y.express?-.035f:0.f,v);
                auto q=[&](float r,float z){return roadPoint(p,n*r,z);};
                array<V,18> row{};
                for(int m=0;m<=12;m++)row[m]=q(drive*m/12,0);
                row[13]=q(drive,lift);row[14]=q(drive+.22f,lift);row[15]=q(w,lift);row[16]=q(w,-.32f);
                if(i)for(int m=0;m<16;m++)
                    tile(prev[m],row[m],prev[m+1],row[m+1],m<12?Hub:m==14?(lift>0?Slab:Verge):Kerb);
                if(i&&x.lanes&&y.lanes){
                    for(int lane=0;lane<min((x.lanes+1)/2,(y.lanes+1)/2);lane++){
                        if(lane&&i%7>=4)continue;
                        auto stripe=[&](float edge,float delta){return q(edge+delta,.018f);};
                        int index=lane;
                        float left=x.median*.5f+(a.w-x.side-x.median*.5f)*index/max(1,x.lanes/2);
                        float right=y.median*.5f+(b.w-y.side-y.median*.5f)*index/max(1,y.lanes/2);
                        float r=mix(left,right,v),z=mix(left,right,smooth(0,1,float(i-1)/count));
                        V off=unit(prev[12]-prev[0]);
                        V start=prev[0]+off*z+V{0,.018f,0};
                        start.y=roadPoint(prev[0]-V{0,.145f+previewLift(),0},off*z,.018f).y;
                        tile(start,start+off*.11f,stripe(r,0),stripe(r,.11f),Paint);
                    }
                }
                prev=row;
            }
        }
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
        setup(g.edges[primary].type,ghost);
        sort(arms.begin(),arms.end(),[](const Arm&a,const Arm&b){return a.az<b.az;});
        auto controlPost=[&](const Arm &a,Rule rule){
            V up{0,1,0};float lane=a.w-a.foot;
            V pole=roadPoint(a.p,a.n*(-lane-(a.foot?.48f:.7f))+a.d*.48f,.15f);
            box(pole+up*1.65f,a.n,.125f,3.3f,.125f,Steel);
            if(rule==Rule::Signal){
                int phase=g.phase(j,a.id);
                auto head=[&](V center){
                    box(center,a.n,.77f,1.96f,.44f,Steel);
                    for(int m=0;m<3;m++){
                        V lens=center+up*((1-m)*.59f)+a.d*.26f;
                        box(lens,a.n,.48f,.48f,.12f,Material(int(Red0)+phase*3+m));
                        box(lens+up*.274f+a.d*.08f,a.n,.62f,.05f,.36f,Steel);
                    }
                };
                box(pole+up*.34f,a.n,.43f,.68f,.43f,Concrete);
                box(pole+up*3.5f,a.n,.19f,7.f,.19f,Steel);
                head(pole+up*3.55f);
                float arm=min(lane*.64f+1.1f,6.4f);
                box(pole+up*6.96f+a.n*(arm*.5f),a.n,arm+.22f,.19f,.2f,Steel);
                head(pole+up*6.14f+a.n*arm);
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
        };
        // Straight crossings and width transitions bypass the intersection fan.
        for(const Arm &a:arms){
            if(g.rule(j,a.id)!=Rule::Signal)continue;
            for(const auto &ln:g.edges[a.id].lanes)if(!ln.foot&&ln.to==j){
                controlPost(a,Rule::Signal);break;
            }
        }
        int spur=g.spur(j);
        if(spur>=0){
            Arm path=arms[0];vector<Arm> through;
            for(auto a:arms){if(a.id==spur)path=a;else through.push_back(a);}
            transition(g,through[0],through[1]);
            V axis=through[0].d;
            auto lip=[&](float offset){
                V q=path.p+path.n*offset;
                float t=(fabsf(det(axis,q-node.p))-through[0].w)/max(.25f,fabsf(det(axis,path.d)));
                return roadPoint(onGround(s,q-path.d*t),{},.16f);
            };
            tile(roadPoint(path.p,path.n*path.w,0),roadPoint(path.p,path.n*(-path.w),0),lip(path.w),lip(-path.w),Slab);
            finish(first);return;
        }
        if(arms.size()==2&&dot(arms[0].d,arms[1].d)<-.12f&&
           g.edges[arms[0].id].type!=g.edges[arms[1].id].type){
            transition(g,arms[0],arms[1]);finish(first);return;
        }
        V center=floorPoint(node.p,0);
        int rings=1;
        for(const auto &a:arms)rings=max(rings,int(ceilf((flat(a.p-center)+a.w)/1.5f)));
        auto fan=[&](V a,V b){
            int n=rings;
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
                if(k==1){
                    uint32_t start=uint32_t(vertices.size());
                    for(auto p:{center,l,r})vert(p,{0,1,0},p.x,p.z,Hub);
                    indices.insert(indices.end(),{start,start+1,start+2});
                }else tile(left,right,l,r,Hub);
                left=l;right=r;
            }
        };
        V up{0,1,0};
        for(size_t k=0;k<arms.size();k++){
            auto &a=arms[k];auto &b=arms[(k+1)%arms.size()];
            const Edge &e=g.edges[a.id];
            float lane=a.w-a.foot;
            // Match the end vertices of each asphalt strip exactly, including
            // the median opening. One continuous hub owns the junction.
            float median=types[e.type].median*.5f;
            auto band=[&](float lo,float hi){
                if(hi-lo<.001f)return;
                int count=max(1,int(ceilf((hi-lo)/1.7f)));
                V prev=roadPoint(a.p,a.n*lo,0);
                for(int u=1;u<=count;u++){
                    V end=roadPoint(a.p,a.n*mix(lo,hi,float(u)/count),0);
                    fan(prev,end);prev=end;
                }
            };
            band(-lane,-median);band(-median,median);band(median,lane);
            V x=roadPoint(a.p,a.n*lane,0),y=roadPoint(b.p,b.n*(b.foot-b.w),0);
            V outerA=roadPoint(a.p,a.n*a.w,0),outerB=roadPoint(b.p,b.n*(-b.w),0);
            V l=x,o=outerA;
            auto extend=[&](V r,V outer){
                if(flat(l-r)>.0001f)fan(l,r);
                if(a.foot+b.foot>0){
                    V u=l+unit(o-l)*min(flat(o-l),.25f),v=r+unit(outer-r)*min(flat(outer-r),.25f);
                    tile(l,r,l+up*.16f,r+up*.16f,Kerb);
                    tile(l+up*.16f,r+up*.16f,u+up*.16f,v+up*.16f,Kerb);
                    tile(u+up*.16f,v+up*.16f,o+up*.16f,outer+up*.16f,Slab);
                    tile(o,outer,o+up*.16f,outer+up*.16f,Kerb);
                }
                l=r;o=outer;
            };
            // When the exterior sector exceeds 180°, a single chord cuts
            // back through the hub. Wrap the outside kerb around the pivot.
            float gap=b.az-a.az;if(gap<0)gap+=2*pi;
            bool outside=gap>pi+.001f;
            auto curveTo=[&](V end,V border,float bend){
                V begin=l,edge=o;
                int count=max(4,int(ceilf(max(flat(end-begin),flat(border-edge))/.72f)));
                for(int i=1;i<count;i++){
                    float t=float(i)/count;
                    auto corner=[&](V u,V v){
                        if(outside)return u+(v-u)*t;
                        float reach=min(.37f*flat(v-u),min(flat(a.p-node.p),flat(b.p-node.p))*.55f);
                        float r=1-t;
                        V arc=u*(r*r*r)+(u-a.d*reach)*(3*r*r*t)+(v-b.d*reach)*(3*r*t*t)+v*(t*t*t);
                        // Blend toward the chord on a short, very acute corner.
                        V chord=u+(v-u)*t;
                        return chord+(arc-chord)*min(1.f,.72f+bend);
                    };
                    V r=corner(begin,end),outer=corner(edge,border);
                    if(fabsf(node.p.y-onGround(s,node.p).y)<.35f){
                        r.y=s.ground(r.x,r.z)+.145f+previewLift();
                        outer.y=s.ground(outer.x,outer.z)+.145f+previewLift();
                    }
                    extend(r,outer);
                }
                extend(end,border);
            };
            if(outside){
                float angle=gap-pi;
                int count=max(2,int(ceilf(angle*max(a.w,b.w)/1.1f)));
                for(int i=0;i<=count;i++){
                    float t=float(i)/count,theta=a.az+pi*.5f+angle*t;
                    V normal{cosf(theta),0,sinf(theta)};
                    V edge=roadPoint(node.p,normal*mix(lane,b.w-b.foot,t),0);
                    V border=roadPoint(node.p,normal*mix(a.w,b.w,t),0);
                    if(!i)curveTo(edge,border,0);
                    else extend(edge,border);
                }
            }
            float bend=outside||dot(a.d,b.d)<-.95f?0:min(1.8f,.18f*flat(y-x));
            curveTo(y,outerB,bend);
            if(arms.size()<3||e.ring||e.type==walk)continue;
            Rule rule=g.rule(j,a.id);
            // Lay each paint strip on the same sloping fan as the road.
            auto marking=[&](float lo,float hi,float begin,float end){
                auto at=[&](float x,float depth){
                    float t=depth/max(1.f,dot(a.p-node.p,a.d));
                    V p=roadPoint(a.p,a.n*(x/(1-t)),0);
                    V q=p+(center-p)*t;
                    if(center.y>=s.ground(center.x,center.z)-1)q.y=max(q.y,s.ground(q.x,q.z)+.145f);
                    return q+up*.046f;
                };
                int count=max(1,int(ceilf((end-begin)/.55f)));
                for(int k=0;k<count;k++){
                    float t=mix(begin,end,float(k)/count),v=mix(begin,end,float(k+1)/count);
                    tile(at(lo,t),at(hi,t),at(lo,v),at(hi,v),Paint);
                }
            };
            float run=dot(a.p-node.p,a.d);
            if(a.foot>0&&run>4.2f){
                int stripes=max(2,int(2*lane/1.08f));
                for(int i=0;i<stripes;i++){
                    float x=(i-.5f*(stripes-1))*(2*lane-.85f)/stripes;
                    marking(x-.24f,x+.24f,.78f,2.46f);
                }
            }
            bool incoming=false;
            for(auto &ln:e.lanes)if(!ln.foot&&ln.to==j)incoming=true;
            if(!incoming)continue;
            if(run>4.2f){
                float start=-lane;
                float stop=types[e.type].oneWay?lane:-types[e.type].median*.5f;
                int bars=max(1,int(ceilf(stop-start)));
                for(int q=0;q<bars;q++){
                    float width=(stop-start)/bars;
                    marking(start+q*width,start+(q+1)*width,.21f,.45f);
                }
            }
            if(rule!=Rule::Signal)controlPost(a,rule);
        }
        finish(first);
    }
    void segment(const Graph &g,int id){
        auto &e=g.edges[id];setup(e.type,ghost);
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
                    if(ds[i]-lastLight>=12){emitters.push_back(vec(r,.028f));box(r+up*4.6f-n*(sign*.3f),n,.6f,.24f,2.8f,Bulb);}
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
