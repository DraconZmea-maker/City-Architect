#pragma once
#include "Expansion.hpp"
namespace ca::metro {
constexpr const char *layers[]={"Обычный вид","Почва для ферм","Нефть","Железо","Уголь","Лес","Подземные воды","Ветер","Ветрогенерация","Воздух","Водоёмы","Почва","Шум","Электричество","Вода","Канализация","Интернет","Почта","Отходы","Пробки","Парковки","Линии","Состояние дорог","Полиция","Преступность","Медицина","Пожарные","Образование","Похоронные службы","Цена земли","Счастье","Работа","Безработица","Плотность","Привлекательность","Зонирование","Камень","Песок","Глина","Оптика","Ожидание на остановках","Пересадки","Покрытие 3G","Покрытие 4G","Покрытие 5G","Проводной интернет","Скорость сети","Загрузка вышек","Теплоснабжение","Административные районы","Высота","Уклон","Пригодность земли"};
inline void paint(Expansion &x,World w){
    for(auto &it:x.sites){
        if(!w.d.lots.count(it.first)||!w.p.places.count(it.first))continue;
        auto &b=w.d.lots.at(it.first);auto &m=it.second;auto &a=w.p.places.at(it.first);
        int score=-1;
        switch(x.layer){
        case 42:case 43:case 44:score=m.coverage[x.layer-42];break;
        case 45:score=m.wired;break;
        case 46:score=min(100,m.speed/3);break;
        case 47:score=generationOf(b.design.project)?max(0,100-100*m.load/list[b.design.project].capacity):-2;break;
        case 48:score=m.warmth;break;
        case 12:score=100-m.noise;break;
        case 16:score=m.signal;break;
        case 17:score=m.mail&&w.now()-m.mail<1440?100:(m.cover&(1<<Post)?50:0);break;
        case 19:score=100;for(auto door:a.doors)score=min(score,int(100-100*w.sim.net.load[door.track]));break;
        case 21:score=m.reach;break;
        case 27:score=m.cover&(1<<School)?100:0;break;
        case 29:score=m.land/2;break;
        case 30:score=m.head?m.score/m.head:-2;break;
        case 31:score=a.jobs?100-int(100*a.workers.size())/a.jobs:-2;break;
        case 33:score=a.capacity?100*a.occupied/a.capacity:-2;break;
        case 34:score=50+b.amenity;break;
        case 40:score=100-x.transit.waiting[it.first]*2;break;
        case 41:{int n=0;for(auto &l:x.transit.lines)n+=count(l.second.stops.begin(),l.second.stops.end(),it.first);score=min(100,50*n);break;}
        default:continue;
        }
        if(b.overlay!=score){b.overlay=score;w.d.dirty.insert(b.tile());}
    }
}
inline void draw(Expansion &x,World w,traffic::Actors &a,const CameraFrame &f,const Surface &s,const vector<V> &points,int underground=0){
    auto near=[&](V q,float range){return flat(q-f.eye)<range&&dot(q-f.eye,f.forward)>-20;};
    auto segment=[&](V p,V q,float width,V color){
        V d=q-p;if(flat(d)<.1f)return;
        a.face((q+p)*.5f,unit(road::horizontal(d)));a.part({0,.17f,0},{width,.16f,road::len(d)},color,9,city::Block,0,atan2f(-d.y,flat(d)));
    };
    if(x.layer>=42&&x.layer<=44){
        for(Key k:x.byGroup[Radio]){
            if(!w.d.lots.count(k)||!x.sites.count(k))continue;
            auto &tower=w.d.lots.at(k);int type=tower.design.project;
            if(generationOf(type)!=x.layer-39)continue;
            int issue=x.sites.at(k).connectionIssue;
            if(issue&&issue!=5)continue;
            V p=tower.streetGate;float radiusM=radius(type);
            if(flat(p-f.eye)>radiusM+1500)continue;
            for(int ring=1;ring<=2;ring++){
                float distance=radiusM*.5f*ring;
                int steps=clamp(int(distance*190.f/max(160.f,flat(p-f.eye))),36,156);
                auto point=[&](int j){
                    float theta=2*pi*j/steps;
                    V q=p+V{cosf(theta),0,sinf(theta)}*distance;
                    q.y=max(.05f,s.ground(q.x,q.z))+.38f;return q;
                };
                V last=point(0);
                for(int j=1;j<=steps;j++){
                    V q=point(j);
                    if(near(q,1650))segment(last,q,ring==1?.85f:1.5f,issue?V{1,.3f,.12f}:ring==1?V{.14f,.92f,.5f}:V{.1f,.63f,.97f});
                    last=q;
                }
            }
        }
    }
    if(x.layer==49){
        auto &c=w.e.council;
        for(auto &area:c.areas)for(int cell:area.second.cells){
            V b=c.center(cell);if(!near(b,900))continue;
            for(V d:{V{1,0,0},V{-1,0,0},V{0,0,1},V{0,0,-1}}){
                if(c.district(b+d*32)==area.first)continue;
                V q=b+d*16,delta=road::side(d)*16;
                segment(road::onGround(s,q-delta)+V{0,.65f,0},road::onGround(s,q+delta)+V{0,.65f,0},1.7f,colors[area.second.color]);
            }
        }
    }
    if(x.layer==48){
        for(auto &v:x.heatRuns)segment(v.first,v.second,.62f,{1,.46f,.13f});
        if(x.autoHeat)for(auto &e:w.g.edges)if(e.type<=3)for(size_t i=1;i<e.path.size();i++)
            segment(e.path[i-1],e.path[i],.28f,{.88f,.32f,.11f});
    }
    for(auto k:x.byGroup[Heat])if(w.d.lots.count(k)&&x.sites.at(k).load>0&&near(gate(w,k),420)){
        auto &b=w.d.lots.at(k);int t=b.design.project-HeatSmall;
        if(t>=0&&t<6&&t!=2)for(int i=0;i<4;i++){
            float r=fmodf(w.sim.time*.82f+i,4.f);
            a.face(b.local(b.width*.25f,10+t*1.6f,b.depth*.31f),b.facing());
            a.part({r*.4f,r*1.7f,0},{.75f+r*.4f,1.6f,.75f+r*.4f},{.71f,.73f,.75f},0,city::Crown);
        }
    }
    for(auto &e:w.g.edges)if(e.corridor){
        for(size_t j=1;j<e.path.size();++j){
            V p=e.path[j-1],q=e.path[j];
            if(!near((p+q)*.5f,800+flat(q-p)*.5f)||flat(q-p)<.1f)continue;
            V side=road::side(unit(road::horizontal(q-p)));
            for(auto &lane:e.lanes)if(!lane.foot){
                bool outer=true,inner=true;
                for(auto &other:e.lanes)if(!other.foot&&other.from==lane.from){
                    outer&=fabsf(lane.offset)>=fabsf(other.offset);
                    inner&=fabsf(lane.offset)<=fabsf(other.offset);
                }
                V off=side*lane.offset;
                if(e.corridor==2||(e.corridor==1&&outer))segment(p+off,q+off,.37f,{.08f,.65f,.92f});
                if(e.corridor>=3&&inner){
                    if(e.corridor>=5){
                        V shift=off+V{0,.025f,0};
                        segment(p+shift,q+shift,2.4f,{.25f,.235f,.21f});
                        if(near(p,260))for(float f=0;f<flat(q-p);f+=1.6f){
                            V mid=p+shift+(q-p)*(f/flat(q-p));
                            segment(mid-side*1.14f,mid+side*1.14f,.17f,{.39f,.32f,.25f});
                        }
                        off.y+=.08f;
                    }
                    for(float k:{-.78f,.78f})segment(p+off+side*k,q+off+side*k,.15f,{.28f,.31f,.34f});
                    V wire=off+V{0,5.7f,0};segment(p+wire,q+wire,.08f,{.16f,.19f,.21f});
                    a.face(p+off,{1,0,0});a.part({0,5.7f,0},{.21f,.31f,.18f},{.83f,.45f,.13f});
                }
            }
        }
    }
    for(auto &it:x.land.areas){
        if(!w.d.lots.count(it.first))continue;
        auto &b=w.d.lots.at(it.first);
        int r=b.production.recipe;
        auto &cells=it.second.cells;
        if(r>=0&&r<4&&!cells.empty()&&w.market.passes.count(it.first)){
            int progress=w.market.passes.at(it.first),size=int(cells.size());
            bool harvest=progress>=size;
            int idx=min(progress,size*2-1)%size;
            V q=cells[idx];q.y=s.ground(q.x,q.z);
            if(near(q,650)){
                a.face(q,{0,0,1});
                V paint=harvest?V{.96f,.62f,.04f}:V{.14f,.56f,.19f};
                a.part({0,.94f,0},{2.4f,1.22f,4},paint);
                a.part({0,2,-.55f},{1.9f,1.39f,1.9f},{.14f,.26f,.34f});
                a.part({0,2.8f,-.55f},{2.2f,.22f,2.2f},paint);
                a.part({0,.56f,harvest?2.47f:-2.5f},{harvest?6.f:4.f,.54f,.91f},paint);
                for(float side:{-1.f,1.f})for(float z:{-1.3f,1.3f})
                    a.part({side*1.15f,.6f,z},{.55f,1.2f,1.2f},{.09f,.09f,.08f},0,city::Crown);
            }
        }
        for(auto q:cells)if(near(q,650)){
            a.face(q,{1,0,0});
            if(r<0)a.part({0,1,0},{6,.2f,5},{.07f,.21f,.42f},6,city::Block,0,.3f);
            else if(r<4)a.part({0,.45f,0},{7.8f,.55f,7.8f},r==1?V{.85f,.68f,.21f}:V{.37f,.63f,.19f});
            else if(r==5){
                a.part({0,1.3f,0},{1,3,1},{.2f,.27f,.32f});
                a.part({0,3,0},{1,.63f,6},{.95f,.48f,.1f},0,city::Block,0,w.market.operating.count(it.first)?.33f*sinf(w.sim.time):0.f);
            }else if(r==4){
                for(int i=0;i<3;i++)a.part({0,.36f+i*.65f,0},{6-i*.8f,.64f,5},{.46f,.28f,.16f},city::Timber);
            }else{
                V color=r==6?V{.15f,.16f,.19f}:r==7?V{.4f,.22f,.13f}:r==9?V{.84f,.71f,.49f}:r==10?V{.69f,.35f,.2f}:V{.53f,.52f,.49f};
                a.part({0,.17f,0},{7.94f,.38f,7.94f},color,city::Concrete);
                if(near(q,280))a.part({1,.87f,-1},{4.2f,1.94f,3.6f},color*.88f,city::Concrete,city::Crown);
            }
        }
    }
    for(auto vec:{&x.land.trees,&x.land.preview})for(auto &t:*vec)if(near(t.p,790)){
        a.face(t.p,{cosf(t.yaw),0,sinf(t.yaw)});
        float h=t.size*(t.kind>=16?t.kind==16?2.f:.32f:5.f+t.kind%6);
        V c=t.kind==17?V{.91f,.35f,.3f}:V{.1f+t.kind%4*.066f,.32f+.039f*(t.kind%7),.12f+.024f*(t.kind%5)};
        if(h>4&&near(t.p,330))a.part({0,h*.25f,0},{.35f,h*.5f,.35f},{.34f,.21f,.11f},0,city::Tube);
        float width=h>4?h*.54f:2;
        float sway=.032f*sinf(t.yaw*8+w.sim.time*1.8f);
        a.part({0,h*.65f,0},{width,h*.79f,width},c,10,t.kind<5?city::Hip:city::Crown,0,sway);
        if(h>4&&near(t.p,185))for(float k:{-1.f,1.f})
            a.part({k*.21f*width,h*(.57f+.07f*k),k*.19f*width},{.7f*width,.52f*h,.66f*width},c*(1+.14f*k),10,city::Crown,0,sway);
    }
    if(x.layer==7||x.layer==8)for(int i=0;i<1024;i++){
        V q=Resources::center(i);if(!near(q,1800))continue;
        q.y=max(0.f,s.ground(q.x,q.z))+8;V d=wind(q,w.now()),v=q+d*4;
        segment(q,v,2,{1,1,.9f});for(float n:{-1.f,1.f})segment(v,v-d+road::side(d)*(.6f*n),2,{1,1,.9f});
    }
    if(underground>=13){
        auto surfacePoint=[&](V p){p.y=s.ground(p.x,p.z)+1.2f;return p;};
        if(underground==13||underground==14){
            for(auto &r:x.land.fiber)segment(surfacePoint(r.first),surfacePoint(r.second),1.6f,{.7f,.17f,1});
            for(auto &edge:w.g.edges)if(edge.type<=3)for(size_t i=1;i<edge.path.size();++i){
                auto p=edge.path[i-1],q=edge.path[i];
                if(near(p,1600))segment(surfacePoint(p),surfacePoint(q),.48f,{.6f,.24f,.97f});
            }
        }
        if(underground==13||underground==17)for(auto &edge:w.g.edges)for(size_t i=1;i<edge.path.size();++i){
            auto p=edge.path[i-1],q=edge.path[i];
            if(p.y<s.ground(p.x,p.z)-3)segment(surfacePoint(p),surfacePoint(q),2.6f,{.52f,.57f,.66f});
        }
        for(auto &it:x.transit.lines){
            auto &l=it.second;
            if(!((l.mode==3&&(underground==13||underground==15))||(l.mode==4&&(underground==13||underground==16))))continue;
            for(auto &r:l.legs)for(size_t j=1;j<r.p.size();++j){
                auto p=r.p[j-1],q=r.p[j];
                if(l.mode==3||p.y<s.ground(p.x,p.z)-2)segment(surfacePoint(p),surfacePoint(q),l.mode==3?2.1f:1.55f,
                    l.mode==3?V{.11f,.88f,.44f}:V{.8f,.81f,.82f});
            }
        }
        return;
    }
    if(x.layer==39){
        for(auto &r:x.land.fiber)segment(r.first,r.second,1.7f,{.67f,.18f,.98f});
        for(auto &e:w.g.edges)if(e.type<=3)for(size_t i=1;i<e.path.size();i++)segment(e.path[i-1],e.path[i],.8f,{.54f,.24f,.97f});
    }
    for(auto &it:x.transit.strips){auto &r=it.second;segment(r.a,r.b,18,{.2f,.23f,.26f});segment(r.a,r.apron,6,{.56f,.61f,.65f});segment(r.b,r.apron,6,{.56f,.61f,.65f});}
    for(auto &it:x.transit.lines){
        auto &l=it.second;bool rail=l.mode==1||l.mode==3||l.mode==4;
        if(!rail&&x.layer!=21)continue;
        for(auto &r:l.legs)for(size_t j=1;j<r.p.size();j++){
            V p=r.p[j-1],q=r.p[j];if(!near(p,1400))continue;
            if(l.mode==3&&x.layer==21){p.y=max(p.y,s.ground(p.x,p.z)+1);q.y=max(q.y,s.ground(q.x,q.z)+1);}
            if(x.layer==21)segment(p,q,1.65f,colors[l.color]);
            if(l.mode==1&&near(p,380)){
                segment(p+V{0,5.2f,0},q+V{0,5.2f,0},.072f,{.31f,.29f,.22f});
                if(j%5==1){
                    V side=road::side(unit(road::horizontal(q-p)))*2.1f;
                    segment(p+side,p+side+V{0,5.67f,0},.12f,{.28f,.33f,.34f});
                    segment(p+side+V{0,5.2f,0},p+V{0,5.2f,0},.11f,{.31f,.31f,.29f});
                }
            }
            if(rail)for(float k:{-.83f,.83f}){
                V off=road::side(unit(road::horizontal(q-p)))*k;segment(p+off,q+off,.21f,{.31f,.33f,.36f});
            }
        }
    }
    auto vehicle=[&](const Trace &path,float pos,int mode,int variant,V tint,const vector<Trace> *legs=nullptr,int leg=0,int dwell=0){
        V q=path.pos(pos);if(!near(q,1500))return;
        int n=(mode==3||mode==4)?2+variant:mode==1?variant+1:mode==0&&variant==4?2:1;
        float len=mode==2?4.7f:mode==6?23.f:mode==5?18.f:mode==7?5.8f:mode==0&&variant==0?5.2f:mode==0&&variant==3?12.f:9.f;
        float wide=mode==5?6.f:mode==6?3.7f:mode==2?1.9f:2.6f;
        for(int i=0;i<n;i++){
            float at=pos-i*(len+.6f);int segment=leg;
            const Trace *track=&path;
            while(at<0&&legs&&segment>0){track=&(*legs)[--segment];at+=track->length();}
            if(at<0)break;
            V p=track->pos(at);if(mode==3&&x.layer==21)p.y=max(p.y,s.ground(p.x,p.z)+1);
            V span=track->pos(at+len*.32f)-track->pos(at-len*.32f);
            a.face(p,mode<=4&&flat(span)>.1f?unit(span):track->axis(at));
            a.part({0,1,0},{wide,1.6f,len},tint,20);
            if(mode<=4&&near(p,330)){
                for(float sign:{-1.f,1.f}){
                    for(float end:{-1.f,1.f}){
                        V hub{sign*wide*.485f,.39f,end*len*.32f};
                        a.part(hub,{.78f,.23f,.78f},{.09f,.11f,.13f},0,city::Tube,0,at/.39f,true);
                        hub.x+=sign*.122f;
                        a.part(hub,{.43f,.034f,.43f},{.58f,.63f,.68f},9,city::Tube,0,0,true);
                    }
                    a.part({sign*wide*.502f,1.51f,0},{.04f,.09f,len*.97f},{.94f,.91f,.79f});
                }
                if(mode!=2)a.part({0,2.76f,-len*.18f},{1.72f,.26f,len*.28f},{.69f,.73f,.76f},9);
                if(i>0)a.part({0,1.2f,len*.5f+.29f},{wide*.76f,1.92f,.64f},{.18f,.18f,.2f},9);
            }
            a.part({0,2,0},{wide*.95f,.91f,len*.88f},{.11f,.24f,.32f},6);
            a.part({0,2.57f,0},{wide,.23f,len*.9f},{.85f,.92f,.97f});
            if(mode<=2&&near(p,480)){
                if(mode==0&&variant==5){
                    a.part({0,2.8f,0},{wide,.83f,len*.88f},{.11f,.24f,.32f},6);
                    a.part({0,3.63f,0},{wide,.17f,len*.9f},tint);
                }
                if(mode==2)a.part({0,2.84f,0},{.89f,.24f,.52f},{1,.74f,.06f},17);
                if(mode==1)a.part({0,2.8f,0},{.16f,2.8f,.14f},{.28f,.31f,.33f});
                if(mode==0&&variant==6)a.part({0,2.8f,0},{1.6f,.37f,4.2f},{.22f,.62f,.72f});
                for(float k:{-1.f,1.f}){
                    a.part({wide*.32f*k,1.3f,len*.505f},{.4f,.22f,.1f},{1,.95f,.71f},17);
                    if(mode!=2){
                        for(float side:{-1.f,1.f})
                            a.part({wide*.5f,.54f,len*.29f*k+side*(.28f+.45f*min(1.f,min(4.f-dwell+float(w.p.carry),dwell-float(w.p.carry)))*(dwell>0))},{.09f,1.8f,.53f},{.15f,.23f,.27f});
                        for(int j=-3;j<=3;j++)a.part({wide*.479f*k,2,j*len*.115f},{.08f,.94f,.065f},tint);
                    }
                    a.part({wide*.32f*k,1.2f,-len*.505f},{.28f,.22f,.09f},{dwell?1.f:.55f,.03f,.025f},17);
                }
            }
            if(mode==5&&near(p,470)&&!dwell){
                for(float k:{-1.f,1.f})for(int j=0;j<7;++j){
                    float tail=fmodf(w.sim.time*3+j*2.f,14.f);
                    a.part({k*(2.8f+.23f*tail),.11f,-len*.46f-tail},{.63f+tail*.06f,.09f,1.52f},{.74f,.89f,.91f},0,city::Block,-k*.21f);
                }
            }
            if(mode==6){
                if(dwell>0&&near(p,360)){
                    float load=min(1.f,min(24.f-dwell+float(w.p.carry),dwell-float(w.p.carry))*.2f);
                    a.part({4.3f,1.1f,7.f},{4.8f,2.2f,2.4f},{.98f,.73f,.2f});
                    a.part({4.3f,2.36f,7.f},{4.7f,.22f,2.f},{.14f,.19f,.21f});
                    a.part({6.f-3.8f*load,2.99f,7.f},{1.3f,1.18f,1.6f},{.52f,.62f,.69f},9);
                }
                a.part({0,1.4f,0},{22,.37f,3},tint);
                a.part({0,3,-10},{.5f,4,3},tint);
                a.part({0,2.1f,-9.6f},{8,.24f,1.8f},tint);
                for(float side:{-1.f,1.f}){
                    a.part({side*5,.74f,.85f},{1.6f,3.8f,1.6f},{.4f,.42f,.5f},9,city::Tube,0,pi*.5f);
                    a.part({side*10.8f,1.7f,0},{.21f,.54f,1},side>0?V{.11f,1,.21f}:V{1,.11f,.07f},17);
                }
            }else if(mode==5){
                a.part({0,3,-4},{4,2,5},{.97f,.92f,.81f});
                a.part({0,4.2f,-4},{3.74f,.86f,4.8f},{.1f,.33f,.42f},6);
                a.part({0,4.8f,-4},{4.25f,.19f,5.1f},{.94f,.91f,.86f});
                if(pos>1&&!dwell)for(float sign:{-1.f,1.f})
                    a.part({3.7f*sign,.14f,-10},{.48f,.05f,11},{.74f,.93f,.96f},0,city::Block,-sign*.17f);
            }
            else if(near(p,320))for(float j:{-.5f,.5f})for(float k:{-.32f,.32f})a.part({wide*j,.48f,len*k},{.94f,.21f,.94f},{.1f,.12f,.14f},0,city::Tube,0,0,true);
        }
    };
    for(auto &v:x.transit.cars){
        auto &l=x.transit.lines.at(v.line);vehicle(l.legs[v.leg],mix(v.prior,v.distance,float(w.p.carry)),l.mode,l.variant,colors[l.color],&l.legs,v.leg,v.hold);
    }
    for(auto &p:x.post)vehicle(p.route,p.distance,7,0,{.16f,.35f,.85f});
    for(size_t j=0;j<points.size();j++){
        V p=points[j];a.face(p,{1,0,0});a.part({0,2,0},{2,4,2},{.11f,1,.72f});
        if(j)segment(points[j-1],p,1.3f,{.11f,1,.72f});
    }
}
}
