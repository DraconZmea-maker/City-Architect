#pragma once
#include "Climate.hpp"
namespace ca {
struct Earthworks {
    int mode=0,shape=0,reference=0,radius=32;
    float height=10,strength=2,feather=.3f;
    Surface::Changes patch;
    long long cost=0;
    float volume=0,delta=0,target=0;
    int protectedCount=0;
    std::string error;
    bool ready()const{return error.empty()&&!patch.empty();}
    void clear(){patch.clear();volume=delta=0;cost=protectedCount=0;error.clear();}
    void plan(const Surface &s,const road::Graph &g,const city::District &d,const vector<V> &points,bool free){
        clear();
        if(points.empty()||(shape==1&&points.size()<2)||(shape==2&&points.size()<3)){
            error="Укажите границы участка";return;
        }
        V start=points[0],low=start,high=start;
        for(auto p:points){
            low.x=min(low.x,p.x);low.z=min(low.z,p.z);high.x=max(high.x,p.x);high.z=max(high.z,p.z);
        }
        auto near=g.closest(start,64,true);
        if(reference==3&&near.index<0){error="Нет дороги в радиусе 64 м";return;}
        float total=0;
        vector<pair<int,float>> weights;
        int pad=shape==0?radius:0;
        for(int j=max(1,int((low.z+2048-pad)/8));j<=min(511,int((high.z+2048+pad)/8));j++)
        for(int i=max(1,int((low.x+2048-pad)/8));i<=min(511,int((high.x+2048+pad)/8));i++){
            int k=j*513+i;V p=s.land.vertices[k].p;
            if(max(abs(p.x),abs(p.z))>=s.region.extent){error="За границей города";continue;}
            float dist=road::flat(p-start)/radius;
            if(shape==0&&dist>1)continue;
            if(shape==1&&(p.x<low.x||p.z<low.z))continue;
            if(shape==2&&!metro::inside(p,points))continue;
            if(p.y<.35f||s.at(i-1,j)<=0||s.at(i+1,j)<=0||s.at(i,j-1)<=0||s.at(i,j+1)<=0){
                error="Вода или берег · уменьшите участок";continue;
            }
            bool blocked=g.closest(p,3,true).index>=0;
            for(auto &kv:d.lots){
                auto &b=kv.second;
                if(abs(dot(p-b.center,b.across))<b.width*.5f+9&&abs(dot(p-b.center,b.back))<b.depth*.5f+9){blocked=true;break;}
            }
            if(blocked){protectedCount++;continue;}
            total+=p.y;
            weights.push_back({k,shape||feather<=0?1.f:1-smooth(1-feather,1,dist)});
        }
        if(weights.empty()){if(error.empty())error="Нет свободной земли";return;}
        target=reference==0?s.ground(start.x,start.z):reference==1?total/weights.size():reference==2?height:near.p.y;
        double amount=0;
        for(auto [k,w]:weights){
            auto p=s.land.vertices[k].p;float h=target;
            auto y=[&](int n){return s.land.vertices[k+n].p.y;};
            switch(mode){
            case 1:h=p.y+strength;break;
            case 2:h=p.y-strength;break;
            case 3:h=mix(p.y,.25f*(y(-1)+y(1)+y(-513)+y(513)),min(1.f,strength*.25f));break;
            case 4:h+=strength*(p.x-start.x)/radius;break;
            case 5:h=max(target,p.y);break;
            case 6:h=p.y+strength*max(0.f,1-abs(p.z-start.z)/radius);break;
            case 7:h=p.y-strength*max(0.f,1-abs(p.z-start.z)/radius);break;
            case 8:h=s.original[k];w=1;break;
            }
            h=mix(p.y,h,w);
            if(h<.35f||h>1000){error="Недопустимая высота или риск затопления";continue;}
            float change=abs(h-p.y);
            if(change<.0001f)continue;
            float soil=1+smooth(50,200,p.y)+.2f*noise(p.x/70,p.z/70);
            amount+=64*(.5+change*soil*(mode==3?1.2:1)+max(0.f,change-4)*1.5);
            volume+=change*64;delta=max(delta,change);patch.push_back({k,h});
        }
        cost=free?0:llround(amount);
        if(patch.empty()&&error.empty())error="Высота не изменится";
    }
#include "RoadGrade.inc"
    // Validate the new grid on a copy. Never invalidate an occupied parcel.
    bool apply(Surface &s,zone::Grid &z,city::District &d,const road::Graph &g,money::Economy &e,city::Placement *building=nullptr,bool municipal=true){
        if(!ready()||!e.afford(cost))return false;
        Surface::Changes old;
        for(auto [k,v]:patch)old.emplace_back(k,s.land.vertices[k].p.y);
        s.deform(patch);
        auto grid=z;grid.rebuild(s,g);
        for(auto &kv:d.lots)if(!d.fits(grid,kv.second)){
            error="Площадка затрагивает здание";s.deform(old);return false;
        }
        if(building){
            auto candidate=*building;
            candidate.aim(candidate.last,s,grid,d,g);
            bool publicFunds=municipal||metro::publicSite(candidate.choice.project)||candidate.choice.parking||candidate.choice.civic>=0||candidate.choice.plant>=0;
            if(!candidate.valid||candidate.preview.key!=building->preview.key||!e.afford(cost+(publicFunds?e.quote(candidate.preview).price:0))){
                s.deform(old);return false;
            }
            auto copy=d;
            if(!e.place(candidate,grid,copy,s,municipal)){s.deform(old);return false;}
            *building=std::move(candidate);d=std::move(copy);
        }
        z=std::move(grid);
        if(cost)e.spend(cost,money::Building);
        return true;
    }
};
}
