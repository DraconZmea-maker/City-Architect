#pragma once
namespace ca::civic {
enum Branch {Police,Medicine,Medic,Fire,Rescue,Funeral,Road,Waste,Prison,Branches};
inline constexpr const char *names[]={"Полиция","Здоровье","Скорая помощь","Пожарные","Спасатели","Похоронные службы","Дорожные службы","Отходы","Исправительные учреждения"};
enum Role {Patrol,Highway,Guard,Clinic,Hospital,Ambulance,Engine,Salvage,Workshop,Towing,Pound,Bureau,Morgue,Grave,Furnace,Collection,Dump,Sorting,Recycle,Burn};
struct Facility {const char *name;int branch,role,price,jobs,fleet,places,rate;};
inline constexpr Facility catalog[]={
    {"Пост «Квартал»",Police,Patrol,19000,4,1,2,1},
    {"Участок «Округ»",Police,Patrol,45000,12,3,6,2},
    {"Управление «Рубеж»",Police,Patrol,96000,28,6,14,4},
    {"Дорожная полиция «Дозор»",Police,Highway,48000,10,3,2,3},
    {"Главное управление «Центр»",Police,Patrol,175000,54,10,24,6},
    {"Следственный изолятор «Север»",Prison,Guard,61000,15,2,44,2},
    {"Исправительный центр «Путь»",Prison,Guard,127000,34,4,120,4},
    {"Медпункт «Исток»",Medicine,Clinic,16000,4,1,3,1},
    {"Поликлиника «Липы»",Medicine,Clinic,49000,14,2,20,3},
    {"Больница «Надежда»",Medicine,Hospital,94000,24,3,42,4},
    {"Клинический центр «Жизнь»",Medicine,Hospital,220000,65,6,130,6},
    {"Станция скорой помощи «Пульс»",Medic,Ambulance,45000,12,4,0,4},
    {"Травмоцентр «Опора»",Medicine,Hospital,75000,19,3,24,5},
    {"Реабилитация «Родник»",Medicine,Clinic,54000,11,1,14,2},
    {"Пожарное депо «Щит»",Fire,Engine,29000,6,1,0,2},
    {"Пожарная станция «Маяк»",Fire,Engine,64000,14,3,0,3},
    {"Пожарно-спасательная часть «Высота»",Fire,Engine,122000,29,6,0,5},
    {"Промышленная часть «Сплав»",Fire,Engine,104000,21,4,0,6},
    {"Пожарное управление «Вышка»",Fire,Engine,180000,43,8,0,6},
    {"Пункт спасателей «Рядом»",Rescue,Salvage,23000,5,1,0,2},
    {"Спасательный центр «Вектор»",Rescue,Salvage,64000,16,3,0,4},
    {"Спасательный комплекс «Атлас»",Rescue,Salvage,139000,33,7,0,6},
    {"База дорожников «Тракт»",Road,Workshop,27000,5,2,0,2},
    {"Ремонтное предприятие «Магистраль»",Road,Workshop,65000,16,5,0,5},
    {"Эвакуаторы «Тяга»",Road,Towing,28000,6,3,4,2},
    {"Стоянка «Сервис»",Road,Pound,38000,6,1,20,3},
    {"Бюро «Тишина»",Funeral,Bureau,18000,4,1,3,1},
    {"Городское бюро «Память»",Funeral,Bureau,38000,9,3,8,2},
    {"Морг «Берег»",Funeral,Morgue,44000,8,2,18,3},
    {"Мемориальный сад",Funeral,Grave,20000,4,1,64,1},
    {"Центральное кладбище",Funeral,Grave,67000,12,3,350,2},
    {"Крематорий «Свет»",Funeral,Furnace,81000,11,2,8,3},
    {"Сбор отходов «Двор»",Waste,Collection,16000,4,1,140,1},
    {"База мусоровозов «Чистый город»",Waste,Collection,32000,10,4,360,3},
    {"Полигон «Пласт»",Waste,Dump,37000,7,2,30000,2},
    {"Сортировка «Контур»",Waste,Sorting,63000,17,3,800,4},
    {"Вторсырьё «Цикл»",Waste,Recycle,111000,27,5,1500,6},
    {"Мусорная ТЭЦ «Факел»",Waste,Burn,136000,30,4,1700,8},
    {"Малая база ЖКХ",Rescue,Salvage,11500,4,1,0,1},
    {"Управление коммунальных работ",Rescue,Salvage,67000,18,6,0,4},
    {"Служба электросетей",Rescue,Salvage,26000,8,3,0,2},
    {"Служба водопровода",Rescue,Salvage,24000,7,3,0,2},
    {"Служба канализации",Rescue,Salvage,31000,9,3,0,3},
    {"Спецчасть «Стрела»",Fire,Engine,96000,18,4,0,5},
    {"Малая служба эвакуации",Road,Towing,14500,3,1,2,1},
    {"Эвакуационный центр «Магистраль»",Road,Towing,92000,18,8,12,5},
    {"Штрафстоянка «Контур»",Road,Pound,54000,9,2,52,3},
    {"Центр техпомощи «Старт»",Road,Towing,42000,8,3,6,4}
};
inline constexpr int count=sizeof(catalog)/sizeof(*catalog);
inline constexpr int funds[]={6,5,15,7,8,9,16,11,17};
constexpr int depotStart=38,depotEnd=43;
inline bool repairDepot(int type){return type>=depotStart&&type<depotEnd;}
inline float tank(int m){return m==11||m==27?9.f:m==24?3.f:m==9||m==26?6.f:4.f;}
inline bool towModel(int m){return m==15||(m>=28&&m<=31);}
inline int budget(int type){return (catalog[type].role==Towing||catalog[type].role==Pound)?30:repairDepot(type)&&type>=depotStart+2?2+type-depotStart-2:funds[catalog[type].branch];}
inline constexpr const char *vehicles[]={"Патруль","Внедорожник полиции","Дорожный патруль","Фургон полиции","Автозак","Скорая помощь","Реанимобиль","Медицинский микроавтобус","Перевозка пациентов","Автоцистерна","Автолестница","Тяжёлая цистерна","Спасательный автомобиль","Командный автомобиль","Дорожная мастерская","Эвакуатор","Катафалк","Спецфургон","Мусоровоз","Аварийный фургон","Ремонтный грузовик","Электрики","Водоканал","Илосос","Малая цистерна","Автоподъёмник","Пенное тушение","Промышленная цистерна","Частичная погрузка","Эвакуатор с краном","Тяжёлый эвакуатор","Техпомощь"};
inline int model(int type,int i){
    if(repairDepot(type))return 19+type-depotStart;
    auto &s=catalog[type];
    switch(s.branch){
        case Police:return s.role==Highway?2:i%3==2?3:i%3;
        case Prison:return 4;
        case Medicine:return s.role==Clinic?7+i%2:5+i%2;
        case Medic:return 5+i%2;
        case Fire:{
            constexpr int fleet[][8]={{24},{9,10,11},{11,10,25,9,12,13},{27,26,11,9},{9,11,10,25,26,27,12,13},{12,25,10,11}};
            return fleet[type==43?5:type-14][i];
        }
        case Rescue:return 12;
        case Road:return s.role==Workshop?14:type==47?31:type==45&&i==0?30:i%4==0?15:27+i%4;
        case Funeral:return 16+i%2;
        default:return 18;
    }
}
}
