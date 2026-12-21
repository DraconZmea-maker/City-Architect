#pragma once
#include <map>
#include <set>
#include <deque>
#include <string>
namespace ca::money {
struct Policy {const char *name,*effect;int cost;};
constexpr Policy laws[]={
    {"Бесплатный транспорт","Нулевой билет на регулярных линиях",5},
    {"Льготный проезд","Билет вдвое дешевле для студентов и пенсионеров",2},
    {"Платная парковка","Семьи платят за используемую муниципальную стоянку",1},
    {"Ограничение грузовиков","Грузовые рейсы ограничены скоростью 30 км/ч",1},
    {"Ограничение скорости","Максимум 40 км/ч для общего потока",1},
    {"Приоритет транспорта","На 15% быстрее наземные рейсы автобусов и трамваев",3},
    {"Велосипедная доступность","Меньше потребность в личном авто при короткой поездке",2},
    {"Электромобили","Ежедневная компенсация владельцам электромобилей",3},
    {"Ограничение транзита","Внешние такси едут не быстрее 30 км/ч",1},
    {"Эвакуация с обочин","Проверка машин, стоящих в зоне запрета у узлов",2},
    {"Раздельный сбор","Жильё создаёт на 20% меньше смешанных отходов",2},
    {"Переработка","Сортировочные предприятия возвращают больше сырья",3},
    {"Контроль выбросов","На 40% меньше новых промышленных выбросов",3},
    {"Экологические зоны","На 30% меньше загрязнение грунта от производства",3},
    {"Ночная тишина","Вдвое меньше шума ночью",1},
    {"Чистая энергетика","Повышение доступной мощности солнца и ветра до 10%",4},
    {"Экономия воды","На 15% ниже спрос потребителей на воду",2},
    {"Энергосбережение","На 12% ниже расход электричества зданий",2},
    {"Защита лесов","Удаление посаженных деревьев запрещено",1},
    {"Озеленение","Деревья сильнее влияют на комфорт района",2},
    {"Бесплатное обучение","Семьям учащихся компенсируются расходы на обучение",2},
    {"Субсидии медицине","Поддержка семей больных жителей",3},
    {"Многодетные семьи","Выплата за трёх и более детей",2},
    {"Пенсии","Ежедневная выплата жителям от 65 лет",2},
    {"Пособие по безработице","Помощь трудоспособным жителям без работы",2},
    {"Малообеспеченные","Выплата семьям с низким доходом",2},
    {"Субсидия аренды","Возмещение четверти арендной платы",3},
    {"Школьное питание","Выплата семье за каждого школьника",2},
    {"Стипендии","Выплата за каждого взрослого учащегося",2},
    {"Льготные тарифы","Жители оплачивают 75% базового тарифа ЖКХ",3},
    {"Малый бизнес","Дотация компаниям до 10 рабочих мест",2},
    {"Поддержка промышленности","Дотация промышленным предприятиям",4},
    {"Сельское хозяйство","Поддержка ферм и теплиц",3},
    {"Поддержка ИТ","Субсидия вычислительным центрам",3},
    {"Налоговые каникулы","Нет налога с оборота предприятий",4},
    {"Субсидии рабочих мест","Дотация за каждого сотрудника",3},
    {"Минимальная зарплата","Нижний предел оплаты за час",2},
    {"Поддержка экспорта","Снижение издержек внешних заказов",3},
    {"Доступное строительство","Снижение стоимости жилья при стройке на 10%",4},
    {"Поддержка перевозчиков","Часть затрат на рейс покрывает внешний грант",3},
    {"Пожарные нормы","На 20% меньше риск возгорания",3},
    {"Сигнализация","Сокращение времени развёртывания",2},
    {"Пожарные проверки","Устранение части риска от износа",3},
    {"Защита промзон","Вдвое ниже риск на производстве",4},
    {"Оборудование пожарных","На 25% выше эффективность тушения",4},
    {"Экстренный приоритет","Продление зелёной фазы для срочных экипажей",3},
    {"Адаптивные светофоры","Дольше зелёный для длинной очереди",3},
    {"Зелёная волна","Сдвиг сигналов с запада на восток под поток 50 км/ч",4},
    {"Ограничение движения при ЧС","Снижение скорости в опасной зоне",2},
    {"Маршруты служб","Дополнительная скорость срочных выездов",3},
    {"Усиленная уборка снега","Дополнительные смены увеличивают объём уборки",4},
    {"Очистка тротуаров","В первую очередь обслуживать пешеходные улицы",2},
    {"Основные дороги зимой","Убирать магистрали до образования сугробов",3},
    {"Экономия реагентов","Вдвое меньше соли и слабее защита ото льда",1},
    {"Доплаты зимним службам","Повышенная оплата и производительность бригад",4},
    {"Готовность к катастрофам","Более ранняя мобилизация сил",4},
    {"Обязательные резервы","Увеличенный запас продовольствия в убежищах",3},
    {"Сейсмостойкость","Усиление зданий снижает повреждения",6},
    {"Дополнительное оповещение","Предупреждения даже без центра мониторинга",3},
    {"Поддержка пострадавших","Компенсации семьям из повреждённых домов",5}
};
constexpr int lawCount=sizeof(laws)/sizeof(*laws);
struct Borough {
    std::string name;
    int type=0,color=0,tax=100;
    uint64_t rules=0;
    std::set<int> cells;
    long long revenue=0;
};
struct Decision {int minute=0,area=0,rule=0;bool enabled=false;};
struct Council {
    int next=1;
    uint64_t rules=0;
    std::map<int,Borough> areas;
    std::map<int,int> owners;
    std::unordered_map<uint64_t,int> buildings;
    std::deque<Decision> decisions;
    bool advanced=false;
    int brackets[3]={5,10,15},extra[4]={0,0,0,0},relief[5]={};
    int benefits[6]={90,55,120,80,40,65}; // pension, unemployment, large family, poverty, student, wage
    int towFee=120,parkingFee=15,recipients=0,poor=0;
    long long support=0,policyCost=0,taxes[7]{};
    static int cell(V v){
        int x=int((v.x+2048)/32),z=int((v.z+2048)/32);
        return x<0||x>=128||z<0||z>=128?-1:x+128*z;
    }
    static V center(int i){return {float(i%128*32-2032),0,float(i/128*32-2032)};}
    int district(V v)const{auto it=owners.find(cell(v));return it==owners.end()?0:it->second;}
    int area(uint64_t k)const{auto it=buildings.find(k);return it==buildings.end()?0:it->second;}
    void index(const city::District &d){
        buildings.clear();if(areas.empty())return;
        for(auto &v:d.lots)if(int id=district(v.second.center))buildings[v.first]=id;
    }
    void paint(int id,int k){
        if(k<0||k>=16384||(id&&!areas.count(id)))return;
        if(owners.count(k)){areas.at(owners.at(k)).cells.erase(k);owners.erase(k);}
        if(id){owners[k]=id;areas.at(id).cells.insert(k);}
    }
    int create(){
        int k=next++;auto &d=areas[k];d.name="Район "+std::to_string(k);d.color=k%6;return k;
    }
    void merge(int src,int dst){
        if(!areas.count(src)||src==dst||(dst&&!areas.count(dst)))return;
        auto cells=areas.at(src).cells;for(int k:cells)paint(dst,k);
        if(dst)areas.at(dst).revenue+=areas.at(src).revenue;
        areas.erase(src);buildings.clear();
    }
    static uint64_t bit(int n){return uint64_t(1)<<(n-1);}
    bool on(int n,uint64_t key=0)const{
        if(rules&bit(n))return true;
        if(!key||areas.empty())return false;
        int i=area(key);return i&&areas.count(i)&&(areas.at(i).rules&bit(n));
    }
    bool toggle(int n,int id,int now){
        if(n<1||n>lawCount||(id&&!areas.count(id)))return false;
        if(id&&(n>=46||n<=6||n==9||n==10||n==19||n==40))return false;
        auto &mask=id?areas.at(id).rules:rules;
        if(id&&(rules&bit(n)))return false;
        if(!(mask&bit(n))&&(n==1||n==2)&&(mask&bit(3-n)))return false;
        mask^=bit(n);
        if(!id&&(mask&bit(n)))for(auto &entry:areas)entry.second.rules&=~bit(n);
        decisions.push_front({now,id,n,bool(mask&bit(n))});
        if(decisions.size()>256)decisions.pop_back();
        return true;
    }
    int multiplier(uint64_t k)const{int i=area(k);return areas.count(i)?areas.at(i).tax:100;}
    void credit(uint64_t k,long long n){int i=area(k);if(i&&areas.count(i))areas.at(i).revenue+=n;}
    long long cost(int population)const{
        long long amount=0;
        for(int n=1;n<=lawCount;n++){
            if(on(n))amount+=laws[n-1].cost*(1+population/100);
            for(auto &it:areas)if(it.second.rules&bit(n))amount+=laws[n-1].cost*(1+it.second.cells.size()/20);
        }
        return amount;
    }
    int fare(int full,bool eligible)const{return on(1)?0:on(2)&&eligible?full/2:full;}
};
}
