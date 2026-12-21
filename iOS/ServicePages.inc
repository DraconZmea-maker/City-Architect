        namespace cs=ca::civic;
        auto &s=engine->response;
        auto button=[&](NSString *text,int tag,CGFloat x=12,CGFloat width=596){
            UIButton *v=[self button:text symbol:@"chevron.right" action:@selector(serviceTap:) primary:NO];
            v.tag=tag;place(financeBody,v,x,y,width,42);
        };
        auto option=[&](NSString *text,int tag,bool enabled){
            button([NSString stringWithFormat:@"%@   %@",enabled?@"✓":@"○",text],tag);y+=46;
        };
        auto nrow=[&](NSString *name,long long value){row(name,[NSString stringWithFormat:@"%lld",value]);};
        if(financeTab==27){
            button(@"Журнал",128,12,190);button(@"Настройки",129,212,190);button(@"Слои карты",130,412,194);y+=46;
            auto hydrant=[self button:@"Гидрант у здания" symbol:@"drop.fill" action:@selector(cityAction:) primary:NO];
            hydrant.tag=5014;place(financeBody,hydrant,12,y,596,41);y+=46;
            slider(@"Плата за эвакуацию, ₽",570,e.council.towFee,0,500);
            int staff=0,busy=0,free=0,waiting=0;
            long long responseTime=0,outlay=0;int answered=0;
            for(auto &it:s.posts){staff+=it.second.staff;outlay+=it.second.cost;}
            for(auto &it:s.units){
                auto &u=it.second;
                if(u.stage!=cs::Idle)++busy;
                else if(s.posts.count(u.base)&&u.slot<s.posts.at(u.base).available&&u.condition>=15)++free;
            }
            for(auto &it:s.calls)waiting+=it.second.state==cs::Waiting||it.second.why!=0;
            for(auto &r:s.stats){responseTime+=r.response;answered+=r.arrivals;}
            row(@"Учреждения / персонал",[NSString stringWithFormat:@"%zu / %d",s.posts.size(),staff]);
            row(@"Машины · всего / занято / свободно",[NSString stringWithFormat:@"%zu / %d / %d",s.units.size(),busy,free]);
            row(@"Задания / задержаны",[NSString stringWithFormat:@"%zu / %d",s.calls.size(),waiting]);
            if(answered)nrow(@"Среднее реагирование, мин",responseTime/answered);
            rub(@"Содержание и резервы с запуска",outlay);
            int patients=0,bedCount=0,usedBeds=0,held=0,burial=0,dead=0,fire=0,wounded=0,ill=0,damaged=0,blocked=0;
            long long health=0;int poorStock=0;
            for(auto &q:p.people)if(q.id)health+=q.health;
            for(auto &entry:s.posts){
                auto &f=entry.second;auto &def=cs::catalog[f.type];
                if(def.role==cs::Hospital){
                    bedCount+=def.places;usedBeds+=f.used+f.reserved;
                    if(e.firms.count(entry.first)){
                        auto &stock=e.firms.at(entry.first).goods;
                        poorStock+=!stock.available(ca::trade::MedicineBox)||!stock.available(ca::trade::Bandages)||!stock.available(ca::trade::MedKit);
                    }
                }
                if(def.role==cs::Grave)burial+=def.places-f.used-f.reserved;
            }
            for(auto &r:s.stays){patients+=r.task==cs::Aid;held+=r.task==cs::Law;}
            for(auto &it:s.calls){
                auto &call=it.second;fire+=call.fire>0;dead+=call.type==cs::Death;
                wounded+=call.type==cs::Injury||(call.type==cs::Crash&&call.severity>=2);
                ill+=call.type==cs::Sickness;blocked+=call.vehicle!=0;
            }
            for(auto &it:s.land)damaged+=it.second.damage>0;
            if(p.activeCount)nrow(@"Среднее здоровье, %",health/p.activeCount);
            row(@"Больные / травмы / на лечении",[NSString stringWithFormat:@"%d / %d / %d",ill,wounded,patients]);
            row(@"Свободные койки / всего",[NSString stringWithFormat:@"%d / %d",bedCount-usedBeds,bedCount]);
            if(poorStock)nrow(@"Больниц без полного запаса",poorStock);
            row(@"Пожары / здания с повреждениями",[NSString stringWithFormat:@"%d / %d",fire,damaged]);
            int fireIdle=0,fireBusy=0,towIdle=0,towBusy=0,wet=0,stands=0,stored=0;
            auto cityWorld=engine->civicWorld();
            for(auto &it:s.units){
                auto &u=it.second;if(!s.posts.count(u.base))continue;
                auto &f=s.posts.at(u.base);auto role=cs::catalog[f.type].role;
                if(u.stage==cs::Idle&&(u.slot>=f.available||u.condition<15))continue;
                if(role==cs::Engine)++(u.stage==cs::Idle?fireIdle:fireBusy);
                if(cs::Dispatch::suitable(cs::Tow,role))++(u.stage==cs::Idle?towIdle:towBusy);
            }
            for(auto &it:s.posts)if(cs::Dispatch::suitable(cs::Tow,cs::catalog[it.second.type].role))stored+=it.second.used;
            for(auto &it:engine->district.lots)if(s.hydrant(cityWorld,it.first)){++stands;wet+=s.pressure(cityWorld,it.first);}
            row(@"Гидранты с напором / всего",[NSString stringWithFormat:@"%d / %d",wet,stands]);
            row(@"Пожарные · свободно / занято",[NSString stringWithFormat:@"%d / %d",fireIdle,fireBusy]);
            nrow(@"Потушено",s.extinguished);
            if(s.fireTrips)nrow(@"Среднее прибытие пожарных, мин",s.fireTravel/s.fireTrips);
            if(s.extinguished)nrow(@"Среднее тушение, мин",s.attackMinutes/s.extinguished);
            row(@"Эвакуаторы · свободно / занято",[NSString stringWithFormat:@"%d / %d",towIdle,towBusy]);
            nrow(@"Доставлено на стоянку",s.towed);nrow(@"Хранятся на стоянке",stored);
            if(s.towed)nrow(@"До разгрузки, мин",s.towMinutes/s.towed);
            row(@"Задержаны / дорожные ограничения",[NSString stringWithFormat:@"%d / %d",held,blocked]);
            row(@"Похоронные заявки / места",[NSString stringWithFormat:@"%d / %d",dead,burial]);
            note(@"Службы · коснитесь категории для выбора учреждения");
            for(int j=0;j<cs::Branches;j++){
                NSString *name=[NSString stringWithFormat:@"%@%@",j==serviceGroup?@"✓ ":@"",CAString(cs::names[j])];
                button(name,200+j,12+(j%3)*200,196);if(j%3==2)y+=46;
            }
            for(int i=0;i<cs::count;i++){
                auto &v=cs::catalog[i];if(v.branch!=serviceGroup)continue;
                button(str(v.name),300+i,12,310);
                place(financeBody,label([NSString stringWithFormat:@"%d ₽  ·  %d раб.  ·  %d авто",v.price*e.factor()/100,v.jobs,v.fleet],14,UIFontWeightMedium,mint()),332,y,273,42);y+=46;
            }
            note(@"Действующие учреждения · персонал / рабочие места");
            int idx=0;
            for(auto &it:s.posts){
                auto &f=it.second;auto &v=cs::catalog[f.type];
                if(v.branch==serviceGroup){
                    button([NSString stringWithFormat:@"%@ №%llu   ·   %d / %d   ·   %@",CAString(v.name),(unsigned long long)(it.first%10000),f.staff,v.jobs,f.available?@"Работает":@"Проверьте снабжение и штат"],500+idx);y+=46;
                }
                ++idx;
            }
            note(@"С начала игры · зарегистрировано / завершено / среднее прибытие");
            for(int j=0;j<cs::Types;j++){
                auto &r=s.stats[j];if(!r.posted)continue;
                row(str(cs::titles[j]),[NSString stringWithFormat:@"%d / %d / %@",r.posted,r.completed,r.arrivals?[NSString stringWithFormat:@"%lld мин",r.response/r.arrivals]:@"—"]);
            }
        }else if(financeTab==28){
            button(callType?str(cs::titles[callType-1]):@"Все типы",5,12,208);
            button(callState?str(cs::states[callState-1]):@"Все статусы",6,225,222);
            button(callLevel?[NSString stringWithFormat:@"Риск %d",callLevel]:@"Все уровни",7,452,155);y+=46;
            note(@"Касание открывает место на карте. Фильтры переключаются по кругу.");
            int shown=0;
            auto event=[&](const cs::Incident &c){
                if((callType&&c.type!=callType-1)||(callState&&c.state!=callState-1)||(callLevel&&c.severity!=callLevel)||shown>=100)return;
                ++shown;
                button([NSString stringWithFormat:@"№%u   %@ · %@ · риск %d",c.id,CAString(c.name()),CAString(cs::states[c.state]),c.severity],1000+c.id);y+=43;
                note([NSString stringWithFormat:@"%@ · %.0f, %.0f м · до прибытия %d мин · на месте %d из %d",date(c.time),c.pos.x,c.pos.z,(c.first<0?(c.end?c.end:p.minute):c.first)-c.time,c.arrived,c.responders]);
                if(c.fire>0){
                    note([NSString stringWithFormat:@"Интенсивность %.1f · %.0f м² · вода %.2f м³ · машин %d / %d",c.fire,c.area(),c.waterUsed,c.assigned[cs::Fight],c.need[cs::Fight]]);
                    if(c.assigned[cs::Fight]<3){button(@"Направить пожарный расчёт",-int(c.id));y+=46;}
                }
                if(c.live()&&c.fire<=0&&c.need[cs::Tow]>c.done[cs::Tow]+c.assigned[cs::Tow]){
                    button(@"Вызвать эвакуатор",-int(c.id));y+=46;
                }
                NSMutableArray *teams=[NSMutableArray array];
                NSArray *rolesLocal=@[@"Полиция",@"Медики",@"Пожарные",@"Спасатели",@"Эвакуатор",@"Мусоровоз",@"Бюро",@"Ремонт"];
                for(int j=0;j<cs::Tasks;j++)if(c.need[j])[teams addObject:rolesLocal[j]];
                note([NSString stringWithFormat:@"%@   %@",[teams componentsJoinedByString:@" · "],CAString(cs::reasons[c.why])]);
            };
            for(auto &it:s.calls)event(it.second);
            for(auto &c:s.journal)event(c);
            if(!shown)note(@"Нет событий по выбранным фильтрам");
        }else if(financeTab==29){
            option(@"Прибытие новых семей",1,p.arrivalsEnabled);
            slider(@"Скорость миграции · %",90,p.migration,0,500);
            NSArray *speeds=@[@"Отключена",@"Медленная",@"Обычная",@"Быстрая",@"Очень быстрая",@"Максимальная"];
            int rates[]={0,50,100,200,300,500};
            for(int i=0;i<6;i++){
                button([NSString stringWithFormat:@"%@ · %d%%",speeds[i],rates[i]],11+i,12+301*(i%2),294);if(i%2)y+=46;
            }
            nrow(@"Семей на своём авто",p.carArrivals);nrow(@"Семей на такси",p.taxiArrivals);
            slider(@"Случайные события",91,s.intensity,0,200);
            slider(@"Патрулирование",92,s.patrol,0,100);
            slider(@"Громкость сирен",93,s.volume,0,100);
            slider(@"Остальные звуки служб",94,s.sounds,0,100);
            option(@"Показывать спецтранспорт",2,s.visible);
            option(@"Огонь и дым",3,s.effects);
            option(@"Анимация служб",4,s.animations);
            note(@"Нулевая интенсивность сохраняет жизненный цикл, ремонт и сбор отходов.");
            button(@"Бюджет и финансирование служб",103);y+=46;
        }else if(financeTab==30){
            for(int i=0;i<16;i++){button(str(cs::maps[i]),400+i,12+301*(i%2),294);if(i%2)y+=46;}
            note(@"Покрытие учитывает направление полос, задержки в пути и работающие базы.");
        }else if(s.posts.count(postKey)&&engine->district.lots.count(postKey)){
            auto &post=s.posts.at(postKey);auto &v=cs::catalog[post.type];auto &b=engine->district.lots.at(postKey);
            option(str(v.name),8,b.meter.enabled);
            row(@"Персонал / штат",[NSString stringWithFormat:@"%d / %d",post.staff,v.jobs]);
            row(@"Эффективность / доступно машин",[NSString stringWithFormat:@"%.0f%% / %d из %d",post.efficiency*100,post.available,post.fleet]);
            if(v.places)row(@"Занято + бронь / вместимость",[NSString stringWithFormat:@"%d + %d / %d",post.used,post.reserved,v.places]);
            row(@"Питание / вода / канализация",[NSString stringWithFormat:@"%.0f%% · %.0f%% · %.0f%%",b.meter.ratio(0)*100,b.meter.ratio(1)*100,b.meter.ratio(2)*100]);
            rub(@"Содержание в месяц",e.quote(b).upkeep);
            if(!b.roadUID)note(@"Нет доступа к автомобильной дороге");
            if(b.meter.funding<50||e.fund[cs::budget(post.type)]<50)note(@"Недостаточное финансирование");
            if(v.branch<=cs::Rescue)row(@"Аварийный резерв",[NSString stringWithFormat:@"%.0f ч",post.battery]);
            if(v.branch==cs::Waste)row(@"Остатки обработки",[NSString stringWithFormat:@"%.1f кг",post.residue]);
            if(!post.staff)note(@"Нет доступных работников или отключено финансирование");
            if(post.used+post.reserved>=v.places&&v.places)note(@"Вместимость исчерпана");
            if(v.branch==cs::Medicine||v.branch==cs::Medic){
                auto &stock=e.firms.at(postKey).goods;
                for(int g:{ca::trade::MedicineBox,ca::trade::Bandages,ca::trade::MedKit})
                    row(str(ca::trade::names[g]),[NSString stringWithFormat:@"%d ед. · в пути %d",stock.available(g),stock.incoming[g]]);
            }
            slider(@"Финансирование",95,b.meter.funding,0,150);
            slider(@"Доля автопарка",96,post.limit*100/post.fleet,0,100);
            for(auto &it:s.units)if(it.second.base==postKey){
                auto &v1=it.second;
                row(str(cs::vehicles[v1.model]),[NSString stringWithFormat:@"%@ · №%u",CAString(cs::stages[v1.stage]),v1.call]);
            }
            button(@"Сотрудники",10,12,292);button(@"Снести",9,314,292);y+=46;
        }else note(@"Выберите работающее учреждение на карте или в каталоге служб.");
