#pragma once
#include "Simulation.hpp"
#include "Architecture.hpp"
namespace ca::traffic {
struct Instance {F4 origin,x,y,z,color;};
struct Actors {
    array<vector<Instance>,city::ShapeCount> shapes;
    vector<pair<V,uint32_t>> visiblePeople,visibleTrucks,visibleUnits;
    V pivot{},right{},front{},up{0,1,0};
    void face(V p,V d){
        pivot=p;front=unit(d);right=unit(side(front));up=unit(cross(right,front));
    }
    static V chassis(const Agent &a,const Network &net){
        if(a.route.empty()||a.step==Parked||a.hop>=a.route.size())return a.heading;
        const Trace &path=a.step==Travel?static_cast<const Trace&>(net.lanes[a.track()]):a.connector;
        float r=max(.6f,a.length()*.317f);
        V span=path.pos(a.distance+r)-path.pos(a.distance-r);
        if(flat(span)<.05f)return a.heading;
        V dir=unit(road::horizontal(a.heading));
        dir.y=span.y/flat(span)*(dot(dir,span)<0?-1:1);
        return unit(dir);
    }
    void part(V c,V size,V color,int material=0,city::Shape shape=city::Block,float yaw=0,float pitch=0,bool axle=false){
        V x=right*cosf(yaw)-front*sinf(yaw),d=front*cosf(yaw)+right*sinf(yaw),y=up;
        if(axle){y=x;x=up;}
        V z=d*cosf(pitch)-x*sinf(pitch);
        if(!axle){z=d*cosf(pitch)-up*sinf(pitch);y=up*cosf(pitch)+d*sinf(pitch);}
        else x=x*cosf(pitch)+d*sinf(pitch);
        V pos=pivot+right*c.x+up*c.y+front*c.z-y*(size.y*.5f);
        shapes[shape].push_back({vec(pos,1),vec(x*size.x,0),vec(y*size.y,0),vec(z*size.z,0),vec(color,float(material))});
    }
    void automobile(const Agent &a,int lod,float time,const Network *net=nullptr,const Surface *surface=nullptr){
        V bodyAxis=net?chassis(a,*net):a.heading;
        face(a.p,bodyAxis);
        // Match the camber only on terrain-following pavement. Elevated
        // decks and tunnel tubes have a horizontal cross section.
        if(surface&&lod<2&&a.step==Travel&&fabsf(a.p.y-surface->ground(a.p.x,a.p.z)-.16f)<.18f){
            V l=a.p-right*.81f,r=a.p+right*.81f;
            float bank=clamp((surface->ground(r.x,r.z)-surface->ground(l.x,l.z))/1.62f,-.24f,.24f);
            right=unit(right+up*bank);up=unit(cross(right,front));
        }
        V wheelPivot=pivot;
        if(net&&a.step==Travel&&!a.route.empty()&&lod<2){
            auto &road=net->lanes[a.track()];
            float run=.317f*a.length();
            if(a.distance>run&&road.length()-a.distance>run){
                float axleY=.5f*(road.pos(a.distance+run).y+road.pos(a.distance-run).y);
                float lift=clamp(axleY-a.p.y,-.08f,.25f);
                wheelPivot.y+=lift;pivot.y+=max(0.f,lift*.7f);
            }
        }
        V colors[]={{.77f,.145f,.09f},{.07f,.27f,.46f},{.78f,.8f,.83f},{.185f,.22f,.24f},
            {.24f,.49f,.42f},{.55f,.565f,.52f},{.96f,.92f,.8f},{.4f,.16f,.22f}};
        V paint=a.kind==Taxi?V{.98f,.62f,.04f}:colors[scramble(a.id+73)%8];
        if(a.unit)paint=a.special>=28?V{.98f,.54f,.06f}:a.special>=24?V{.87f,.12f,.07f}:a.special>=19?(a.special==21?V{.99f,.72f,.06f}:a.special==23?V{.57f,.36f,.18f}:V{.12f,.62f,.78f}):a.special<5?V{.13f,.29f,.66f}:a.special<9?V{.95f,.95f,.91f}:a.special<14?V{.93f,.12f,.06f}:a.special<16?V{.95f,.53f,.07f}:a.special<18?V{.13f,.15f,.18f}:V{.26f,.58f,.29f};
        V rubber{.035f,.042f,.05f},glass{.14f,.275f,.36f},chrome{.62f,.68f,.7f};
        float len=a.length(),w=a.kind==Bike?.57f:a.kind==Lorry?2.31f:a.kind==SUV?1.96f:a.kind==Compact?1.65f:1.81f;
        bool truck=a.kind==Lorry,bike=a.kind==Bike;
        float height=truck?1.18f:bike?.62f:a.kind==Van?1.52f:a.kind==SUV?.98f:.77f;
        bool semi=a.rig==3&&flat(a.trailer)>.5f;
        auto trailerFrame=[&](){face(a.p+(a.heading-a.trailer)*2.15f,unit(V{a.trailer.x,bodyAxis.y,a.trailer.z}));};
        if(semi){
            trailerFrame();part({0,.85f,-len*.14f},{w,.78f,len*.67f},chrome,9);
            face(a.p,bodyAxis);part({0,.23f+height*.5f,len*.338f},{w,height,len*.29f},paint,20);
        }else part({0,.23f+height*.5f,0},{w,height,len*.96f},paint,20);
        if(bike){
            part({0,1.12f,0},{.43f,.62f,.35f},rubber,0,city::Block,0,.32f);
            part({0,1.54f,.16f},{.35f,.33f,.37f},paint,0,city::Tube);
            part({0,1.04f,.62f},{.8f,.071f,.12f},chrome);
        }else{
            float cabin=truck?.24f:a.kind==Pickup?.4f:a.kind==Wagon?.81f:a.kind==Van?.84f:a.kind==Hatch?.64f:a.kind==SUV?.73f:.55f;
            float z=len*(truck?.355f:a.kind==Pickup?.163f:a.kind==Wagon?-.07f:a.kind==Hatch?-.09f:0);
            float h=truck?.9f:a.kind==Van?.63f:.515f;
            part({0,.23f+height+h*.5f,z},{w*.87f,h,len*cabin},glass,6);
            part({0,.24f+height+h,z},{w*.89f,.09f,len*cabin},paint,20);
            if(truck){
                if(a.rig==8){
                    part({0,1.42f,-len*.14f},{w,.18f,len*.68f},chrome,9);
                    for(float y:{1.65f,3.21f}){
                        part({0,y,-len*.14f},{1.75f,.63f,3.9f},paint);
                        part({0,y+.61f,-len*.14f},{1.68f,.6f,2.1f},glass,6);
                    }
                }else if(a.rig==6){
                    part({0,2.26f,-len*.14f},{2.f,len*.67f,2.f},chrome,9,city::Tube,0,pi/2);
                    part({0,3.31f,-len*.14f},{.71f,.12f,.71f},paint,0,city::Tube);
                }else if(a.rig==5){
                    for(int j=-1;j<=1;j++)for(int r=0;r<2;r++)
                        part({.61f*j,1.72f+r*.59f,-len*.14f},{.58f,len*.69f,.58f},{.52f,.34f,.16f},0,city::Tube,0,pi/2);
                }else{
                    V box=a.unit?paint:a.rig==7?V{.91f,.98f,1}:a.rig==4?V{.88f,.54f,.15f}:a.rig==3?paint:chrome;
                    float h=civic::towModel(a.special)?.24f:a.rig==4?1.15f:a.rig==1?.88f:a.rig==3?2.63f:2.47f;
                    if(semi)trailerFrame();
                    part({0,1.38f+h*.5f,-len*.14f},{w,h,len*.67f},box,9);
                    if(semi)face(a.p,bodyAxis);
                    if(a.rig==7)part({0,3.14f,len*.21f},{1.22f,.57f,.34f},chrome);
                }
            }
            if(a.kind==Taxi)part({0,1.67f,0},{.67f,.19f,.31f},{1,.82f,.22f},7);
            if(a.kind==Pickup)part({0,1.01f,-len*.259f},{w*.82f,.12f,len*.38f},rubber);
            if(lod==0){
                for(float side:{-1.f,1.f}){
                    part({side*w*.498f,height*.77f+.22f,z},{.038f,.046f,len*cabin*.94f},chrome,9);
                    part({side*w*.54f,height+.35f,z+len*cabin*.36f},{.22f,.13f,.21f},paint,20);
                    part({side*w*.44f,height+.23f+h*.5f,z-len*cabin*.32f},{.04f,h,.09f},rubber);
                    part({side*w*.503f,height*.8f+.28f,z-.15f},{.04f,.064f,.24f},chrome,9);
                }
                part({0,.25f+height+h*.5f,z},{w*.883f,h,.123f},paint);
                part({0,.48f,len*.482f},{w*.67f,.21f,.055f},rubber);
                part({0,.46f,-len*.483f},{.44f,.16f,.05f},chrome);
            }
        }
        if(a.unit){
            float roof=truck?2.45f:height+(a.kind==Van?.97f:.86f);
            V stripe=a.special>=5&&a.special<=8?V{.91f,.08f,.1f}:V{.91f,.91f,.91f};
            part({0,.74f,0},{w*1.01f,.22f,len*.8f},stripe);
            if(a.special<14||(a.special>=24&&a.special<=27)){
                for(float dx:{-.36f,.36f}){
                    bool lit=a.urgent&&((sinf(time*21)>0)==(dx>0));
                    part({dx,roof+.1f,truck?len*.35f:0},{.64f,.18f,.31f},dx>0?V{1,.05f,.015f}:V{.04f,.25f,1},lit?18:0);
                }
            }
            if(a.special>=5&&a.special<9)part({0,roof+.05f,-.5f},{1,.1f,.33f},stripe);
            if(a.special>=19&&a.special<=23){
                for(float x:{-.54f,.54f})part({x,roof+.1f,0},{.35f,.2f,.3f},{1,.61f,.07f},17);
                if(a.special>=22)part({0,2.4f,-1},{1.6f,1.25f,3.8f},chrome,0,city::Tube);
                if(a.special==21)for(float x:{-.5f,.5f})part({x,roof+.18f,-.2f},{.12f,.12f,4.2f},chrome);
            }
            if(a.special==10)for(float x:{-.4f,.4f})part({x,3.98f,-.82f},{.16f,.19f,5.3f},chrome);
            if(a.special==25||a.special==29){
                part({0,2.6f,1},{.45f,3.8f,.46f},paint);
                part({0,4.36f,-.5f},{.51f,.48f,3.5f},stripe);
            }
            if(a.special==11||a.special==24||a.special==26||a.special==27){
                float scale=a.special==24?.69f:a.special==27?1.14f:1;
                part({0,3.69f,-.92f},{1.6f*scale,.45f,3.6f*scale},a.special==26?stripe:chrome);
            }
            if(a.special==28||a.special==30)
                for(float x:{-.7f,.7f})part({x,1,-2},{.21f,a.special==30?1.4f:.74f,3.5f},paint);
            if(a.special>=32){
                int n=a.special-32;
                if(n<3||n==6)part({0,.43f,n==6?2.45f:4.15f},{n==6?1.7f:2.4f+n*.51f,.68f+n*.09f,.38f},paint);
                if(n==3||n==5)part({0,2,-1},{2.24f,n==5?2.1f:1.4f,4.2f},n==5?chrome:paint);
                if(n==3)part({0,.61f,-3.6f},{2.5f,.2f,.74f},chrome);
                if(n==4)for(float x:{-.82f,.82f})part({x,1.57f,2.4f},{.32f,.42f,4.4f},paint);
                if(n==4)part({0,1.4f,4.65f},{3,.8f,1.1f},chrome);
            }
            if(a.special==31)part({0,1.37f,-.9f},{2,.7f,3},stripe);
            if(civic::towModel(a.special)&&a.loaded){
                part({0,1.99f,-1},{1.81f,.82f,4.35f},chrome);
                part({0,2.64f,-1},{1.6f,.63f,2.29f},glass);
            }
        }
        if(!semi)pivot=wheelPivot;
        bool parked=a.step==Parked;
        for(float sign:{-1.f,1.f}){
            float x=w*.342f;
            if(!parked){
                part({x*sign,.71f,len*.481f},{w*.212f,.14f,.04f},{1,.938f,.74f},17);
                if(semi)trailerFrame();
                part({x*sign,.69f,-len*.481f},{w*.24f,.15f,.043f},{1,.036f,.011f},a.braking?18:17);
                if(semi)face(a.p,bodyAxis);
                if(sign*a.indicator>0&&fmodf(time,.76f)<.38f)
                    for(float end:{-1.f,1.f})part({sign*w*.46f,.79f,end*len*.49f},{.11f,.105f,.047f},{1,.48f,.02f},18);
            }
            if(lod==2)continue;
            for(float end:{-1.f,1.f}){
                if(bike&&sign<0)continue;
                if(semi){if(end<0)trailerFrame();else face(a.p,bodyAxis);}
                float r=truck?.44f:.31f;
                float steer=end>0?clamp(a.steering*4,-.48f,.48f):0;
                V c{bike?0.f:sign*w*.469f,r,len*end*(bike?.355f:.317f)};
                part(c,{r*2,.213f,r*2},rubber,0,city::Tube,steer,a.travelled/r,true);
                if(lod==0){
                    c.x+=sign*.118f;
                    part(c,{r*1.19f,.042f,r*1.19f},chrome,0,city::Tube,steer,0,true);
                    c.x+=sign*.027f;
                    part(c,{r,.027f,.057f},rubber,0,city::Block,steer,a.travelled/r,true);
                }
            }
        }
    }
    void person(const Agent &a,int lod,bool animate,float time){
        face(a.p,a.heading);
        if(a.doorstep()&&!lod){
            float remaining=a.step==Entering?a.connector.length()-a.distance:a.distance;
            if(remaining<1.6f){
                V entrance=a.connector.pos(a.step==Entering?a.connector.length():0);
                face(entrance,a.heading*(a.step==Entering?1.f:-1.f));
                float slide=.52f*(1-smooth(.2f,1.6f,remaining));
                for(float s:{-1.f,1.f})part({s*(.33f+slide),1.14f,-.08f},{.62f,2.24f,.08f},{.16f,.34f,.45f});
                face(a.p,a.heading);
            }
        }
        float scale=.90f+.026f*(a.id%8);
        V tops[]={{.96f,.51f,.16f},{.21f,.44f,.66f},{.3f,.6f,.4f},{.82f,.26f,.245f},{.85f,.84f,.73f},{.18f,.195f,.216f}};
        V top=tops[a.id%6],pants=tops[(a.id+3)%6]*.52f;
        V skin=V{.95f,.72f,.54f}*(.46f+.17f*(a.id%4));
        bool still=a.speed<.12f;
        float phase=animate&&!still?sinf(a.travelled*4.55f):0;
        float sway=still?(animate?.018f*sinf(time*2+a.id):0):.05f*fabsf(phase);

        auto piece=[&](V c,V size,V tint,float angle=0,city::Shape shape=city::Block){
            part(c*scale,size*scale,tint,0,shape,0,angle);
        };
        if(!lod){
            piece({0,1.37f+sway,.014f},{.43f,.066f,.266f},pants);
            if(a.id%5==0)piece({0,1.77f+sway,.1f},{.29f,.05f,.28f},top);
        }
        piece({0,1.13f+sway,0},{.41f,.61f,.257f},top);
        piece({0,1.6f+sway,.012f},{.254f,.306f,.266f},skin,0,city::Tube);
        if(lod<2)piece({0,1.742f+sway,0},{.272f,.117f,.286f},pants,0,city::Tube);
        for(float sign:{-1.f,1.f}){
            float swing=sign*phase*.48f;
            if(lod==0){
                float knee=max(0.f,sign*phase)*.47f;
                V hip{sign*.105f,.88f+sway,0},thigh{0,-.4f*cosf(swing),-.4f*sinf(swing)};
                V shin{0,-.4f*cosf(swing+knee),-.4f*sinf(swing+knee)};
                piece(hip+thigh*.5f,{.164f,.43f,.17f},pants,swing);
                piece(hip+thigh+shin*.5f,{.144f,.42f,.15f},pants,swing+knee);
                piece(hip+thigh+shin+V{0,0,.06f},{.17f,.12f,.267f},{.1f,.1f,.09f});
            }else piece({sign*.105f,.46f,-.4f*sinf(swing)},{.164f,.812f,.17f},pants,swing);
            if(lod<2)piece({sign*.252f,1.076f+sway,.31f*sinf(swing)},{.127f,.626f,.14f},top,-swing);
        }
        if(lod==0&&a.id%3==0)piece({0,1.16f,-.175f},{.33f,.38f,.154f},pants);
    }
    void collect(Simulation &sim,const CameraFrame &f,const Surface *surface=nullptr){
        for(auto &v:shapes)v.clear();
        auto &stat=sim.stats;stat.drawCars=stat.drawPeople=stat.drawParked=0;
        auto visible=[&](V p){
            V d=p-f.eye;float z=dot(d,f.forward);
            return z>0&&fabsf(dot(d,f.right))<z*f.tx+6&&fabsf(dot(d,f.up))<z*f.ty+6;
        };
        // Curb reservations have no geometry. Only a parked vehicle is drawn.
        visiblePeople.clear();visibleTrucks.clear();visibleUnits.clear();
        for(auto &sp:sim.net.spaces)if(sp.municipal&&visible(sp.p)&&flat(sp.p-f.eye)<300){
            face(sp.p,sp.axis);
            for(float t:{-2.92f,2.92f})part({0,.065f,t},{2.28f,.04f,.12f},{.83f,.87f,.88f});
        }
        // Keep a visible representative of each enabled class when adaptive
        // thinning would otherwise discard the whole group.
        bool seen[3]={};
        for(auto &a:sim.agents){
            if(a.step==Done)continue;
            float dist=road::len(a.p-f.eye);bool parked=a.step==Parked;
            if(!visible(a.p)||(a.unit&&dist>sim.settings.carRange))continue;
            auto &cfg=sim.settings;
            int group=a.foot?0:parked?1:2;
            if(a.unit&&!sim.showUnits)continue;
            if(a.unit&&dist<=cfg.carRange)visibleUnits.push_back({a.p+V{0,1.4f,0},a.unit});
            if(!a.unit&&!cfg.shown(a.id,a.foot,parked,dist)){
                if(seen[group]||dist>(a.foot?cfg.walkRange:cfg.carRange)||!(a.foot?cfg.people:parked?cfg.parked:cfg.cars))continue;
            }
            seen[group]=true;
            if(a.freight)visibleTrucks.push_back({a.p+V{0,1.7f,0},a.freight});
            if(a.person&&a.person<0x40000000u&&!parked)visiblePeople.push_back({a.p+V{0,.88f,0},a.person});
            int level=a.foot?sim.settings.humans:sim.settings.vehicles;
            int lod=max(2-level,dist>310?2:dist>132?1:0);
            if(a.foot){stat.drawPeople++;person(a,lod,sim.settings.animate,sim.time);}
            else{if(parked)stat.drawParked++;else stat.drawCars++;automobile(a,lod,a.unit&&!sim.unitAnimations?0:sim.time,&sim.net,surface);}
        }
    }
};
}
