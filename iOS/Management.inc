        auto &c=e.council;if(!c.areas.count(districtID))districtID=0;
        if(financeTab>=52){
#include "Weather.inc"
        }else if(financeTab==50){
            full(@"Выбрать светофор на карте",60);rub(@"Обслуживание светофоров",engine->climate.signalCost);
            auto &net=w.sim.net;
            if(net.junctionMap.count(signalKey)){
                auto &junction=net.nodes.at(net.junctionMap.at(signalKey));auto &q=junction.plan;
                row(@"Питание",!junction.signal?@"Отключён":junction.powered?@"Есть":@"Нет · проезд по приоритету",YES);
                row(@"Очередь / проехали",[NSString stringWithFormat:@"%d / %u",junction.waiting,junction.passed]);
                if(junction.passed)row(@"Среднее ожидание",[NSString stringWithFormat:@"%.1f сек.",junction.totalWait/junction.passed]);
                float t=junction.phaseTime(w.sim.time);
                if(junction.signal&&junction.powered)row(@"Текущая фаза",walkAspect(t)?@"Пешеходы":roadAspect(t,0)==2?@"Основная":roadAspect(t,1)==2?@"Поперечная":@"Смена фазы");
                btn(junction.signal?@"Снять":@"Установить",61,12,292);btn(@"Автоустановка",62,310,298);y+=46;
                if(junction.signal){
                    full((@[@"Автоматический",@"Фиксированный",@"Адаптивный",@"Ручные фазы",@"Ночной",@"Приоритет трамвая",@"Приоритет служб"])[q.mode],63);
                    full((@[@"Автомобильный",@"С секциями",@"Пешеходный",@"Трамвайный",@"Выделенная полоса",@"Временный"])[q.kind],64);
                    slider(@"Основная, сек.",580,q.green,4,90);slider(@"Поперечная, сек.",581,q.cross,4,90);
                    slider(@"Жёлтый, сек.",582,q.yellow,1,7);slider(@"Защитный, сек.",583,q.guard,1,8);
                    slider(@"Переход, сек.",584,q.walkTime,4,35);slider(@"Сдвиг фазы, сек.",585,q.offset,0,180);
                }
            }
            note(@"Синий · автоматический. Зелёный · установлен вручную.");
            for(auto [key,id]:net.junctionMap)if(net.nodes[id].signal){
                auto point=w.g.nodes[id].p;
                BOOL manual=w.g.signals.count(key)>0;
                NSString *title=[NSString stringWithFormat:@"%@  №%d · %.0f м, %.0f м · очередь %d",manual?@"🟢":@"🔵",id+1,point.x,point.z,net.nodes[id].waiting];
                [cityKeys addObject:@(key)];full(title,2000000+int(cityKeys.count)-1);
            }
        }else if(financeTab==43){
            row(@"Отопление · наружная температура",[NSString stringWithFormat:@"%d °C",x.temperature],YES);
            row(@"Мощность / нагрузка, кВт",[NSString stringWithFormat:@"%.0f / %.0f",x.heatOutput,x.heatDemand]);
            row(@"Подача / потери, кВт",[NSString stringWithFormat:@"%.0f / %.0f",x.heatUsed,x.heatLoss]);
            row(@"Дефицит / резерв, кВт",[NSString stringWithFormat:@"%.0f / %.0f",std::max(0.f,x.heatDemand-x.heatUsed),std::max(0.f,x.heatOutput-x.heatUsed-x.heatLoss)]);
            rub(@"Содержание источников за час",x.heatCost);
            note(@"Соедините котельную и тепловой пункт с улицами. Проверьте штат, топливо, питание и воду. Пересчёт каждый час.");
            full(x.autoHeat?@"✓ Автоматические теплопроводы":@"Включить автоматические теплопроводы",31);
            btn(@"Провести теплопровод",5009,12,292);btn(@"Карта тепла",20048,312,296);y+=47;
            if(!x.heatRuns.empty())full(@"Убрать последний теплопровод",32);
            slider(@"Тепло · ₽ за 24 кВт·ч",509,x.heatTariff,0,45);
            full(@"Каталог отопления",33);
            for(auto k:x.byGroup[ex::Heat]){
                int t=ex::project(w,k);if(t<0)continue;
                row(str(ex::list[t].name),[NSString stringWithFormat:@"%d кВт · %d%%",x.sites.at(k).load,x.effect(w,k)]);
            }
        }else if(financeTab==44){
            full(@"Создать район по контуру",5008);
            btn(@"Карта районов",20049,12,290);btn(@"Весь город",34,310,298);y+=47;
            for(auto &it:c.areas)full([NSString stringWithFormat:@"%@ %@",districtID==it.first?@"✓":@"",str(it.second.name.c_str())],-1000-it.first);
            if(districtID){
                auto &area=c.areas.at(districtID);
                int residents=0,jobs=0,crime=0,utility=0,transport=0,air=0,count=0;
                long long income=0;
                for(auto &item:p.places)if(c.area(item.first)==districtID){
                    auto &ad=item.second;residents+=ad.occupied;jobs+=ad.jobs;++count;
                    for(auto id:ad.families)if(id<e.budgets.size())income+=e.budgets[id].net;
                    if(engine->response.land.count(item.first))crime+=engine->response.land.at(item.first).crime;
                    if(x.sites.count(item.first)){auto &info=x.sites.at(item.first);transport+=info.reach;air+=info.air;}
                    utility+=int(w.d.lots.at(item.first).meter.reliability*100);
                }
                row(str(area.name.c_str()),[NSString stringWithFormat:@"%.2f га",area.cells.size()*.1024],YES);
                row(@"Население / места работы",[NSString stringWithFormat:@"%d / %d",residents,jobs]);
                rub(@"Доходы семей сегодня",income);rub(@"Налоговые поступления",area.revenue);
                num(@"Индекс преступности",crime);
                if(count){num(@"Обеспечение ЖКХ, %",utility/count);num(@"Транспортная доступность",transport/count);num(@"Загрязнение воздуха",air/count);}
                slider(@"Налоги района, %",510,area.tax,50,150);
                NSArray *types=@[@"Смешанный",@"Жилой",@"Коммерческий",@"Промышленный",@"Деловой",@"Сельский",@"Туристический",@"Исторический",@"Экологический"];
                btn(@"Переименовать",35,12,200);btn(types[area.type],36,218,191);btn(@"Сменить цвет",37,415,193);y+=47;
                btn(@"Кисть +",5010,12,190);btn(@"Кисть −",5011,212,190);btn(@"Разделить",5012,412,196);y+=47;
                full(@"Правила района",1045);
                if(c.areas.size()>1)full(@"Объединить с другим районом",38);
                full(@"Удалить границы района",39);
            }
        }else if(financeTab==45){
            full(districtID?[NSString stringWithFormat:@"Для района «%@» · выбрать весь город",str(c.areas.at(districtID).name.c_str())]:@"Весь город · выбрать район",districtID?34:1044);
            rub(@"Расходы на исполнение в сутки",c.cost(p.activeCount));
            for(int i=1;i<=ca::money::lawCount;i++){
                if(districtID&&(i<=6||i==9||i==10||i==19||i==40||i>=46))continue;
                auto &law=ca::money::laws[i-1];
                bool city=c.on(i),enabled=city||(districtID&&(c.areas.at(districtID).rules&c.bit(i)));
                UIButton *b=btn([NSString stringWithFormat:@"%@ %@ · %d ₽",enabled?@"✓":@"○",str(law.name),law.cost],100+i,12,596,@"doc.text");
                b.enabled=!(districtID&&city);y+=44;note(str(law.effect));
            }
            note(@"Ставка за 100 жителей или 20 клеток района плюс одна базовая ставка. Выплаты оплачиваются отдельно.");
            for(auto &r:c.decisions)row(str(ca::money::laws[r.rule-1].name),[NSString stringWithFormat:@"%@ %@",r.enabled?@"Принято":@"Отменено",date(r.minute)]);
        }else if(financeTab==46){
            full(c.advanced?@"Расширенный режим · перейти в простой":@"Простой режим · расширить налоги",40);
            if(c.advanced){
                note(@"Часовой доход до 75 ₽, от 75 до 119 ₽ и от 120 ₽. Льготы уменьшают ставку, применяется наибольшая.");
                NSArray *taxNames=@[@"Низкий доход, %",@"Средний доход, %",@"Высокий доход, %",@"Прибыль, %",@"Автомобиль, ₽/сутки",@"Покупки, %",@"Экосбор, ₽/место"];
                for(int i=0;i<7;i++){slider(taxNames[i],540+i,i<3?c.brackets[i]:c.extra[i-3],0,30);rub(@"Поступления с начала игры",c.taxes[i]);}
                NSArray *relief=@[@"Пенсионеры",@"Семьи с 3 детьми",@"Низкие доходы",@"Учащиеся",@"Предприятия"];
                for(int i=0;i<5;i++)slider([@"Льгота · " stringByAppendingString:relief[i]],550+i,c.relief[i],0,100);
            }
            full(@"Базовые ставки",1002);full(@"Районные коэффициенты",1044);
        }else if(financeTab==47){
            num(@"Семьи с выплатами",c.recipients);num(@"Семьи с низким доходом",c.poor);
            rub(@"Поддержка за последние сутки",c.support);
            note(@"Включите нужную программу в разделе законов. Расчёт в полночь, суммы в рублях.");
            NSArray *benefits=@[@"Пенсия",@"Безработица",@"Многодетные",@"Низкий доход",@"Стипендия",@"Минимум за час"];
            for(int i=0;i<6;i++)slider(benefits[i],560+i,c.benefits[i],0,350);
            full(@"Политики и законы",1045);full(@"Финансирование",1003);
        }else if(financeTab==48){
            row(@"Население",[NSString stringWithFormat:@"%d чел. · %d семей",p.activeCount,p.stats.families],YES);
            row(@"Прирост за день",[NSString stringWithFormat:@"%+d чел.",p.activeCount-p.baseline]);
            num(@"Безработица, %",p.stats.unemployment());
            num(@"Свободные квартиры с подъездом",p.stats.reachable);
            row(@"Заселение",str(p.migrationState));
            if(p.canceled)row(@"Последняя отмена",str(p.lastCancel));
            int bins[8]{},education[7]{},work[6]{},age=0;
            for(auto &v:p.people)if(v.id){
                ++bins[v.age<12?0:v.age<18?1:v.age<65?2:3];age+=v.age;bins[4]+=v.work!=0;
                bins[5]+=v.eligible()&&!v.work&&!v.schoolKey;bins[6]+=v.schoolKey!=0;bins[7]+=v.care!=0;
                if(v.education<=6)++education[v.education];
                if(v.work&&w.d.lots.count(v.work))++work[ca::city::market(w.d.lots.at(v.work).use)];
            }
            NSArray *names=@[@"Дети",@"Подростки",@"Взрослые",@"Пенсионеры",@"Работают",@"Без работы",@"Учащиеся",@"На лечении"];
            note(@"Доля всех жителей, от 0 до 100%. Нажмите на группу для просмотра списка.");
            for(int i=0;i<8;i++){
                CGFloat frac=CGFloat(bins[i])/std::max(1,p.activeCount);
                btn(names[i],200+i,12,153);UIView *bar=[UIView new];bar.backgroundColor=i<4?mint():UIColor.systemTealColor;
                bar.layer.cornerRadius=4;place(financeBody,bar,173,y+13,287*frac,17);
                place(financeBody,label([NSString stringWithFormat:@"%d · %.1f%%",bins[i],100*frac],14,UIFontWeightBold,cloud()),472,y,134,42);y+=45;
            }
            num(@"Средний возраст",age/std::max(1,p.activeCount));num(@"Удовлетворённость, %",p.stats.happy);num(@"Свободное жильё",p.stats.homes);
            num(@"Родилось",p.births);num(@"Умерло",p.deaths);num(@"Естественный прирост",p.births-p.deaths);
            num(@"Прибыло",p.arrived);num(@"Уехало",p.departed);num(@"Семьи в пути",p.pending.size());num(@"Вакансии",p.stats.vacancies);
            for(int i=0;i<7;i++)num(str(ca::life::school[i]),education[i]);
            for(int i=0;i<6;i++)num((@[@"Малоэтажное жильё",@"Квартиры",@"Высотки",@"Торговля",@"Промышленность",@"Офисы"])[i],work[i]);
            rub(@"Средний заработок",e.stats.pay);rub(@"Накопления жителей",e.stats.savings);
            full(@"Поиск жителей",208);full(@"История населения",41);full(@"Спрос и миграция",42);
        }else if(financeTab==49){
            btn(personQuery.length?personQuery:@"Имя жителя",43,12,298);btn(@"Следующий уровень образования",44,320,288);y+=47;
            btn(@"Удовлетворённость",45,12,298);btn(@"Фильтр по району",46,320,288);y+=47;
            note([NSString stringWithFormat:@"Образование · %@   Счастье от %d%%   Район · %@",educationFilter?str(ca::life::school[educationFilter-1]):@"любое",happyFilter,filterDistrict&&districtID?str(c.areas.at(districtID).name.c_str()):@"все"]);
            int count=0;
            for(auto &v:p.people)if(v.id){
                bool ok[]={v.age<12,v.age>=12&&v.age<18,v.age>=18&&v.age<65,v.age>=65,v.work!=0,v.eligible()&&!v.work&&!v.schoolKey,v.schoolKey!=0,v.care!=0,true};
                if(!ok[personGroup]||(educationFilter&&v.education!=educationFilter-1)||v.happy<happyFilter||
                    (filterDistrict&&districtID&&c.area(v.home)!=districtID))continue;
                NSString *name=str(v.name().c_str());if(personQuery.length&&![name localizedCaseInsensitiveContainsString:personQuery])continue;
                if(count>=rosterOffset&&count<rosterOffset+20)full([NSString stringWithFormat:@"%@ · %d лет · %d%%",name,v.age,v.happy],1000000+v.id);
                ++count;
            }
            if(rosterOffset)full(@"Предыдущие",47);if(count>rosterOffset+20)full(@"Следующие",48);num(@"Найдено",count);
        }
