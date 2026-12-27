        namespace ex=ca::metro;
        auto &x=engine->growth;auto &tr=x.transit;auto &l=engine->draftLine;auto w=engine->civicWorld();
        [cityKeys removeAllObjects];
        auto btn=[&](NSString *title,int tag,CGFloat left=12,CGFloat width=596,NSString *icon=@"chevron.right"){
            UIButton *b=[self button:title symbol:icon action:@selector(cityAction:) primary:NO];
            b.tag=tag;place(financeBody,b,left,y,width,43);return b;
        };
        auto full=[&](NSString *name,int tag){btn(name,tag);y+=47;};
        auto num=[&](NSString *name,long long n){row(name,[NSString stringWithFormat:@"%lld",n]);};
        auto link=[&](ca::life::Key key){
            int t=ex::project(w,key);
            NSString *title=t<0?[self addressName:key]:str(ex::list[t].name);
            [cityKeys addObject:@(key)];
            full([NSString stringWithFormat:@"%@   %@ №%llu",key==cityKey?@"✓":@"",title,(unsigned long long)(key%10000)],39999+int(cityKeys.count));
        };
        if(financeTab>=43){
#include "Management.inc"
        }else if(financeTab==32){
            row(str(ex::ranks[e.level-1]),[NSString stringWithFormat:@"Уровень %d / 15",e.level],YES);
            if(e.level<15){
                row(@"До следующего уровня",[NSString stringWithFormat:@"%d / %d жителей",p.activeCount,e.unlocks[e.level]]);
                if(!e.unlimited())rub(@"Награда",ex::bonus(e.level+1));else note(@"Песочница · все объекты доступны");
            }
            if(!sectionQuery.length||[@"Ландшафт Рельеф" localizedCaseInsensitiveContainsString:sectionQuery])full(@"Ландшафт · Рельеф",59);
            btn(sectionQuery.length?sectionQuery:@"Найти раздел",49,12,298,@"magnifyingglass");
            btn((@[@"Все разделы",@"Избранные",@"Недавние"])[sectionShelf],50,316,292);y+=47;
            NSArray *pages=@[@"Казна и экономика",@"Доходы и расходы",@"Налоги",@"Финансирование",@"Кредиты",@"Субсидии",@"Статистика бюджета",@"Операции",@"Слои экономики",@"Уведомления",@"Промышленность и торговля",@"Ресурсы",@"Добыча",@"Переработка",@"Производство",@"Склады",@"Логистика",@"Импорт",@"Экспорт",@"Запасы",@"История производства",@"ЖКХ и водоснабжение",@"Прокладка сетей",@"Коммунальные тарифы",@"Статистика ЖКХ",@"Диагностика ЖКХ",@"Объект ЖКХ",@"Службы, полиция и медицина",@"Вызовы · диспетчерский центр",@"Настройки служб",@"Пожарный риск и карты служб",@"Учреждение",@"Уровень развития",@"Каталог зданий",@"Образование",@"Потребности города",@"Rift",@"Связь, интернет и почта",@"Транспорт",@"Территории и деревья",@"Информационные карты",@"Статистика города",@"Жалобы",@"Отопление",@"Районы",@"Политики и законы",@"Расширенные налоги",@"Социальная поддержка",@"Население и рабочие места",@"Список жителей",@"Светофоры и организация движения",@"Мои города · сохранение, импорт, экспорт",@"Погода · прогноз, осадки, сезоны",@"Гражданская оборона · катастрофы, эвакуация, убежища",@"Зимние службы · уборка снега, лёд, затопления"];
            for(int j=0;j<int(pages.count);j++){
                if(sectionShelf==2&&j>=int(sectionRecent.count))break;
                // Keep city statistics at the top of the catalogue without reordering recents.
                int i=sectionShelf==2?sectionRecent[j].intValue:(j==0?41:j<=41?j-1:j);
                if(i<0||i>=int(pages.count)||i==26||i==31||i==32)continue;
                BOOL star=[sectionStars containsObject:@(i)];if(sectionShelf==1&&!star)continue;
                NSString *search=[pages[i] stringByAppendingString:i>=21&&i<=25?@" вода электричество канализация свет":i==41?@" статистика игровое время часы сессии производительность":i==28?@" дтп полиция скорая спасатели пожарные эвакуатор механик аварии мусор вызов патруль техника":i==27?@" похоронные службы кладбища скорая безопасность здравоохранение эвакуация пожарные статистика полиция":i==37?@" 3g 4g 5g сотовая связь оптика вышки провайдер":i==40?@" экология шум загрязнение почва уклон высота":i==1?@" парковки":@""];
                if(sectionQuery.length&&![search localizedCaseInsensitiveContainsString:sectionQuery])continue;
                btn(pages[i],1000+i,12,543);btn(nil,400+i,561,47,star?@"star.fill":@"star");y+=46;
            }
            for(int i=0;i<15;i++)row(str(ex::ranks[i]),[NSString stringWithFormat:@"%d чел.",e.unlocks[i]],i<e.level);
            if(e.level<15&&!e.unlimited()){
                note(@"Следующие открытия");
                for(auto &item:ex::directory(e))if(item.level==e.level+1)rub(str(item.name.c_str()),item.price);
            }
        }else if(financeTab==34){
            num(@"Учащиеся",x.enrolled);num(@"Не получили место",x.missed);num(@"Выпускники",x.graduates);
            int grades[7]={};for(auto &q:p.people)if(q.id)++grades[q.education];
            for(int j=0;j<7;j++)num(str(ca::life::school[j]),grades[j]);
            for(auto key:x.byGroup[ex::School]){
                int t=ex::project(w,key);if(t<0||!p.places.count(key))continue;
                row(str(ex::list[t].name),[NSString stringWithFormat:@"%d / %d · штат %zu",x.sites[key].students,ex::list[t].capacity,p.places.at(key).workers.size()]);
                rub(@"Содержание в месяц",e.quote(w.d.lots.at(key)).upkeep);
            }
            full(@"Каталог образования",1033);
        }else if(financeTab==35){
            auto &usage=engine->networks.stats;
            for(int i=0;i<3;i++)row((@[@"Электричество",@"Водоснабжение",@"Канализация"])[i],
                [NSString stringWithFormat:@"Дефицит · %d чел. · %d зданий",usage.people[i],usage.outages[i]]);
            full(@"Статистика ЖКХ",1024);
            note(@"Доля жителей без выраженного дефицита по каждой потребности. Оценка по состоянию на последний игровой час.");
            for(int i=0;i<28;i++){
                row(str(ex::needs[i]),x.demand[i]?[NSString stringWithFormat:@"%d%% · дефицит %d",100*x.served[i]/x.demand[i],x.demand[i]-x.served[i]]:@"Нет данных");
                UIProgressView *v=[[UIProgressView alloc] initWithProgressViewStyle:UIProgressViewStyleDefault];v.progressTintColor=mint();
                v.progress=float(x.served[i])/std::max(1,x.demand[i]);place(financeBody,v,14,y,590,4);y+=8;
            }
            full(@"Проблемные дома и обращения",1042);
        }else if(financeTab==36||financeTab==42){
            if(financeTab==42){
                if(x.sites.count(cityKey)&&w.d.lots.count(cityKey)&&p.places.count(cityKey)){
                    auto &v=x.sites.at(cityKey);
                    if(v.problem>=0){
                        note(str(ex::issues[v.problem]));
                        row(v.problem<8?@"Высокая важность":@"Нужна проверка",[NSString stringWithFormat:@"%d мин. · %d чел.",p.minute-v.since,p.places.at(cityKey).occupied]);
                        int layerFor[]={13,14,15,10,18,26,25,23,16,17,27,31,33,19,19,20,12,9,29,19,22,21};
                        full(@"Показать на карте",20000+layerFor[v.problem]);
                        note(v.problem<=3?@"Проверьте подключение, мощность и загрузку сетей.":v.problem==8?@"Проверьте связь улицы с провайдером или вышкой.":v.problem==10?@"Проверьте класс школы, количество мест и пеший путь.":@"Проверьте доступность объекта, работников и загрузку служб.");
                    }
                    row(@"Земля · индекс / шум",[NSString stringWithFormat:@"%d / %d",v.land,v.noise]);
                }
            }
#include "Rift.inc"
        }else if(financeTab==37){
            num(@"Подключено жителей",x.online);num(@"Трафик за час · усл. ед.",x.netUse);
            row(@"Абоненты 3G / 4G / 5G",[NSString stringWithFormat:@"%d / %d / %d",x.subscribers[0],x.subscribers[1],x.subscribers[2]]);
            num(@"Не обслужено подключений",x.missingInternet);
            full(x.autoTowers?@"✓ Автоматическое подключение вышек":@"Автоподключение вышек отключено",99);
            full(x.autoFiber?@"✓ Оптика под улицами":@"Автоматическая оптика отключена",30);
            slider(@"Связь · ₽ в сутки",500,x.tariff,0,80);
            note(@"Подключите оптикой провайдера, телеком-центр или международный узел. Нужны сотрудники и электричество. Для отдельных участков соедините две улицы оптикой.");
            btn(@"Провести оптику",5004,12,292);btn(@"Подземный режим",20039,310,298);y+=47;
            num(@"Вычислительные задания",x.operations);num(@"Отправления в пути",x.post.size());num(@"Доставлено",x.delivered);
            if(x.delivered)num(@"Среднее время · мин.",x.mailTime/x.delivered);
            for(auto &a:x.post)row([NSString stringWithFormat:@"№%u → №%u",a.sender,a.recipient],(@[@"Сбор",@"В отделение",@"Доставка"])[a.step]);
            for(int g:{ex::Radio,ex::Compute,ex::Post})for(auto key:x.byGroup[g]){
                int t=ex::project(w,key);if(t<0||!p.places.count(key))continue;
                auto &v=x.sites[key];row(str(ex::list[t].name),[NSString stringWithFormat:@"%d Мбит/с · %d%%",v.speed,x.effect(w,key)]);
                if(g==ex::Radio){
                    row(@"Подключение",str(ex::linkIssues[v.connectionIssue]));
                    if(ex::generationOf(t))row(@"Радиус / абоненты",[NSString stringWithFormat:@"%d м · %d из %d",ex::radius(t),v.load,ex::list[t].capacity]);
                }
                if(g==ex::Compute)num(@"Выполнено за час",v.load);
            }
        }else if(financeTab==38){
            auto &modesList=ex::modes;
            auto modeButton=btn(str(modesList[l.mode]),7,12,190);modeButton.accessibilityValue=[NSString stringWithFormat:@"%d",l.mode];
            btn(l.name.empty()?@"Название линии":str(l.name.c_str()),12,210,210);
            btn(@"Очистить",16,430,176);y+=47;
            slider(@"Машины",501,l.count,1,20);slider(@"Интервал · мин.",502,l.interval,3,180);slider(@"Билет · ₽",503,l.fare,0,180);
            btn((@[@"Круглосуточно",@"День",@"Ночь",@"Выходные",@"Будни"])[l.period],8,12,195);
            auto color=ex::colors[l.color];auto colorButton=btn(@"Цвет",9,215,160);
            colorButton.layer.borderWidth=4;colorButton.layer.cornerRadius=9;colorButton.layer.borderColor=[UIColor colorWithRed:color.x green:color.y blue:color.z alpha:1].CGColor;
            btn([NSString stringWithFormat:@"Мест · %d",l.capacity()],10,383,225);y+=47;
            note([NSString stringWithFormat:@"%@ · %.0f км/ч · коснитесь числа мест для смены модели",str(l.model()),l.speed()*3.6]);
            if(l.mode==2)slider(@"Заказ такси · базовый тариф, ₽",508,tr.cabFare,0,180);
            if(l.mode==0||l.mode==1){
                btn((@[@"Обычная улица",@"Полосы автобуса",@"Только автобусы",@"Совместные рельсы",@"Отдельные рельсы",@"ЖД обособленная",@"ЖД центральная",@"ЖД промышленная",@"ЖД портовая",@"ЖД спецзоны"])[tr.corridor],22,12,292);
                btn(@"Изменить улицу",5007,314,294);y+=47;
            }
            if(l.mode==1||l.mode==4)full(l.mode==1?(l.shared?@"Трамвай на дороге":@"Отдельное полотно"):(l.streetRail?@"ЖД на улице":l.shared?@"Эстакада":@"Наземные пути"),11);
            note(@"Сначала выберите базу, затем остановки по порядку. Нажатие на строку маршрута удаляет точку. Последний участок ведёт обратно в депо.");
            if(l.mode==5)note(@"Базой служит пристань. Для причала нужна глубина не менее 1,6 м.");
            if(l.mode==6)note(@"Для ангара и каждого терминала задайте ВПП и перрон. Нужна топливная база в 250 м от ангара.");
            for(int i=0;i<int(l.stops.size());i++)full([NSString stringWithFormat:@"%d · %@",i+1,[self addressName:l.stops[i]]],6000+i);
            if(!l.stops.empty()&&(l.mode==1||l.mode==3||l.mode==4))full(@"Задать изгиб следующего сегмента",5006);
            if(l.stops.size()>2)full(@"Поменять две последние остановки местами",21);
            if(l.stops.size()>2&&l.stops.size()<=25)full(@"Добавить обратный путь по остановкам",23);
            if(l.id)full(@"Скопировать в новую линию",24);
            for(int group=ex::Bus;group<=ex::Air;group++)for(auto key:x.byGroup[group]){
                int t=ex::project(w,key);if(t<0||!ex::matches(t,l.mode)||(!ex::depot(t)&&!ex::station(t)))continue;
                link(key);
            }
            if(l.mode==6&&cityKey&&ex::project(w,cityKey)>=ex::Hangar&&ex::project(w,cityKey)<=ex::FreightAir)full(@"Разметить ВПП для выбранного объекта",5005);
            btn(@"Проверить и построить",13,12,290);btn(@"Карта маршрутов",20021,311,297);y+=47;
            if(l.id){btn(l.enabled?@"Остановить":@"Включить",14,12,290);btn(@"Удалить",15,311,297);y+=47;}
            num(@"Линии",std::count_if(tr.lines.begin(),tr.lines.end(),[](auto &it){return !it.second.order;}));
            num(@"Транспорт на маршруте",tr.cars.size());num(@"Пассажиры в пути и на остановках",tr.riders.size());
            num(@"Выполнено заказов такси",tr.cabTrips);rub(@"Такси · билеты минус эксплуатация",tr.cabIncome-tr.cabCosts);
            btn(str(ex::modes[tr.chartMode]),25,12,290);
            btn([NSString stringWithFormat:@"Период · %d дн.",tr.span],26,311,297);y+=47;
            int peak=1,total=0;
            for(auto &d:tr.days)if(d.day>p.day()-tr.span){
                peak=std::max(peak,d.board[tr.chartMode]);total+=d.board[tr.chartMode];
            }
            num(@"Посадки за период",total);
            for(auto &d:tr.days)if(d.day>p.day()-tr.span){
                CGFloat width=590./tr.span,height=55.*d.board[tr.chartMode]/peak;
                if(height>0){UIView *bar=[UIView new];bar.backgroundColor=mint();
                    place(financeBody,bar,12+(tr.span-1+d.day-p.day())*width,y+55-height,width*.95,height);}
            }
            y+=64;
            for(auto &it:tr.lines){
                auto &v=it.second;if(v.order)continue;
                auto reason=tr.blocked(v,w);
                [cityKeys addObject:@((unsigned long long)v.id)];
                full([NSString stringWithFormat:@"%@ · %@",str(v.name.c_str()),reason?str(reason):@"Активна"],29999+int(cityKeys.count));
                row(str(v.model()),[NSString stringWithFormat:@"%.2f км · %d машин · %d мин.",v.length()*.001,v.count,v.interval]);
                row(@"Загрузка / переполнения",[NSString stringWithFormat:@"%.1f%% / %d",100.*v.passengersAtStops/std::max(1.,double(v.stopsVisited)*v.capacity()),v.missed]);
                row(@"Энергия и топливо",[NSString stringWithFormat:@"%.1f кВт·ч · %.1f л",v.power,v.litres]);
                if(l.id==v.id)for(auto &vehicle:tr.cars)if(vehicle.line==v.id){
                    row([NSString stringWithFormat:@"№%d · %@",vehicle.id,str(vehicle.phase(v))],
                        [NSString stringWithFormat:@"%.0f км/ч · %zu пасс. · %d ед.",vehicle.speed*3.6,vehicle.passengers.size(),vehicle.cargo]);
                }
                if(l.id==v.id)for(size_t j=1;j<v.stops.size();++j){
                    int eta=-1;
                    for(auto &car:tr.cars)if(car.line==v.id&&car.leg<int(j)){
                        float length=-car.distance;
                        for(int i=car.leg;i<int(j);i++)length+=v.legs[i].length();
                        int minutes=car.hold+int(ceil(2*length/v.speed()))+4*(int(j)-car.leg-1);
                        if(eta<0||eta>minutes)eta=minutes;
                    }
                    row([self addressName:v.stops[j]],[NSString stringWithFormat:@"Ждут %d · %@",tr.waiting[v.stops[j]],eta<0?@"Нет рейса":[NSString stringWithFormat:@"≈ %d мин.",eta]]);
                }
                rub(@"Результат рейсов",v.earned-v.expense);
                row(@"Рейсы / пассажиры / грузы",[NSString stringWithFormat:@"%d / %d / %d",v.trips,v.riders,v.freight]);
                if(v.riders)row(@"Ожидание / поездка / пересадки",[NSString stringWithFormat:@"%d / %d мин. / %d",v.wait/v.riders,v.minutes/v.riders,v.transfers]);
                rub(@"Билеты",v.earned);rub(@"Эксплуатация рейсов",v.expense);
            }
        }else if(financeTab==39){
            btn((@[@"По одному",@"Кисть",@"Вдоль улицы"])[x.land.brush],17,12,195);
            btn(@"Посадить",5001,215,183);btn(@"Убрать",5002,406,202);y+=46;
            slider(@"Радиус · м",504,x.land.radius,4,80);slider(@"Плотность · %",505,x.land.density,5,100);
            for(int i=0;i<19;++i){
                btn([NSString stringWithFormat:@"%@%@",i==x.land.kind?@"✓ ":@"",str(ex::species[i])],7000+i,12+(i%3)*200,194);if(i%3==2)y+=47;
            }
            y+=47;note(@"Производственные территории · выберите готовый объект. Нарисуйте контур касаниями. Стрелка отменяет последнюю точку.");
            for(auto &it:w.d.lots){
                int r=it.second.production.recipe;
                if((r>=0&&r<11)||ca::utility::solar(it.second.design.plant))link(it.first);
            }
            if(w.d.lots.count(cityKey)){
                if(x.land.areas.count(cityKey)){
                    auto &v=x.land.areas.at(cityKey);
                    row(@"Площадь / концентрация",[NSString stringWithFormat:@"%.2f га / %d%%",v.hectares,v.richness]);
                }
                btn(@"Граница",5003,12,288);btn(@"Удалить территорию",18,306,300);y+=47;
            }
        }else if(financeTab==40){
            note(@"Выберите высоту, уклон или пригодность, затем слой зданий. Ресурсы и загрязнение заменяют фон. «Обычный вид» выключает слои.");
            slider(@"Непрозрачность фона",506,x.transparency,15,100);
            full(layerQuery.length?layerQuery:@"Поиск слоя",93);
            full(@"Длительные остановки транспорта",95);
            int shown=0;
            for(int i=0;i<int(sizeof(ex::layers)/sizeof(*ex::layers));i++){
                if(i&&layerQuery.length&&![str(ex::layers[i]) localizedCaseInsensitiveContainsString:layerQuery])continue;
                btn(str(ex::layers[i]),20000+i,12+(shown%3)*200,195);if(++shown%3==0)y+=47;
            }
            y+=47;
        }else if(financeTab==41&&showPlayTime){
            full(@"Назад к статистике",96);
#include "TimePage.inc"
        }else if(financeTab==41){
            full(@"Игровое время",96);
            full(@"Производительность и журнал",98);
            btn((@[@"День",@"Неделя",@"Месяц",@"Год",@"Весь архив"])[cityPeriod],19,12,219);btn(str(ex::charts[cityChart]),8000+(cityChart+1)%26,239,369);y+=47;
            int span[]={1,7,30,365,100000};std::vector<double> points;
            std::vector<int> times;int duration=span[cityPeriod]*1440,priorMinute=-1;
            double prior=0;
            for(auto data:{&x.archive,&x.history})for(auto &h:*data){
                int age=p.minute-h.minute;
                if(age<0)continue;
                if(age>=duration){
                    if(age<2*duration&&h.minute>priorMinute){priorMinute=h.minute;prior=h.value[cityChart];}
                    continue;
                }
                while(!times.empty()&&times.back()>=h.minute){times.pop_back();points.pop_back();}
                times.push_back(h.minute);points.push_back(h.value[cityChart]);
            }
            NSArray *units=@[@"чел.",@"чел.",@"чел.",@"чел.",@"₽",@"₽",@"₽",@"%",@"₽",@"₽",@"ед.",@"ед.",@"ед.",@"ед.",@"ед.",@"вызовов",@"вызовов",@"чел.",@"ед.",@"шт.",@"ед.",@"операций",@"баллов",@"%",@"чел.",@"баллов"];
            row(str(ex::charts[cityChart]),units[cityChart]);
            if(!points.empty()){
                row(@"Ось X · игровые часы",[NSString stringWithFormat:@"%.1f — %.1f",times.front()/60.,times.back()/60.]);
                if(priorMinute>=0)row(@"К концу прошлого периода",[NSString stringWithFormat:@"%+.0f %@",points.back()-prior,units[cityChart]]);
            }
            if(points.size()>1){
                auto limits=std::minmax_element(points.begin(),points.end());double lo=*limits.first,hi=*limits.second;
                UIView *plot=[UIView new];plot.backgroundColor=[UIColor colorWithWhite:1 alpha:.065];place(financeBody,plot,12,y,596,90);y+=94;
                UIBezierPath *path=[UIBezierPath bezierPath];
                for(int i=0;i<int(points.size());i++){
                    CGPoint q=CGPointMake(4+588.*(times[i]-times.front())/(times.back()-times.front()),83-76*(points[i]-lo)/std::max(1.,hi-lo));
                    if(!i)[path moveToPoint:q];else [path addLineToPoint:q];
                }
                CAShapeLayer *stroke=[CAShapeLayer layer];stroke.path=path.CGPath;stroke.strokeColor=mint().CGColor;stroke.lineWidth=2;stroke.fillColor=UIColor.clearColor.CGColor;[plot.layer addSublayer:stroke];
                row(@"Минимум / максимум",[NSString stringWithFormat:@"%.0f / %.0f",lo,hi]);
            }else note(@"Для графика нужно два часовых замера.");
            for(int i=0;i<26;i++){btn(str(ex::charts[i]),8000+i,12+(i%3)*200,195);if(i%3==2)y+=47;}
            y+=47;
        }
