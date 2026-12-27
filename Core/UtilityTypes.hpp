#pragma once
#include "Products.hpp"
namespace ca::utility {
enum Plant {CoalPlant,Gas,Oil,Nuclear,Solar,Wind,Hydro,Biomass,Transformer,Distribution,Intake,Pump,Well,Tower,Tank,Filter,WaterWorks,Lift,Outlet,Small,Large,Deep,Basin,
 MiniWind,MaxWind,SeaWind,SunFarm,Diesel,GridGate,CellS,CellM,CellL,Kiosk,MainStation,HighStation,Traction,
 BoreS,BoreM,BoreL,RiverS,RiverL,LiftS,LiftL,Outfall,Medium,Count};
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
    {"Средняя ВЭУ «Бриз»",620,34000,1,0},
    {"ГЭС «Порог»",3200,310000,9,0},
    {"БиоТЭЦ «Роща»",1850,120000,7,0,trade::Logs,1,2},
    {"Трансформатор «Вольт»",4800,39000,2,0},
    {"Подстанция «Линия»",1600,18000,1,0},
    {"Речной забор «Исток»",170,39000,3,16},
    {"Насосная «Напор»",400,18000,2,12},
    {"Скважина «Ключ»",65,27000,2,10},
    {"Башня-резервуар «Капля»",50,25000,1,0,-1,0,0,280},
    {"Резервуар «Озеро»",200,51000,1,0,-1,0,0,1800},
    {"Фильтры «Кристалл»",210,47000,4,18,trade::Chem},
    {"Водозабор «Волна»",540,136000,8,54},
    {"КНС «Подъём»",450,21000,2,13},
    {"Канализационный выпуск «Русло»",280,16000,1,4,-1,0,1},
    {"Очистные «Ручей»",85,41000,4,15,trade::Chem,0,.18f},
    {"Очистные «Дельта»",360,123000,9,37,trade::Chem,0,.08f},
    {"Биофильтр «Лагуна»",620,235000,15,64,trade::Chem,0,.015f},
    {"Накопитель «Контур»",130,32000,1,0,-1,0,0,720},
    {"ВЭУ «Ласточка» · малая",145,9500,1,0},
    {"ВЭУ «Вихрь» · крупная",1550,83000,3,0},
    {"Морская ВЭУ «Прибой»",2450,128000,4,0},
    {"Солнечная ферма «Полдень»",5100,198000,7,0},
    {"Дизельный резерв «Дежурный»",370,14800,1,0,trade::Fuel,0,5},
    {"Внешний энергоузел «Рубеж»",12000,85000,3,0},
    {"АКБ «Искра»",120,11000,1,0,-1,0,0,300},
    {"АКБ «Ритм»",650,46000,2,0,-1,0,0,1900},
    {"Батарейный парк «Волна»",3400,210000,6,0,-1,0,0,16000},
    {"Трансформаторная будка «Двор»",420,5600,1,0},
    {"Подстанция «Округ»",9200,75500,4,0},
    {"Высоковольтная подстанция «Узел»",30000,162000,7,0},
    {"Тяговая подстанция «Контакт»",2600,26000,2,0},
    {"Башня со скважиной «Родник»",18,14500,1,4,-1,0,0,48},
    {"Башня со скважиной «Поток»",65,43000,2,11,-1,0,0,260},
    {"Башня со скважиной «Высота»",170,97000,4,27,-1,0,0,820},
    {"Малый водозабор «Берег»",38,11500,1,5},
    {"Большой водозабор «Фарватер»",720,106000,8,58},
    {"Малая КНС «Ступень»",65,7900,1,5},
    {"Большая КНС «Каскад»",900,61000,4,36},
    {"Малый выпуск «Устье»",45,5500,1,2,-1,0,1},
    {"Очистные «Приток»",180,72000,6,26,trade::Chem,0,.13f}
};
static_assert(sizeof(catalog)/sizeof(*catalog)==Count);
inline bool solar(int t){return t==Solar||t==SunFarm;}
inline bool turbine(int t){return t==Wind||(t>=MiniWind&&t<=SeaWind);}
inline float hub(int t){return t==MiniWind?12.f:t==MaxWind?25.f:t==SeaWind?30.f:19.f;}
inline bool battery(int t){return t>=CellS&&t<=CellL;}
inline bool station(int t){return t==Transformer||t==Distribution||(t>=Kiosk&&t<=Traction);}
inline bool generator(int t){return (t>=0&&t<Transformer)||turbine(t)||t==SunFarm||t==Diesel;}
inline bool high(int t){return station(t)||(t>=0&&t<=Nuclear)||t==Hydro||t==GridGate||t==SeaWind||t==SunFarm;}
inline bool bore(int t){return t>=BoreS&&t<=BoreL;}
inline bool riverIntake(int t){return t==Intake||t==WaterWorks||t==RiverS||t==RiverL;}
inline bool lift(int t){return t==Lift||t==LiftS||t==LiftL;}
inline bool raw(int t){return t==Outlet||t==Outfall;}
inline bool sink(int t){return (t>=Outlet&&t<Basin)||t==Outfall||t==Medium;}
inline int group(int t){return t<Intake||(t>=MiniWind&&t<=Traction)?0:(t>=Intake&&t<Lift)||(t>=BoreS&&t<=RiverL)?1:2;}
inline bool shore(int t){return t==Hydro||t==SeaWind||riverIntake(t)||raw(t);}
inline V waterPoint(V q,const Surface &s,float depth=.5f){
    for(int r=4;r<=48;r+=4)for(int i=0;i<32;++i){
        V p=q+V{cosf(i*pi/16),0,sinf(i*pi/16)}*float(r);
        if(s.ground(p.x,p.z)<-depth)return {p.x,0,p.z};
    }
    return q;
}
inline float riverFlow(V q){
    float width=1.f+fabsf(Surface::river(q.z+45)-Surface::river(q.z-45))*.008f;
    return clamp((.81f+.15f*cosf(q.z*.009f))/width,.32f,1.f);
}
inline bool allowed(int t,V q,const Surface &s){
    if(t<0)return true;
    if(t>=Count)return false;
    if(shore(t)){
        if(!s.region.kind&&t!=SeaWind&&fabsf(q.x-s.river(q.z))>130)return false;
        V v=waterPoint(q,s,t==SeaWind?2.f:.5f);
        return v.x!=q.x||v.z!=q.z;
    }
    if(t==GridGate)return max(fabsf(q.x),fabsf(q.z))>=s.region.extent-148;
    return true;
}
struct Meter {
    float need[3]{},got[3]{},quality=1,stored=0,storedQuality=1,pending=0,wear=100,rate=0,stock=0;
    float traction=0,charge=0,pressure=0,loss=0;
    int fault=0,visitors=0;
    float reliability=1,arrears[3]{};
    int funding=100,limit=100,age=0;
    bool enabled=true;
    long long bill[3]{};
    float ratio(int i)const{return need[i]>.00001f?min(1.f,got[i]/need[i]):1.f;}
};
}
