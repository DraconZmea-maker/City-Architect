#pragma once
#include "Products.hpp"
namespace ca::metro {
enum Group {School,Post,Radio,Compute,Bus,Tram,Taxi,Metro,Rail,Sea,Air,Sport,Culture,Leisure,Auto,Retail,Heat,Winter,Defense,Monitoring,Drainage,Groups};
constexpr const char *sections[]={"Образование","Почта","Связь","Дата-центры","Автобусы","Трамваи","Такси","Метро","Железная дорога","Порты и паромы","Авиация","Спорт","Культура","Отдых","Автомобили","Торговля","Отопление","Зимние службы","Гражданская оборона","Мониторинг","Ливневая канализация"};
constexpr int budgets[]={10,18,19,20,1,21,22,23,24,25,26,27,28,12,14,14,29,31,32,33,4};
constexpr int thresholds[]={0,100,250,500,1000,2000,5000,10000,20000,35000,50000,75000,100000,250000,500000};
constexpr const char *ranks[]={"Поселение","Деревня","Село","Посёлок","Крупный посёлок","Малый город","Город","Развивающийся город","Большой город","Крупный город","Региональный центр","Столица","Мегаполис","Мегаполис мирового уровня","Сверхмегаполис"};
constexpr int bonus(int level){return 15000*level;}
enum Project {
    Nursery,Kindergarten,Primary,Secondary,Gymnasium,College,Technical,University,Medical,Academy,Technology,Research,
    Mailbox,Branch,Central,Sorting,Parcel,Pickup,Locker,
    FourG,FiveG,Antenna,Hub,Provider,Telecom,Exchange,Television,Server,
    Data,Cloud,AI,Lab,Super,
    Garage,LargeGarage,ElectricGarage,Stop,Shelter,Station,Terminal,Intercity,
    TramDepot,TramStop,TaxiPark,TaxiRank,
    MetroDepot,Underground,Subway,Transfer,SurfaceStop,Elevated,
    RailDepot,Platform,SmallRail,RailStation,CentralRail,GrandRail,CargoRail,Shunt,
    Port,Wharf,Container,Tanker,Ferry,River,Pier,
    Hangar,Airport,FreightAir,Tower,Apron,Jetway,AirFuel,Ground,
    Gym,Pool,Court,Stadium,Cinema,Theatre,Museum,Library,Arcade,Park,Square,
    Budget,Standard,Premium,Electric,Used,Workshop,Tires,Petrol,Charger,Spares,
    Grocery,Supermarket,Hyper,Apparel,Gadgets,Interior,Pharmacy,Coffee,Dining,Mall,Bank,MidDepot,Bay,TramSmall,TramLarge,TramHall,CabLarge,CabEV,BusTram,BusRail,BusMetro,Interchange,
    ThreeSmall,ThreeG,ThreeLarge,FourSmall,FourLarge,FiveSmall,FiveLarge,FiveMicro,Relay,FiberNode,
    HeatSmall,HeatGas,HeatElectric,HeatCoal,HeatBio,CHP,Geothermal,Recovery,HeatPump,HeatPoint,
    SnowSmall,SnowBase,SnowHQ,SaltStore,SnowDump,
    CivilOffice,CrisisCenter,RescueHQ,WeatherStation,WaterGauge,Seismograph,WarningCenter,
    Relief,SafeRoom,Bunker,EmergencyStock,Inlet,StormPump,Basin,Channel,Count
};
struct Spec {
    const char *name;Group group;int level,jobs,capacity,price;
    int good=-1;
    bool city()const{return (group!=Compute&&group<Auto)||group>=Heat;}
    int budget()const{return budgets[group];}
};
using namespace trade;
constexpr Spec list[]={
    {"Ясли «Капля»",School,1,3,36,14000},{"Детский сад «Лучик»",School,1,5,80,24000},
    {"Начальная школа «Лира»",School,1,8,160,36000},{"Средняя школа № 1",School,2,14,360,60000},
    {"Гимназия «Сфера»",School,4,22,520,96000},{"Колледж «Практика»",School,4,18,420,87000},
    {"Техникум «Станок»",School,5,22,500,99000},{"Университет «Нева»",School,6,40,1200,220000},
    {"Медицинский университет",School,7,46,850,265000},{"Академия полиции",School,6,28,540,184000},
    {"Технологический университет",School,8,60,1500,344000},{"НИИ «Орбита»",School,10,75,180,560000},
    {"Почтовый ящик",Post,1,0,20,450},{"Почта «Квартал»",Post,1,3,80,12500},{"Главпочтамт",Post,4,15,400,85000},
    {"Сортировочный центр",Post,3,12,800,86000},{"Посылочный центр",Post,5,20,1200,113000},
    {"Пункт выдачи",Post,1,2,60,7600},{"Постамат",Post,2,0,40,1400},
    {"Вышка 4G",Radio,1,1,250,12000},{"Вышка 5G",Radio,5,2,900,45000},{"Антенна «Радиус»",Radio,2,1,120,7000},
    {"Узел связи",Radio,2,3,900,29000},{"Провайдер «Город»",Radio,1,4,1500,44000},
    {"Телеком-центр",Radio,4,12,6000,129000},{"Международный узел",Radio,1,5,5000,51000},
    {"Телебашня «Эфир»",Radio,9,16,4300,215000},{"Серверная станция",Radio,3,5,1600,49000},
    {"Дата-центр «Байт»",Compute,4,8,100,95000},{"Облачный центр",Compute,6,14,300,172000},
    {"Дата-центр ИИ",Compute,8,25,550,308000},{"Лаборатория ИИ",Compute,9,34,720,425000},
    {"Суперкомпьютер «Полюс»",Compute,11,45,1200,870000},
    {"Автопарк «Старт»",Bus,1,4,4,26000},{"Автопарк «Магистраль»",Bus,4,18,20,99000},
    {"Депо электробусов",Bus,5,10,12,107000},{"Остановка",Bus,1,0,35,800},{"Павильон",Bus,1,0,65,1700},
    {"Автостанция",Bus,2,2,120,18000},{"Автовокзал",Bus,4,8,320,75000},{"Межгород",Bus,6,14,600,154000},
    {"Трамвайное депо",Tram,3,14,12,119000},{"Трамвайная остановка",Tram,3,0,90,3800},
    {"Таксопарк",Taxi,2,6,12,21000},{"Стоянка такси",Taxi,2,0,12,1800},
    {"Депо метро",Metro,6,24,10,225000},{"Малая станция метро",Metro,6,6,180,57000},{"Метро «Площадь»",Metro,6,8,340,104000},
    {"Пересадочный узел",Metro,8,16,1050,250000},{"Наземная станция",Metro,6,5,230,55000},{"Надземная станция",Metro,7,9,360,125000},
    {"Локомотивное депо",Rail,5,20,14,182000},{"Платформа",Rail,5,1,90,11000},{"Малая станция",Rail,5,4,190,41000},
    {"Вокзал «Север»",Rail,6,11,480,112000},{"Центральный вокзал",Rail,8,18,1100,255000},{"Главный вокзал",Rail,10,31,2300,445000},
    {"Грузовая станция",Rail,5,14,480,153000},{"Сортировочная станция",Rail,7,19,740,211000},
    {"Морской вокзал",Sea,5,14,360,120000},{"Грузовой причал",Sea,4,10,340,97000},
    {"Контейнерный терминал",Sea,6,20,960,158000},{"Нефтяной терминал",Sea,6,14,860,178000},
    {"Паромная переправа",Sea,3,4,120,35000},{"Речной вокзал",Sea,4,8,210,67000},{"Пристань",Sea,3,2,55,18000},
    {"Ангар",Air,8,16,6,210000},{"Аэротерминал",Air,8,28,450,431000},{"Авиагрузовой терминал",Air,8,17,300,210000},
    {"Диспетчерская вышка",Air,8,9,14,82000},{"Перрон",Air,8,4,3,35000},{"Телетрап",Air,8,2,130,44000},
    {"Авиатопливная база",Air,8,6,240,96000,Fuel},{"Наземная служба",Air,8,12,12,84000},
    {"Спортзал",Sport,1,3,35,21000},{"Бассейн",Sport,3,7,80,54000},{"Спортплощадка",Sport,1,1,24,5600},
    {"Стадион «Рекорд»",Sport,7,19,950,238000},{"Кинотеатр",Culture,3,4,160,66000},{"Театр",Culture,5,12,320,96000},
    {"Музей",Culture,4,8,240,89000},{"Библиотека",Culture,1,3,65,22000},
    {"Развлекательный центр",Leisure,4,9,300,82000},{"Парк «Роща»",Leisure,2,3,180,19000},{"Сквер",Leisure,1,1,45,3500},
    {"Автосалон «Старт»",Auto,2,4,8,35000,MotorCar},{"Автосалон «Город»",Auto,3,5,12,51000,MotorCar},
    {"Автосалон «Гранд»",Auto,6,7,12,89000,MotorCar},{"Электромобили «Ток»",Auto,5,6,10,73000,EV},
    {"Автосалон с пробегом",Auto,1,3,6,22000,UsedCar},{"Автосервис",Auto,1,4,6,23000,Parts},
    {"Шиномонтаж",Auto,1,2,4,12000,Parts},{"АЗС",Auto,1,3,12,25000,Fuel},{"Зарядная станция",Auto,2,2,8,21000},
    {"Автозапчасти",Auto,1,2,20,13000,Parts},
    {"Продуктовая лавка",Retail,1,2,25,11500,Bread},{"Супермаркет «Лист»",Retail,2,6,80,40000,Food},
    {"Гипермаркет",Retail,4,12,220,90000,Food},{"Одежда",Retail,2,3,30,19000,Clothes},{"Электроника",Retail,3,5,40,32000,Electronics},
    {"Мебель",Retail,3,4,40,31000,Furniture},{"Аптека",Retail,1,3,20,18000,MedicineBox},{"Кофейня",Retail,1,2,20,16000,Drink},
    {"Ресторан «Берег»",Retail,2,6,50,37000,Sausage},{"Торговый центр «Волна»",Retail,4,12,175,87000,Goods},
    {"Банк «Капитал»",Retail,2,6,42,39000},
    {"Средний автобусный парк",Bus,2,10,10,58000},{"Остановка с карманом",Bus,1,0,55,2300},
    {"Малое трамвайное депо",Tram,2,5,4,54000},{"Большое трамвайное депо",Tram,5,25,24,181000},
    {"Трамвайная станция",Tram,3,5,185,23500},{"Большой таксопарк",Taxi,3,14,32,57000},
    {"Электротакси · база",Taxi,4,8,16,65000},{"Узел автобус – трамвай",Bus,3,6,230,39000},
    {"Узел автобус – поезд",Bus,5,9,355,73000},{"Узел автобус – метро",Bus,6,10,390,83000},
    {"Терминал «Союз»",Bus,8,17,720,188000},
    {"Малая вышка 3G",Radio,1,1,90,4200},{"Вышка 3G",Radio,1,1,150,6800},{"Большая вышка 3G",Radio,1,2,320,13800},
    {"Малая вышка 4G",Radio,1,1,165,8500},{"Большая вышка 4G",Radio,3,3,750,31700},
    {"Городская станция 5G",Radio,4,1,550,29000},{"Большая станция 5G",Radio,6,4,2100,84000},
    {"Микростанция 5G",Radio,3,1,330,18000},{"Радиорелейная станция",Radio,2,2,1000,22000},
    {"Распределитель оптоволокна",Radio,1,1,1600,13000},
    {"Малая котельная",Heat,1,2,500,11800,trade::Coal},{"Газовая котельная",Heat,2,4,2400,37000,trade::NaturalGas},
    {"Электрокотельная",Heat,1,2,800,18900},{"Угольная котельная",Heat,2,6,3500,44000,trade::Coal},
    {"Котельная на биомассе",Heat,3,4,1700,49500,trade::Logs},{"Теплоэлектроцентраль",Heat,5,21,14500,188000,trade::NaturalGas},
    {"Геотермальная станция",Heat,6,6,4100,135000},{"Утилизация промышленного тепла",Heat,4,4,1400,53000},
    {"Насосная станция теплосети",Heat,1,2,5000,17400},{"Тепловой пункт",Heat,1,1,3000,8900},
    {"Малая база зимнего обслуживания",Winter,1,2,1,11500},{"База зимнего обслуживания",Winter,2,6,3,32500},
    {"Центр зимнего обслуживания",Winter,4,16,7,82000},{"Склад реагентов",Winter,1,2,1200,15500},
    {"Площадка хранения снега",Winter,1,2,4000,12500},
    {"Малый центр гражданской обороны",Defense,1,3,90,16000},{"Центр чрезвычайных ситуаций",Defense,3,9,300,46000},
    {"Спасательный центр",Defense,4,18,650,115000},{"Метеостанция",Monitoring,1,2,60,12000},
    {"Пост мониторинга воды",Monitoring,1,2,90,13000},{"Сейсмическая станция",Monitoring,3,4,30,36000},
    {"Центр раннего предупреждения",Monitoring,2,5,120,42000},{"Пункт временного размещения",Defense,1,3,60,9500},
    {"Малое убежище",Defense,1,2,120,17400},{"Крупное убежище",Defense,4,10,960,126000},
    {"Склад чрезвычайных запасов",Defense,2,3,2400,18500},
    {"Дождеприёмник",Drainage,1,0,45,700},{"Ливневая насосная станция",Drainage,2,3,340,15600},
    {"Накопительный резервуар",Drainage,2,1,620,24500},{"Водоотводный канал",Drainage,1,0,120,2800}
};
static_assert(sizeof(list)/sizeof(Spec)==Count);
inline int generationOf(int t){
    if(t>=ThreeSmall&&t<=ThreeLarge)return 3;
    if(t==FourG||t==Antenna||t==FourSmall||t==FourLarge||t==Television)return 4;
    return t==FiveG||(t>=FiveSmall&&t<=FiveMicro)?5:0;
}
inline int radius(int t){
    switch(t){
        case ThreeSmall:return 330;case ThreeG:return 530;case ThreeLarge:return 760;
        case FourSmall:return 200;case FourG:return 360;case FourLarge:return 560;
        case FiveSmall:return 125;case FiveG:return 210;case FiveLarge:return 325;case FiveMicro:return 80;
        case Antenna:return 145;case Television:return 650;case Relay:return 840;
        default:return 0;
    }
}
inline bool depot(int i){return (i>=Garage&&i<=ElectricGarage)||i==TramDepot||i==TaxiPark||i==MetroDepot||i==RailDepot||i==Pier||i==Hangar||i==MidDepot||i==TramSmall||i==TramLarge||i==CabLarge||i==CabEV;}
inline bool station(int i){return (i>=Stop&&i<=FreightAir&&!depot(i))||i==Bay||i==TramHall||(i>=BusTram&&i<=Interchange);}
inline bool matches(int t,int mode){
    return t>=0&&(list[t].group==Bus+mode||(t==Interchange&&mode<5)||(t==BusTram&&mode==1)||(t==BusRail&&mode==4)||(t==BusMetro&&mode==3));
}
inline bool freightHub(int i){return i==CargoRail||i==Shunt||i==Wharf||i==Container||i==Tanker||i==FreightAir;}
inline bool publicSite(int i){return i>=0&&list[i].city();}
inline V wind(V q,int minute){
    float a=minute*.0011f+.5f*sinf(q.z*.003f+minute*.0004f);
    return V{cosf(a),0,sinf(a)}*(3+8*noise(q.x/600.f+minute*.0003f,q.z/640.f));
}
}
