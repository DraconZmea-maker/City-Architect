// Included inside ca::road after the graph and curve samplers.
struct Link {int type;Path path;bool ring=false;};
inline vector<float> stations(const Path &p){
    vector<float> out(p.size(),0);
    for(size_t i=1;i<p.size();i++)out[i]=out[i-1]+flat(p[i]-p[i-1]);
    return out;
}
inline V tangent(const Path &p,size_t i){
    return unit(horizontal(p[min(i+1,p.size()-1)]-p[i?i-1:0]));
}
inline V atDistance(const Path &p,float dist){
    for(size_t i=1;i<p.size();i++){
        V d=p[i]-p[i-1];float n=flat(d);
        if(dist<=n)return p[i-1]+d*(dist/max(.0001f,n));
        dist-=n;
    }
    return p.back();
}
inline Path offsetLine(const Path &p,float dist){
    Path out;
    for(size_t i=0;i<p.size();i++){
        V n=side(tangent(p,i));
        V local=unit(horizontal(i?p[i]-p[i-1]:p[1]-p[0]));
        out.push_back(p[i]+n*(dist/max(.6f,fabsf(det(local,n)))));
    }
    return out;
}
// Horizontal stations, vertical world coordinates. Bank endpoints can be
// snapped to a raised deck, so a ramp can connect two different levels.
inline const char *vertical(const Surface &s,Path &p,int type,float level,float y0,float y1,bool &automatic){
    if(p.size()<2)return nullptr;
    auto ds=stations(p);float total=ds.back(),bottom=1e6;
    bool wet=false;
    vector<float> elevation(p.size());
    for(size_t i=0;i<p.size();i++){
        V n=side(tangent(p,i));
        elevation[i]=s.ground(p[i].x,p[i].z);
        for(int j=-2;j<=2;j++){
            V v=p[i]+n*(types[type].width*.25f*j);
            float h=s.ground(v.x,v.z);
            if((i==0||i+1==p.size())&&h<.15f&&fabsf((i?y1:y0)-h)<1)
                return "Начало и конец должны быть на суше";
            bottom=min(bottom,h);wet|=h<.15f;
            if(h<.15f)elevation[i]=max(elevation[i],7.f);
        }
    }
    automatic=wet&&level==0;
    float start=onGround(s,p.front()).y,finish=onGround(s,p.back()).y;
    if(!wet&&level==0&&fabsf(start-y0)<.05f&&fabsf(finish-y1)<.05f)return nullptr;
    float east=y1-finish,west=y0-start;
    if(automatic){
        // Build the minimum local envelope for every wet span. Do not
        // interpolate a high deck from the two ends of an entire street.
        float grade=types[type].express?.145f:.20f;
        elevation.front()=max(y0,elevation.front());elevation.back()=max(y1,elevation.back());
        for(size_t i=1;i<p.size();i++)
            elevation[i]=max(elevation[i],elevation[i-1]-grade*(ds[i]-ds[i-1]));
        for(size_t i=p.size()-1;i>0;i--)
            elevation[i-1]=max(elevation[i-1],elevation[i]-grade*(ds[i]-ds[i-1]));
        if(elevation.front()>y0+.03f||elevation.back()>y1+.03f)return "Продлите подъезд к мосту";
        for(size_t i=1;i+1<p.size();i++){
            float h=s.ground(p[i].x,p[i].z);
            p[i].y=max(h,.25f*elevation[i-1]+.5f*elevation[i]+.25f*elevation[i+1]);
            if(elevation[i]<=h+.001f)p[i].y=h;
        }
        p.front().y=y0;p.back().y=y1;
        return nullptr;
    }
    float ramp=min(total*.46f,max(18.f,fabsf(level)*9.f));
    float deck=max(y0,y1)+max(0.f,level);

    if(level<0)deck=min(min(y0,y1)+level,bottom-6.0f);
    if(level==0&&!wet)deck=0;
    for(size_t i=0;i<p.size();i++){
        float t=ds[i],u=t/max(.01f,total);
        float base=onGround(s,p[i]).y;
        if(!wet&&level==0){
            p[i].y=base+mix(west,east,smooth(0,1,u));continue;
        }
        float approach=min(ramp,max(6.f,9.f*fabsf(deck-y0)));
        float exit=min(ramp,max(6.f,9.f*fabsf(deck-y1)));
        if(level<0){approach=exit=min(total*.48f,max(24.f,9.f*max(y0-deck,y1-deck)));}
        float y=deck+(y0-deck)*(1-smooth(0,approach,t))+(y1-deck)*(1-smooth(0,exit,total-t));
        if(level>0)y=max(y,base);
        else y=min(y,base);
        p[i].y=y;
    }
    p.front().y=y0;p.back().y=y1;
    return nullptr;
}
inline const char *roundabout(const Surface &s,const Graph &g,V center,float radius,
                             vector<Link> &links,vector<int> &removed){
    vector<float> azimuth;
    int anchor=-1;
    float best=radius*.72f;
    for(size_t i=0;i<g.nodes.size();i++){
        float d=flat(g.nodes[i].p-center);
        if(d<best&&g.nodes[i].edges.size()>=2){best=d;anchor=int(i);}
    }
    if(anchor>=0){
        center=g.nodes[anchor].p;
        if(fabsf(center.y-onGround(s,center).y)>1)return "Кольцу нужна наземная площадка";
        for(int id:g.nodes[anchor].edges){
            const Edge &edge=g.edges[id];
            if(edge.ring)return "Здесь уже есть кольцо";
            if(edge.frontage()>radius*.8f)return "Выберите кольцо большего размера";
            Path p=edge.path;
            bool flip=edge.to==anchor;if(flip)reverse(p.begin(),p.end());
            size_t k=1;
            while(k<p.size()&&flat(p[k]-center)<radius)k++;
            if(k>=p.size()||flat(p.back()-center)<radius+4)return "Мало места между узлами";
            float a=0,b=1;V delta=p[k]-p[k-1];
            for(int n=0;n<18;n++){
                float t=(a+b)/2;
                if(flat(p[k-1]+delta*t-center)<radius)a=t;else b=t;
            }
            V q=onGround(s,p[k-1]+delta*b);
            float angle=atan2f(q.z-center.z,q.x-center.x);
            for(float old:azimuth)if(fabsf(remainderf(old-angle,2*pi))*radius<8)
                return "Въезды слишком близко";
            azimuth.push_back(angle);
            Path tail{q};
            for(;k<p.size();k++)if(flat(p[k]-tail.back())>.04f)tail.push_back(p[k]);
            if(flip)reverse(tail.begin(),tail.end());
            links.push_back({edge.type,std::move(tail)});removed.push_back(id);
        }
    }
    for(size_t i=0;i<g.edges.size();i++){
        if(find(removed.begin(),removed.end(),int(i))!=removed.end())continue;
        for(V v:g.edges[i].path)if(flat(v-center)<radius+4&&fabsf(v.y-onGround(s,v).y)<3)
            return "Выберите узел или свободную площадку";
    }
    if(azimuth.empty())azimuth={0,pi/2,pi,1.5f*pi};
    sort(azimuth.begin(),azimuth.end(),greater<float>());
    // With +Z pointing south, decreasing angle produces a counter-clockwise loop.
    for(size_t i=0;i<azimuth.size();i++){
        float a=azimuth[i],b=i+1<azimuth.size()?azimuth[i+1]:azimuth[0]-2*pi;
        int n=max(4,int(ceilf((a-b)*radius/2.2f)));Path arc;
        for(int k=0;k<=n;k++){
            float t=mix(a,b,float(k)/n);
            arc.push_back(onGround(s,center+V{cosf(t),0,sinf(t)}*radius));
        }
        links.push_back({3,std::move(arc),true});
    }
    return nullptr;
}
inline void interchange(const Surface &s,V center,Mode mode,float angle,vector<Link> &out){
    V east{cosf(angle),0,sinf(angle)},south=side(east);
    auto pos=[&](float x,float z){return onGround(s,center+east*x+south*z);};
    auto high=[&](float z){
        V q=pos(0,z);q.y+=8*(1-smooth(40,180,fabsf(z)));return q;
    };
    Path through,over;
    for(int i=-180;i<=180;i+=2){
        through.push_back(pos(i,0));
        if(mode!=Trumpet||i>=-36)over.push_back(high(float(i)));
    }
    out.push_back({5,through});out.push_back({5,over});
    auto ramp=[&](Path knots,bool flip){
        if(flip)reverse(knots.begin(),knots.end());
        Path p=route(s,knots,Complex,.88f);
        auto ds=stations(p);
        float l=knots.front().y-onGround(s,knots.front()).y;
        float r=knots.back().y-onGround(s,knots.back()).y;
        for(size_t i=0;i<p.size();i++)p[i].y+=mix(l,r,smooth(0,ds.back(),ds[i]));
        p.front()=knots.front();p.back()=knots.back();
        out.push_back({3,std::move(p)});
    };
    for(int x:{-1,1})for(int z:{-1,1}){
        if(mode==Trumpet&&z<0)continue;
        if(mode==Diamond){
            ramp({pos(x*146,0),pos(x*105,z*18),pos(x*41,z*42),high(z*48)},x==z);
        }else{
            ramp({pos(x*174,0),pos(x*120,z*33),pos(x*92,z*92),pos(x*33,z*120),high(z*174)},x==z);
            if(mode==Clover||(mode==Trumpet&&x<0)){
                Path loop{pos(x*22,0)};
                for(int i=0;i<=9;i++){
                    float a=-pi/2+i*pi/6;
                    loop.push_back(pos(x*(49+29*cosf(a)),z*(49+29*sinf(a))));
                }
                loop.push_back(high(z*22));ramp(loop,x!=z);
            }
        }
    }
    if(mode==Trumpet)ramp({pos(110,0),pos(60,-25),pos(28,-40),high(-36)},true);
}
