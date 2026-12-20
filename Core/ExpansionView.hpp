#pragma once
#include "Expansion.hpp"
namespace ca::metro {
constexpr const char *layers[]={"Обычный вид","Почва для ферм","Нефть","Железо","Уголь","Лес","Подземные воды","Ветер","Ветрогенерация","Воздух","Водоёмы","Почва","Шум","Электричество","Вода","Канализация","Интернет","Почта","Отходы","Пробки","Парковки","Линии","Состояние дорог","Полиция","Преступность","Медицина","Пожарные","Образование","Похоронные службы","Цена земли","Счастье","Работа","Безработица","Плотность","Привлекательность","Зонирование","Камень","Песок","Глина","Оптика","Ожидание на остановках","Пересадки"};
inline void paint(Expansion &x,World w){
    for(auto &it:x.sites){
        if(!w.d.lots.count(it.first)||!w.p.places.count(it.first))continue;
        auto &b=w.d.lots.at(it.first);auto &m=it.second;auto &a=w.p.places.at(it.first);
        int score=-1;
        switch(x.layer){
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
inline void draw(Expansion &x,World w,traffic::Actors &a,const CameraFrame &f,const Surface &s,const vector<V> &points){
    auto near=[&](V q,float range){return flat(q-f.eye)<range&&dot(q-f.eye,f.forward)>-20;};
    auto segment=[&](V p,V q,float width,V color){
        V d=q-p;if(flat(d)<.1f)return;
        a.face((q+p)*.5f,unit(road::horizontal(d)));a.part({0,.17f,0},{width,.16f,road::len(d)},color,9,city::Block,0,atan2f(-d.y,flat(d)));
    };
    for(auto &it:x.land.areas){
        if(!w.d.lots.count(it.first))continue;
        auto &b=w.d.lots.at(it.first);
        int r=b.production.recipe;
        for(auto q:it.second.cells)if(near(q,650)){
            a.face(q,{1,0,0});
            if(r<0)a.part({0,1,0},{6,.2f,5},{.07f,.21f,.42f},6,city::Block,0,.3f);
            else if(r<4)a.part({0,.45f,0},{7.8f,.55f,7.8f},r==1?V{.85f,.68f,.21f}:V{.37f,.63f,.19f});
            else if(r==5){
                a.part({0,1.3f,0},{1,3,1},{.2f,.27f,.32f});
                a.part({0,3,0},{1,.63f,6},{.95f,.48f,.1f},0,city::Block,0,w.market.operating.count(it.first)?.33f*sinf(w.sim.time):0.f);
            }else a.part({0,.45f,0},{7,.89f,7},r==4?V{.4f,.29f,.19f}:V{.48f,.45f,.42f});
        }
    }
    for(auto vec:{&x.land.trees,&x.land.preview})for(auto &t:*vec)if(near(t.p,790)){
        a.face(t.p,{cosf(t.yaw),0,sinf(t.yaw)});
        float h=t.size*(t.kind>=16?t.kind==16?2.f:.32f:5.f+t.kind%6);
        V c=t.kind==17?V{.91f,.35f,.3f}:V{.1f+t.kind%4*.066f,.32f+.039f*(t.kind%7),.12f+.024f*(t.kind%5)};
        if(h>4&&near(t.p,330))a.part({0,h*.25f,0},{.35f,h*.5f,.35f},{.34f,.21f,.11f},0,city::Tube);
        float width=h>4?h*.54f:2;
        a.part({0,h*.65f,0},{width,h*.79f,width},c,10,t.kind<5?city::Hip:city::Crown);
    }
    if(x.layer==7||x.layer==8)for(int i=0;i<1024;i++){
        V q=Resources::center(i);if(!near(q,1800))continue;
        q.y=max(0.f,s.ground(q.x,q.z))+8;V d=wind(q,w.now()),v=q+d*4;
        segment(q,v,2,{1,1,.9f});for(float n:{-1.f,1.f})segment(v,v-d+road::side(d)*(.6f*n),2,{1,1,.9f});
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
            if(rail)for(float k:{-.83f,.83f}){
                V off=road::side(unit(road::horizontal(q-p)))*k;segment(p+off,q+off,.21f,{.31f,.33f,.36f});
            }
        }
    }
    auto vehicle=[&](const Trace &path,float pos,int mode,int variant,V tint){
        V q=path.pos(pos);if(!near(q,1500))return;
        int n=(mode==3||mode==4)?2+variant:mode==1?variant+1:1;
        float len=mode==2?4.7f:mode==6?23.f:mode==5?18.f:mode==7?5.8f:9.f;
        float wide=mode==5?6.f:mode==6?3.7f:mode==2?1.9f:2.6f;
        for(int i=0;i<n;i++){
            float at=pos-i*(len+.6f);if(at<0)break;
            V p=path.pos(at);if(mode==3&&x.layer==21)p.y=max(p.y,s.ground(p.x,p.z)+1);
            a.face(p,path.axis(at));a.part({0,1,0},{wide,1.6f,len},tint);
            a.part({0,2,0},{wide*.95f,.91f,len*.88f},{.11f,.24f,.32f},6);
            a.part({0,2.57f,0},{wide,.23f,len*.9f},{.85f,.92f,.97f});
            if(mode==6){
                a.part({0,1.4f,0},{22,.37f,3},tint);
                a.part({0,3,-10},{.5f,4,3},tint);
            }else if(mode==5)a.part({0,3,-4},{4,2,5},{.97f,.92f,.81f});
            else if(near(p,320))for(float j:{-.5f,.5f})for(float k:{-.32f,.32f})a.part({wide*j,.48f,len*k},{.94f,.21f,.94f},{.1f,.12f,.14f},0,city::Tube,0,0,true);
        }
    };
    for(auto &v:x.transit.cars){
        auto &l=x.transit.lines.at(v.line);vehicle(l.legs[v.leg],mix(v.prior,v.distance,float(w.p.carry)),l.mode,l.variant,colors[l.color]);
    }
    for(auto &p:x.post)vehicle(p.route,p.distance,7,0,{.16f,.35f,.85f});
    for(size_t j=0;j<points.size();j++){
        V p=points[j];a.face(p,{1,0,0});a.part({0,2,0},{2,4,2},{.11f,1,.72f});
        if(j)segment(points[j-1],p,1.3f,{.11f,1,.72f});
    }
}
}
