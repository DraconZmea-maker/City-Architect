#pragma once
#include "Products.hpp"
namespace ca::utility {
enum Plant {CoalPlant,Gas,Oil,Nuclear,Solar,Wind,Hydro,Biomass,Transformer,Distribution,Intake,Pump,Well,Tower,Tank,Filter,WaterWorks,Lift,Outlet,Small,Large,Deep,Basin,Count};
struct Spec {
    const char *title;
    int cap,cost,jobs,power;
    int input=-1;
    float water=0,dirty=0,storage=0;
};
inline constexpr Spec catalog[]={
    {"Угольная ТЭС «Горизонт»",6000,285000,18,0,trade::Coal,3,8},
    {"Газовая ТЭС «Искра»",4500,240000,12,0,trade::NaturalGas,1,3},
    {"Мазутная ТЭС «Зенит»",5200,256000,15,0,trade::Fuel,2,6},
    {"АЭС «Спектр»",30000,1650000,48,0,trade::AtomicFuel,12,.2f},
    {"Солнечный парк «Луч»",850,52000,2,0},
    {"ВЭУ «Бриз»",620,34000,1,0},
    {"ГЭС «Порог»",3200,310000,9,0},
    {"БиоТЭЦ «Роща»",1850,120000,7,0,trade::Logs,1,2},
    {"Трансформатор «Вольт»",4800,39000,2,0},
    {"Подстанция «Линия»",1600,18000,1,0},
    {"Речной забор «Исток»",170,39000,3,16},
    {"Насосная «Напор»",400,18000,2,12},
    {"Скважина «Ключ»",65,27000,2,10},
    {"Башня «Капля»",50,25000,1,0,-1,0,0,280},
    {"Резервуар «Озеро»",200,51000,1,0,-1,0,0,1800},
    {"Фильтры «Кристалл»",210,47000,4,18,trade::Chem},
    {"Водозабор «Волна»",540,136000,8,54},
    {"КНС «Подъём»",450,21000,2,13},
    {"Выпуск «Русло»",280,16000,1,4,-1,0,1},
    {"Очистные «Ручей»",85,41000,4,15,trade::Chem,0,.18f},
    {"Очистные «Дельта»",360,123000,9,37,trade::Chem,0,.08f},
    {"Биофильтр «Лагуна»",620,235000,15,64,trade::Chem,0,.015f},
    {"Накопитель «Контур»",130,32000,1,0,-1,0,0,720}
};
static_assert(sizeof(catalog)/sizeof(*catalog)==Count);
inline int group(int t){return t<Intake?0:t<Lift?1:2;}
inline bool shore(int t){return t==Hydro||t==Intake||t==WaterWorks||t==Outlet;}
inline bool allowed(int t,V q,const Surface &s){
    if(t<0)return true;
    if(t>=Count)return false;
    if(shore(t)){
        if(t==Hydro&&fabsf(q.x-s.river(q.z))>115)return false;
        for(int i=0;i<24;i++)if(s.ground(q.x+43*cosf(i*pi/12),q.z+43*sinf(i*pi/12))<-.5f)return true;
        return false;
    }
    return true;
}
struct Meter {
    float need[3]{},got[3]{},quality=1,stored=0,storedQuality=1,pending=0,wear=100,rate=0,stock=0;
    float reliability=1,arrears[3]{};
    int funding=100,limit=100,age=0;
    bool enabled=true;
    long long bill[3]{};
    float ratio(int i)const{return need[i]>.00001f?min(1.f,got[i]/need[i]):1.f;}
};
}
