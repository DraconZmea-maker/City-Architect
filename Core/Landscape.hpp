#pragma once
#include "Transit.hpp"
namespace ca::metro {
constexpr const char *species[]={"Ель","Пихта","Сосна","Кедр","Можжевельник","Дуб","Липа","Ясень","Клён","Берёза","Ива","Тополь","Вяз","Ольха","Каштан","Рябина","Сирень","Цветник","Газон"};
struct Sapling {V p;int kind;float size,yaw;};
struct Area {vector<V> points,cells;float hectares=0;int richness=0;};
inline bool inside(V p,const vector<V> &shape){
    bool in=false;
    for(size_t i=0,j=shape.size()-1;i<shape.size();j=i++){
        V a=shape[i],b=shape[j];
        if((a.z>p.z)!=(b.z>p.z)&&p.x<(b.x-a.x)*(p.z-a.z)/(b.z-a.z)+a.x)in=!in;
    }
    return in;
}
inline bool crossEdge(V a,V b,V c,V d){
    return road::det(b-a,c-a)*road::det(b-a,d-a)<0&&road::det(d-c,a-c)*road::det(d-c,b-c)<0;
}
struct Landscape {
    vector<Sapling> trees;
    map<Key,Area> areas;
    vector<pair<V,V>> fiber;
    int radius=24,density=55,kind=0,brush=0;
    array<int,1024> foliage{},noiseMap{};
    vector<Sapling> preview;
    void scatter(World w,const Surface &s,V p){
        preview.clear();
        unsigned seed=scramble(zone::bucket(p,2));
        auto random=[&](){seed=scramble(seed+3);return float(seed%10000)/10000;};
        int count=brush==0?1:radius*radius*density/700+1;
        auto hit=w.g.closest(p,36,true);
        for(int i=0;i<min(count,640);i++){
            float a=random()*2*pi;V q=p;
            if(brush==2){
                if(hit.index<0)return;
                auto &e=w.g.edges[hit.index];float dist=road::metres(e.path)*i/count;
                V v=road::atDistance(e.path,dist),dir=unit(road::horizontal(road::atDistance(e.path,dist+1)-v));
                q=v+road::side(dir)*(e.frontage()+2);
            }else if(brush)q=p+V{cosf(a),0,sinf(a)}*(sqrtf(random())*radius);
            q.y=s.ground(q.x,q.z);
            if(q.y<.3f||max(fabsf(q.x),fabsf(q.z))>=2048)continue;
            auto near=w.g.closest(q,24,true);
            if(near.index>=0&&flat(near.p-q)<=w.g.edges[near.index].frontage())continue;
            bool block=false;
            for(auto &it:w.d.lots){
                auto &b=it.second;
                if(abs(dot(q-b.center,b.across))<b.width/2&&abs(dot(q-b.center,b.back))<b.depth/2){block=true;break;}
            }
            if(!block)preview.push_back({q,kind,.75f+random()*.56f,random()*2*pi});
        }
    }
    bool plant(World w){
        long long cost=preview.size()*(kind<16?32:11);
        if(preview.empty()||!w.e.afford(cost))return false;
        w.e.transfer(w.e.cash,w.e.external,cost,money::Building);
        for(auto t:preview){trees.push_back(t);foliage[utility::cell(t.p)]++;}
        preview.clear();return true;
    }
    void erase(V p){
        trees.erase(remove_if(trees.begin(),trees.end(),[&](auto &t){
            if(flat(p-t.p)>(brush?radius:2))return false;
            --foliage[utility::cell(t.p)];return true;
        }),trees.end());
    }
    string survey(Key key,Area &area,World w,const Surface &s){
        if(!w.d.lots.count(key))return "Выберите работающее предприятие";
        auto &b=w.d.lots.at(key);int r=b.production.recipe;
        int source=r>=0&&r<stores?recipes[r].source:-1;
        if(source<0&&!utility::solar(b.design.plant))return "Нужна ферма, добыча или солнечный парк";
        auto &v=area.points;area.cells.clear();area.hectares=0;area.richness=0;
        if(v.size()<3||v.size()>96)return "Нужно от 3 до 96 вершин";
        V minP=v[0],maxP=v[0];
        for(size_t i=0;i<v.size();i++){
            V a=v[i],c=v[(i+1)%v.size()];
            if(flat(b.center-a)>430)return "Граница дальше 430 м от корпуса";
            minP.x=min(minP.x,a.x);minP.z=min(minP.z,a.z);maxP.x=max(maxP.x,a.x);maxP.z=max(maxP.z,a.z);
            area.hectares+=road::det(a,c)*.00005f;
            for(size_t j=i+1;j<v.size();j++)if(crossEdge(a,c,v[j],v[(j+1)%v.size()]))return "Контур пересекает себя";
            for(auto &it:areas)if(it.first!=key){
                auto &other=it.second.points;
                if(inside(a,other)||inside(other[0],v))return "Участок занят";
                for(size_t j=0;j<other.size();j++)if(crossEdge(a,c,other[j],other[(j+1)%other.size()]))return "Пересечение границ";
            }
        }
        area.hectares=fabsf(area.hectares);
        for(float x=minP.x+4;x<maxP.x;x+=8)for(float z=minP.z+4;z<maxP.z;z+=8){
            V q{x,s.ground(x,z),z};if(!inside(q,v)||q.y<.4f)continue;
            auto h=w.g.closest(q,24,true);if(h.index>=0&&flat(h.p-q)<w.g.edges[h.index].frontage()+3)continue;
            bool block=false;
            for(auto &it:w.d.lots)if(flat(q-it.second.center)<it.second.width*.72f+3){block=true;break;}
            if(block)continue;
            auto dep=source<0?trade::Deposit{100,100,0}:w.market.resources.sample(s,q,source,w.p.day());
            if(!dep.remaining)continue;
            area.cells.push_back(q);area.richness+=dep.density;
        }
        if(area.cells.empty())return "Нет свободной земли с нужным ресурсом";
        area.richness/=int(area.cells.size());return {};
    }
    void geology(World w,const Surface &s){
        for(auto it=areas.begin();it!=areas.end();){
            if(!w.d.lots.count(it->first)){it=areas.erase(it);continue;}
            auto &b=w.d.lots.at(it->first);auto &area=it->second;
            b.areaYield=min(1.f,area.cells.size()/90.f);
            if(b.production.recipe>=0&&b.production.recipe<stores){
                int src=recipes[b.production.recipe].source;
                if(src>=0){
                    b.areaYield=0;
                    for(auto q:area.cells){
                        auto dep=w.market.resources.sample(s,q,src,w.p.day());
                        if(dep.remaining){
                            b.sourcePoint=q;
                            b.areaYield=min(1.f,area.cells.size()*dep.density/4000.f);
                            if(src==trade::Field){
                                int cells=int(area.cells.size());
                                if(w.market.fieldSize[it->first]!=cells)w.market.passes[it->first]=0;
                                w.market.fieldSize[it->first]=cells;
                                float fertility=.01f*area.richness;
                                b.areaYield=min(2.5f,float(area.cells.size())*.0064f*fertility*2.8f);
                            }
                            break;
                        }
                    }
                }
            }
            ++it;
        }
    }
    void environment(World w,utility::System &u){
        noiseMap.fill(0);
        auto prev=u.terrain;
        for(int i=0;i<1024;i++){
            auto &cell=u.terrain[i];V pos=Resources::center(i),windDir=wind(pos,w.now());
            int src=utility::cell(pos-unit(windDir)*110);
            cell.air=max(0.f,(prev[i].air*.90f+prev[src].air*.10f)*(1-min(.15f,.001f*foliage[i])));
            if(i>=32&&abs(pos.x-Surface::river(pos.z))<170)cell.river=prev[i].river*.84f+prev[i-32].river*.16f;
        }
        for(auto &a:w.sim.agents)if(!a.foot&&a.step==traffic::Travel){
            int i=utility::cell(a.p);noiseMap[i]+=2;u.terrain[i].air=min(1.f,u.terrain[i].air+.0004f);
        }
        for(auto &e:w.g.edges)if(road::types[e.type].express)for(auto q:e.path)noiseMap[utility::cell(q)]=max(42,noiseMap[utility::cell(q)]);
        for(auto &it:w.d.lots){
            auto &b=it.second;int i=utility::cell(b.center),x=b.design.project;
            if(w.market.operating.count(it.first)||(b.design.plant>=0&&utility::generator(b.design.plant)&&b.meter.rate>0))noiseMap[i]+=25;
            if(x>=0&&list[x].group>=Tram&&list[x].group<=Air&&usable(w,it.first))noiseMap[i]+=list[x].group==Air?56:24;
        }
    }
};
}
