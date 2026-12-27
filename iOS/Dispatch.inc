            auto w=engine->civicWorld();
            auto tab=[&](NSString *name,int tag,CGFloat left,CGFloat width,bool active){
                UIButton *b=[self button:name symbol:nil action:@selector(controlDispatch:) primary:active];
                b.tag=tag;place(financeBody,b,left,y,width,41);
            };
            auto act=[&](NSString *name,int tag){tab(name,tag,12,596,false);y+=46;};
            NSArray *services=@[@"Все",@"Скорая",@"Полиция",@"Спасатели",@"Пожарные",@"Мусор"];
            for(int i=0;i<6;i++)tab(services[i],i,10+i*101,98,dispatchTab==i);y+=46;
            int active=0,fresh=0,held=0,high=0,free=0,total=0,closed=0;
            long long minutes=0;int answered=0;
            for(auto &pair:s.calls){
                auto &c=pair.second;if(!c.belongs(dispatchTab))continue;
                ++active;fresh+=p.minute==c.time;held+=c.state==cs::Waiting;high+=c.priority()==5;
            }
            for(auto &c:s.journal)if(c.belongs(dispatchTab)&&c.state==cs::Closed){
                ++closed;if(c.first>=0){minutes+=c.first-c.time;++answered;}
            }
            auto available=[&](const cs::Unit &u){
                return u.stage==cs::Idle&&s.posts.count(u.base)&&u.slot<s.posts.at(u.base).available&&u.condition>=15;
            };
            for(auto &pair:s.units)if(!dispatchTab||s.group(s.duty(pair.second))==dispatchTab){++total;free+=available(pair.second);}
            row([NSString stringWithFormat:@"Активно %d   Новых %d   Критических %d",active,fresh,high],[NSString stringWithFormat:@"Ожидают %d   В работе %d",held,active-held],YES);
            row([NSString stringWithFormat:@"Готово машин %d из %d",free,total],[NSString stringWithFormat:@"Завершено %d · %@",closed,answered?[NSString stringWithFormat:@"%lld мин",minutes/answered]:@"—"]);
            NSArray *titles=@[@"Вызовы",@"Техника",@"История",@"Карта"];
            for(int j=0;j<4;j++)tab(titles[j],10+j,12+150*j,146,dispatchView==j);y+=46;
            if(dispatchTab==2){
                NSArray *modes=@[@"Все",@"ДТП",@"Патрули",@"Эвакуаторы",@"Механики"];
                for(int j=0;j<5;j++)tab(modes[j],30+j,12+j*120,116,policeMode==j);y+=46;
                row(@"Ремонты на месте / эвакуации",[NSString stringWithFormat:@"%d / %d",s.repaired,s.towed]);
            }
            tab(dispatchQuery.length?dispatchQuery:@"Поиск",20,12,198,false);
            tab(s.automatic?@"Автовызов включён":@"Только вручную",21,215,201,s.automatic);
            tab(@"Сброс фильтров",22,421,187,false);y+=46;
            auto hit=[&](NSString *value){return !dispatchQuery.length||[value localizedCaseInsensitiveContainsString:dispatchQuery];};
            int count=0;
            if(dispatchView==1){
                if(dispatchTarget&&s.calls.count(dispatchTarget))act([NSString stringWithFormat:@"Выбор экипажа для №%u · сбросить",dispatchTarget],23);
                for(auto &it:s.units){
                    auto &u=it.second;int job=s.duty(u);
                    if(!s.posts.count(u.base)||job<0||(dispatchTab&&s.group(job)!=dispatchTab))continue;
                    if(dispatchTab==2&&((policeMode==2&&job!=cs::Law)||(policeMode==3&&job!=cs::Tow)||(policeMode==4&&u.model!=31)))continue;
                    auto &post=s.posts.at(u.base);auto *a=w.agent(u.agent);
                    NSString *title=[NSString stringWithFormat:@"№%u · %@ · %@",u.id,str(cs::vehicles[u.model]),str(cs::catalog[post.type].name)];
                    if(!hit(title))continue;
                    if(count++<dispatchOffset||count>dispatchOffset+12)continue;
                    row(title,available(u)?@"Свободна":u.stage==cs::Idle?@"Не готова":str(cs::stages[u.stage]),YES);
                    note([NSString stringWithFormat:@"Состояние %.0f%% · персонал базы %d · вызов №%u · %@",u.condition,post.staff,u.call,a&&a->urgent?@"Срочный проезд":@"Обычный режим"]);
                    if(job==cs::Fight)note([NSString stringWithFormat:@"Запас воды %.2f м³",u.water]);
                    if(a){
                        float dist=s.remaining(*a,w.sim.net);
                        note([NSString stringWithFormat:@"%.0f, %.0f → %.0f, %.0f   ·   %.0f м   ·   ≈ %.0f мин   ·   %@",a->p.x,a->p.z,a->pullOff.x,a->pullOff.z,dist,2*dist/std::max(2.f,a->speed),str(w.sim.status(*a))]);
                        act([NSString stringWithFormat:@"Маршрут и камера · пересчётов %u",a->searches],3000000+u.id);
                    }
                    if(dispatchTarget&&(available(u)||s.canRelease(u)))act(@"Назначить на выбранный вызов",4000000+u.id);
                    if(s.canRelease(u))act(@"Вернуть на базу",5000000+u.id);
                    if(available(u)&&job==cs::Law)act(@"Отправить в патруль",6000000+u.id);
                }
            }else{
                button(callType?str(cs::titles[callType-1]):@"Тип",5,12,195);
                button(callState?str(cs::states[callState-1]):@"Статус",6,212,196);
                button(callLevel?str(cs::priorityNames[callLevel-1]):@"Приоритет",7,413,195);y+=46;
                tab((@[@"Любое время",@"За час",@"За сутки"])[dispatchAge],24,12,292,false);
                tab(dispatchDistrict?@"Только выбранный район":@"Все районы",25,310,298,dispatchDistrict);y+=46;
                auto card=[&](const cs::Incident &c){
                    if(!c.belongs(dispatchTab)||(callType&&c.type!=callType-1)||(callState&&c.state!=callState-1)||(callLevel&&c.priority()!=callLevel))return;
                    if(dispatchAge&&p.minute-c.time>(dispatchAge==1?60:1440))return;
                    if(dispatchTab==2&&((policeMode==1&&c.type!=cs::Crash)||(policeMode==2&&c.type!=cs::Beat)||(policeMode==3&&!c.need[cs::Tow])||(policeMode==4&&c.type!=cs::Breakdown)))return;
                    int area=e.council.district(c.pos);if(dispatchDistrict&&area!=districtID)return;
                    NSString *district=area?str(e.council.areas.at(area).name.c_str()):@"Вне районов";
                    NSString *placeName=c.site&&p.places.count(c.site)?[self addressName:c.site]:[NSString stringWithFormat:@"%.0f, %.0f м",c.pos.x,c.pos.z];
                    NSString *name=[NSString stringWithFormat:@"№%u · %@ · %@",c.id,str(c.name()),district];
                    NSMutableString *list=[NSMutableString string];int eta=-1;
                    for(auto idn:c.crews){
                        [list appendFormat:@" №%u",idn];
                        if(!s.units.count(idn))continue;
                        auto &u=s.units.at(idn);[list appendFormat:@" %@",str(cs::vehicles[u.model])];
                        if(u.call==c.id&&u.stage==cs::Outbound)if(auto *a=w.agent(u.agent)){
                            if(a->wait>=30)[list appendFormat:@" · %@, %.0f с · можно выбрать подкрепление",str(w.sim.status(*a)),a->wait];
                            int t=ceilf(2*s.remaining(*a,w.sim.net)/std::max(2.f,a->speed));
                            eta=eta<0?t:std::min(t,eta);
                        }
                    }
                    if(!hit([NSString stringWithFormat:@"%@ %@ %@",name,placeName,list]))return;
                    if(count++<dispatchOffset||count>dispatchOffset+12)return;
                    row(name,[NSString stringWithFormat:@"%@ · %@",str(cs::priorityNames[c.priority()-1]),str(cs::states[c.state])],YES);
                    note([NSString stringWithFormat:@"%@ · %@ · %d мин · пострадало %d",date(c.time),placeName,(c.live()?p.minute:c.end)-c.time,c.injured]);
                    NSMutableArray *teams=[NSMutableArray array];
                    for(int j=0;j<cs::Tasks;j++)if(c.need[j])[teams addObject:str(cs::tasks[j])];
                    note([NSString stringWithFormat:@"%@%@ · %@",[teams componentsJoinedByString:@" / "],list,eta>=0?[NSString stringWithFormat:@"≈ %d мин",eta]:str(cs::reasons[c.why])]);
                    if(c.type==cs::Breakdown)note(str(cs::faults[c.fault]));
                    if(c.fire>0)note([NSString stringWithFormat:@"Огонь %.1f · вода %.2f м³ · расчётов %d / %d · ущерб %d%%",c.fire,c.waterUsed,c.assigned[cs::Fight],c.need[cs::Fight],s.land.count(c.site)?s.land.at(c.site).damage:0]);
                    button(@"На карте",1000+c.id,12,155);
                    if(c.live()){
                        tab(@"Назначить",1000000+c.id,172,140,false);
                        tab(@"Подкрепление",2000000+c.id,317,161,false);
                        tab(@"Приоритет",7000000+c.id,483,125,false);
                    }
                    y+=50;
                };
                if(dispatchView==2){for(auto &entry:s.journal)card(entry);}
                else for(auto it=s.calls.rbegin();it!=s.calls.rend();++it)card(it->second);
            }
            if(!count)note(@"Нет записей по заданным условиям.");
            if(dispatchOffset)act(@"Назад",26);
            if(count>dispatchOffset+12)act(@"Ещё",27);
            slider(@"Реакция на пробки, %",97,int(w.sim.net.sensitivity*100),0,300);
            slider(@"Пересчёт, сек.",98,int(w.sim.recheckSeconds),4,60);
