#pragma once
#include "Directory.hpp"
namespace ca::metro {
inline string categoryName(const Entry &e){
    auto &b=e.plan;
    if(b.civic>=0){
        auto &v=civic::catalog[b.civic];
        if(civic::Dispatch::suitable(civic::Tow,v.role))return "Эвакуация";
        if(civic::repairDepot(b.civic))return "Ремонт ЖКХ";
        return civic::names[v.branch];
    }
    if(b.project>=0)return sections[list[b.project].group];
    if(b.plant>=0){
        int t=b.plant;
        if(utility::station(t))return "Подстанции и трансформаторы";
        if(utility::group(t)==0)return "Электроэнергия";
        if(t==utility::Tower||t==utility::Tank)return "Водонапорные башни и резервуары";
        return utility::group(t)==1?"Водоснабжение":"Канализация и очистка";
    }
    if(b.parking)return "Парковки";
    if(b.recipe>=0){
        int i=b.recipe;
        return i<4?"Фермы":i==4||i==11?"Лесная промышленность":i==5||i==16?"Нефтяная промышленность":
            i<8?"Шахты":i<11?"Карьеры":i>=trade::stores?"Склады":"Заводы";
    }
    constexpr const char *names[]={"Частные дома","Частные дома","Коттеджи","Таунхаусы","Квартиры","Квартиры","Квартиры","Небоскрёбы","Квартиры",
        "Магазины","Магазины","Общепит","Общепит","Торговые центры","Торговые центры","Заводы","Заводы","Заводы","Склады","Склады","Заводы",
        "Офисы","Офисы","Офисы","Офисы","Небоскрёбы","Смешанная застройка"};
    static_assert(sizeof(names)/sizeof(*names)==city::Count);
    return names[b.model/4];
}
inline string searchText(const Entry &e){
    string out=e.name+" "+categoryName(e);
    auto &b=e.plan;
    if(b.plant>=0)out+=utility::group(b.plant)?" вода водопровод жкх":" свет электричество электросеть жкх";
    if(b.recipe>=0){
        auto &r=trade::recipes[b.recipe];
        for(int i:{r.product,r.a,r.b})if(i>=0)out+=" "+string(trade::names[i]);
        out+=" промышленность производство";
    }
    if(e.section==1)out+=" жильё жилой дом";
    if(b.project>=0&&list[b.project].group==Radio)out+=" вышка интернет сеть абоненты";
    if(b.civic>=0){auto &v=civic::catalog[b.civic];out+=" служба";if(v.fleet)out+=" "+string(civic::vehicles[civic::model(b.civic,0)]);}
    return out;
}
// Rasterize the same primitives as the live preview. Local depth buffer keeps
// distant walls, roofs and industrial structures correctly occluded.
inline array<uint32_t,128*96> thumbnail(const zone::Blueprint &plan){
    city::Placement p;p.choice=plan;city::Kit kit;kit.build(p.sample(),0);
    static const auto shapes=[](){
        array<vector<city::UnitVertex>,city::ShapeCount> v;
        for(int i=0;i<city::ShapeCount;i++)v[i]=city::primitive(city::Shape(i));
        return v;
    }();
    V eye=unit({.62f,.57f,-1}),right=unit(cross(eye,{0,1,0})),up=cross(right,eye);
    V sun=unit({-.35f,1,-.65f});
    struct Face{V a,b,c;uint32_t color;};vector<Face> faces;
    float x0=1e6f,x1=-1e6f,y0=x0,y1=x1;
    for(int i=0;i<city::ShapeCount;i++)for(auto &part:kit.parts[i]){
        auto &v=shapes[i];
        auto project=[&](V q){
            V t{part.base.x+q.x*part.scale.x,part.base.y+q.y*part.scale.y,part.base.z+q.z*part.scale.z};
            V r{dot(t,right),-dot(t,up),dot(t,eye)};
            x0=min(x0,r.x);x1=max(x1,r.x);y0=min(y0,r.y);y1=max(y1,r.y);return r;
        };
        for(size_t j=0;j<v.size();j+=3){
            float light=.48f+.66f*max(0.f,dot(sun,v[j].n));
            auto c=[&](float x){return uint32_t(clamp(255*sqrtf(max(0.f,x))*light,0.f,255.f));};
            auto t=part.tint;
            faces.push_back({project(v[j].p),project(v[j+1].p),project(v[j+2].p),0xff000000u|(c(t.z)<<16)|(c(t.y)<<8)|c(t.x)});
        }
    }
    array<uint32_t,128*96> pixels{};array<float,128*96> depth;depth.fill(-1e9f);
    float scale=min(122/max(.1f,x1-x0),90/max(.1f,y1-y0));
    auto screen=[&](V q){return V{64+(q.x-(x0+x1)*.5f)*scale,48+(q.y-(y0+y1)*.5f)*scale,q.z};};
    for(auto &t:faces){
        V a=screen(t.a),b=screen(t.b),c=screen(t.c),u=b-a,v=c-a;
        float det=u.x*v.y-v.x*u.y;if(fabsf(det)<1e-5f)continue;
        for(int y=max(0,int(min({a.y,b.y,c.y})));y<=min(95,int(max({a.y,b.y,c.y})));y++)
        for(int x=max(0,int(min({a.x,b.x,c.x})));x<=min(127,int(max({a.x,b.x,c.x})));x++){
            float dx=x+.5f-a.x,dy=y+.5f-a.y,r=(dx*v.y-dy*v.x)/det,s=(dy*u.x-dx*u.y)/det;
            if(r<0||s<0||r+s>1)continue;
            int k=y*128+x;float z=a.z+r*u.z+s*v.z;
            if(z>depth[k]){pixels[k]=t.color;depth[k]=z;}
        }
    }
    return pixels;
}
}
