#pragma once
#include "World.hpp"
#include <array>
namespace ca::trade {
enum Good {Grain,Greens,Meat,Milk,Logs,Oil,Coal,Ore,Rock,Sand,Clay,Board,Flour,Food,Sausage,Cheese,
    Fuel,Plastic,Metal,Brick,Cement,Glass,Chem,Panel,Bread,Drink,Furniture,Clothes,Goods,Electronics,
    Tools,Parts,Pack,Wire,Textile,Machine,NaturalGas,AtomicFuel,MedicineBox,Bandages,MedKit,Chip,Battery,MotorCar,EV,UsedCar,Count};
inline constexpr const char *names[]={"Зерно","Овощи","Скот","Молоко","Брёвна","Нефть","Уголь","Руда","Камень",
    "Песок","Глина","Доски","Мука","Консервы","Мясо","Сыр","Топливо","Полимеры","Металл","Кирпич","Цемент",
    "Стекло","Реагенты","Панели","Хлеб","Напитки","Мебель","Одежда","Бытовые товары","Электроника","Инструменты",
    "Автодетали","Упаковка","Провод","Ткань","Механизмы","Природный газ","Ядерное топливо","Медикаменты","Медматериалы","Медтехника","Микрочипы","Аккумуляторы","Автомобили","Электромобили","Авто с пробегом"};
enum Resource {Field,Forest,Crude,Carbon,Iron,Stone,Silica,Earth};
inline constexpr const char *minerals[]={"Почвы","Лес","Нефть","Уголь","Железо","Камень","Песок","Глина"};
struct Recipe {
    const char *title;int product,source=-1,a=-1,b=-1,second=-1;
    int output=12,minutes=60,staff=1,cost=54,unitsA=4,unitsB=3;
    int power=20,water=10,effluent=5,pollution=3;
};
inline constexpr Recipe recipes[]={
    {"Ферма «Заря»",Milk,Field},{"Нива · зерно",Grain,Field},{"Теплицы «Роса»",Greens,Field},
    {"Ферма «Луг»",Meat,Field,Grain},{"Лесхоз «Кедр»",Logs,Forest},{"Вышка «Полюс»",Oil,Crude},
    {"Шахта «Пласт»",Coal,Carbon},{"Рудник «Грань»",Ore,Iron},{"Карьер «Скала»",Rock,Stone},
    {"Карьер «Дюна»",Sand,Silica},{"Карьер «Охра»",Clay,Earth},
    {"Лесопилка «Брус»",Board,-1,Logs},{"Мельница «Колос»",Flour,-1,Grain},
    {"Консервный «Сад»",Food,-1,Greens,Pack},{"Комбинат «Очаг»",Sausage,-1,Meat},
    {"Сыроварня «Лето»",Cheese,-1,Milk},{"НПЗ «Факел»",Fuel,-1,Oil,-1,Plastic,14,90,2,110,8},
    {"Металлургия «Сплав»",Metal,-1,Ore,Coal,-1,12,90,2,105},{"Завод «Керамика»",Brick,-1,Clay,Coal},
    {"Цемент «Монолит»",Cement,-1,Rock,Clay},{"Стекольный «Блик»",Glass,-1,Sand,Coal},
    {"Химия «Синтез»",Chem,-1,Plastic,Fuel},{"Завод «Панель»",Panel,-1,Cement,Sand},
    {"Пекарня «Корка»",Bread,-1,Flour},{"Напитки «Ключ»",Drink,-1,Greens,Glass},
    {"Мебель «Линия»",Furniture,-1,Board,Metal},{"Ателье «Крой»",Clothes,-1,Textile},
    {"Утварь «Быт»",Goods,-1,Plastic,Metal},{"Электроника «Ток»",Electronics,-1,Wire,Plastic,-1,9,120,2,140},
    {"Инструмент «Зубр»",Tools,-1,Metal,Board},{"Детали «Привод»",Parts,-1,Metal,Plastic},
    {"Тара «Контур»",Pack,-1,Board,Plastic},{"Кабель «Виток»",Wire,-1,Metal,Plastic},
    {"Текстиль «Нить»",Textile,-1,Plastic,Chem},{"Сборка «Мотор»",Machine,-1,Parts,Electronics},
    {"Микрочипы «Кристалл»",Chip,-1,Sand,Chem,-1,8,90,3,200,6,3,120,40},
    {"Аккумуляторы «Ион»",Battery,-1,Metal,Chem,-1,5,100,2,170,6,4,100,30},
    {"Автозавод «Вектор»",MotorCar,-1,Parts,Electronics,-1,2,150,4,600,8,4,140,50},
    {"Электрокары «Вольт»",EV,-1,MotorCar,Battery,-1,2,120,4,540,2,2,160,50},
    {"Электроника «Схема»",Electronics,-1,Chip,Wire,-1,8,90,3,160},
    {"База сырья «Груз»",-1},{"Склад изделий «Дом»",-1},{"Продукты «Запас»",-1},{"Холодильник «Иней»",-1},
    {"Нефтебаза «Поток»",-1},{"Элеватор «Башня»",-1},{"Логистический центр «Узел»",-1}
};
constexpr int plants=sizeof(recipes)/sizeof(Recipe),stores=plants-7;
inline bool edible(int g){return g==Bread||g==Food||g==Cheese||g==Sausage||g==Greens||g==Drink||g==Milk;}
inline bool accepts(int recipe,int g){
    switch(recipe-stores){
        case 0:return g<=Clay;
        case 1:return g>=Panel&&g<=Machine;
        case 2:return edible(g)||g==Flour;
        case 3:return g==Milk||g==Meat||g==Cheese||g==Sausage;
        case 4:return g==Oil||g==Fuel;
        case 5:return g==Grain;
        case 6:return g<=Machine;
        default:return false;
    }
}
inline int base(int g){return g==MotorCar?2800:g==EV?4000:g==UsedCar?1900:g==Chip?180:g==Battery?350:g==MedKit?510:g==MedicineBox?145:g==AtomicFuel?2200:g==NaturalGas?42:g<=Clay?26:g<=Panel?52:80;}
using Basket=array<int,Count>;
enum Status {Idle,Running,NoLand,NoHands,NoInput,Full,NoRoad,NoCash,Closed,NoService};
inline constexpr const char *statuses[]={"Ожидание","Выпуск","Нет ресурса","Нет работников","Нужно сырьё","Склад заполнен","Нет подъезда","Нет средств","Закрыто","Нет коммуникаций"};
struct Stock {
    Basket qty{},incoming{},reserved{},unitCost{};
    int returnSpace=0;
    int recipe=-1,limit=120,cycles=0,produced=0,next=0,retail=0;
    Status state=Idle;
    int used()const{int n=0;for(int v:qty)n+=v;return n;}
    int free()const{int n=limit-used()-returnSpace;for(int v:incoming)n-=v;return n;}
    int available(int g)const{return qty[g]-reserved[g];}
    bool hold(int g,int n){if(n<=0||free()<n)return false;incoming[g]+=n;return true;}
    bool consume(int g,int n){if(n<=0||available(g)<n)return false;qty[g]-=n;return true;}
    int price(int g,int tax)const{
        int margin=clamp(25-available(g),-12,35)+tax;
        return clamp((max(base(g),unitCost[g])+5)*(100+margin)/100,base(g)*3/4,base(g)*3);
    }
};
static_assert(sizeof(names)/sizeof(*names)==Count);
}
