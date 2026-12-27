            auto &met=engine->climate;auto &sky=met.now;
            if(financeTab==52){
                row(str(ex::seasons[sky.season]),[NSString stringWithFormat:@"%@ · %.1f °C",str(ex::skies[sky.sky]),sky.temp],YES);
                row(@"Ветер / видимость",[NSString stringWithFormat:@"%.1f м/с · %.1f км",sky.windSpeed,sky.visibility]);
                row(@"Влажность / давление",[NSString stringWithFormat:@"%.0f%% · %.0f гПа",sky.humidity,sky.pressure]);
                row(@"Световой день / снег",[NSString stringWithFormat:@"%.1f ч · %.1f см",sky.daylight,met.snow]);
                if(sky.severe())note(@"Опасная погода. На дорогах увеличен тормозной путь.");
                if(x.transit.groundAir)note(@"Вылеты отложены из-за ветра или плохой видимости.");
                if(x.transit.groundSea)note(@"Выход судов из порта приостановлен.");
                btn(@"Гражданская оборона",1053,12,292);btn(@"Зимние службы",1054,310,298);y+=46;
                full(met.lockedSeason<0?@"Сезон · автоматически":[NSString stringWithFormat:@"Сезон · %@",str(ex::seasons[met.lockedSeason])],91);
                row(@"Климат",str(met.zones[met.profile]));
                full(met.lockedTemp==99?@"Температура · автоматически":[NSString stringWithFormat:@"Температура · %d °C",met.lockedTemp],92);
                {
                    full(met.changing?@"Сезоны включены":@"Сезоны отключены",65);
                    full(met.forceSky<0?@"Погода по прогнозу":[NSString stringWithFormat:@"Задано вручную · %@",str(ex::skies[met.forceSky])],66);
                }
                full(met.seasonDays?[NSString stringWithFormat:@"Продолжительность сезона · %d дней",met.seasonDays]:@"Сезоны по календарю",67);
                note(@"Почасовой прогноз · 24 часа");
                auto forecast=[&](int t){
                    auto v=met.forecast(t);
                    row([NSString stringWithFormat:@"%@ · %@",date(t),str(ex::skies[v.sky])],
                        [NSString stringWithFormat:@"%.0f °C · %.1f мм/ч · %.0f м/с",v.temp,v.rain*12,v.windSpeed],v.severe());
                };
                for(int h=1;h<=24;h++)forecast((p.minute/60+h)*60);
                note(@"Семь дней · прогноз на полдень");
                for(int i=1;i<=7;i++)forecast((p.day()+i)*1440+720);
                note(@"Графика погоды · интенсивность в процентах");
                NSArray *controls=@[@"Осадки",@"Облачность",@"Мокрый асфальт",@"Снежный покров",@"Туман",@"Освещение"];
                for(int i=0;i<6;i++)slider(controls[i],590+i,met.visuals[i],0,100);
            }else if(financeTab==53){
                auto &ev=met.event;
                if(met.live(w.now()))row(@"Активная угроза",str(ex::disasters[ev.type]),YES);
                if(met.warned>=0)row(str(ex::disasters[met.warned]),date(met.warningTime),YES);
                row(@"Эвакуация · укрылись / мест",[NSString stringWithFormat:@"%d / %d",met.protectedPeople,met.capacity]);
                num(@"Выгорело ячеек по 48 м",met.scar.size());
                num(@"Резерв · человеко-дни",int(met.stock));num(@"Зданий на восстановлении",met.damaged.size());
                rub(@"Запасы и выплаты",met.reliefCost);
                full(met.evacuation?@"Автоэвакуация включена":@"Возобновить эвакуацию",68);
                full((@[@"Катастрофы отключены",@"Редкие катастрофы",@"Обычная частота",@"Частые катастрофы",@"Экстремальная частота",@"Своя частота"])[met.frequency],69);
                if(met.frequency==5)slider(@"Вероятность в сутки, %",596,met.custom,1,100);
                slider(@"Максимальная сила",597,met.severity,1,3);
                full(@"Карта повреждений дорог",74);
                note(@"Быстрые уведомления");
                NSArray *alerts=@[@"ДТП и поломки",@"Пожары",@"Скорая помощь",@"Стихийные бедствия",@"Остальные службы"];
                for(int i=0;i<5;i++)full([NSString stringWithFormat:@"%@  %@",(met.notifications&(1<<i))?@"✓":@"○",alerts[i]],75+i);
                if(e.unlimited()&&!met.live(w.now())){
                    note(@"Песочница · событие в центре камеры. Наводнение начинается у реки. Цунами недоступно во внутренней долине.");
                    for(int i=0;i<ex::Tsunami;i++)full(str(ex::disasters[i]),80+i);
                }
                note(@"Журнал происшествий");
                for(auto &item:met.history){
                    row(str(ex::disasters[item.type]),date(item.start),YES);
                    note([NSString stringWithFormat:@"Сила %d · Здания %d · Дороги %d · Жители %d · Ущерб %lld ₽",item.severity,item.buildings,item.roads,item.residents,item.loss]);
                }
            }else{
                num(@"Участков со снегом или льдом",met.affected);num(@"Выполнено уборок",met.cleared);
                row(@"Свободно / всего машин",[NSString stringWithFormat:@"%d / %zu",met.freeTrucks,met.fleet.size()]);
                num(@"Реагенты на складе, кг",int(met.materials));num(@"Снег на площадках, м³",int(met.storage));rub(@"Расходы на выезды и материалы",met.winterCost);
                NSArray *maps=@[@"Убрать слой",@"Снег",@"Обледенение",@"Затопление",@"Повреждения"];
                for(int i=0;i<5;++i)full(maps[i],70+i);
                for(auto &it:met.fleet){
                    auto &v=it.second;auto &truck=v.truck;
                    NSArray *names=@[@"Малый отвал",@"Снегоуборщик",@"Тяжёлый отвал",@"Распределитель",@"Погрузчик",@"Снеговоз",@"Тротуарная машина"];
                    row(names[truck.model-32],str(ca::civic::stages[truck.stage]),YES);
                    note([NSString stringWithFormat:@"Топливо %.0f%% · Реагенты %.0f кг · Состояние %.0f%%",v.diesel,v.salt,truck.condition]);
                }
                note(@"Нажмите на участок, чтобы изменить приоритет уборки.");
                for(auto &it:met.streets){
                    auto &v=it.second;if(!v.priority&&v.depth<.25f&&v.ice<.08f)continue;
                    [cityKeys addObject:@(it.first)];
                    int index=int(cityKeys.count)-1;
                    btn([NSString stringWithFormat:@"%@ Улица №%llu · %.1f см · лёд %.0f%%",v.priority?@"★":@"☆",(unsigned long long)it.first,v.depth,v.ice*100],2000000+index,12,390);
                    btn(met.manualRoad==it.first?@"Снять заявку":@"Направить машину",3000000+index,408,200);y+=46;
                }
            }
