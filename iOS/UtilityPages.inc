        auto &u=engine->networks;auto &st=u.stats;
        auto button=[&](NSString *name,int tag,CGFloat x=12,CGFloat width=596){
            UIButton *v=[self button:name symbol:@"chevron.right" action:@selector(utilityAction:) primary:NO];
            v.tag=tag;place(financeBody,v,x,y,width,42);
        };
        auto toggle=[&](NSString *title,bool on,int tag){
            button([NSString stringWithFormat:@"%@   %@",on?@"✓":@"○",title],tag);y+=46;
        };
        auto flow=[](float a,float b){return [NSString stringWithFormat:@"%.2f / %.2f",a,b];};
        NSArray *media=@[@"Электричество",@"Водоснабжение",@"Канализация"];
        if(financeTab==21){
            note(@"После стройки проверьте путь в карточке здания. Подача и начисления обновляются каждые 15 игровых минут.");
            note(@"Старт · поставьте ВЭУ, скважину и очистные на одной улице. Реагенты привезут по дороге.");
            note(@"Крупные станции, морская ВЭУ и узел импорта требуют высоковольтную линию до подстанции. Малая солнечная станция и наземные ВЭУ питают улицы напрямую.");
            button(@"Линии и трубы",322,12,292);button(@"Тарифы и приоритеты",323,314,294);y+=46;
            button(@"Статистика",324,12,292);button(@"Слои и предупреждения",325,314,294);y+=46;
            button(@"Интернет и почта",337,12,292);button(@"Отопление",343,314,294);y+=46;
            row(@"Освещение · подано / спрос, кВт",flow(u.streetPower,u.streetDemand));
            auto manage=[&](NSString *title,int tag){auto b=[self button:title symbol:@"lightbulb" action:@selector(cityAction:) primary:NO];b.tag=tag;place(financeBody,b,12,y,596,42);y+=47;};
            manage((@[@"Свет · экономный",@"Свет · стандартный",@"Свет · усиленный",@"Свет · ночное снижение"])[u.lightPolicy],53);
            manage(@"Включить или выключить свет на улице",5013);
            for(int i=0;i<3;i++){toggle(media[i],u.catalogGroup==i,631+i);}
            int group=u.catalogGroup;
            NSArray *sections=group==0?@[@"Генерация",@"Трансформаторы",@"Накопители",@"Внешние подключения"]:
                group==1?@[@"Источники",@"Очистка",@"Насосы",@"Хранение"]:@[@"Выпуски",@"Очистка",@"Насосы",@"Хранение"];
            for(int part=0;part<4;++part){
                note(sections[part]);
                for(int i=0;i<ca::utility::Count;i++){
                namespace util=ca::utility;
                if(util::group(i)!=group)continue;
                int section=group==0?(util::station(i)?1:util::battery(i)?2:i==util::GridGate?3:0):
                    group==1?(i==util::Filter?1:i==util::Pump?2:i==util::Tank||i==util::Tower?3:0):
                    util::lift(i)?2:util::raw(i)?0:i==util::Basin?3:1;
                if(section!=part)continue;
                auto &def=ca::utility::catalog[i];
                button(str(def.title),400+i,12,298);
                NSString *v=[NSString stringWithFormat:@"%d %@ · %d ₽",def.cap,group==0?@"кВт":@"м³/ч",def.cost*e.factor()/100];
                place(financeBody,label(v,14,UIFontWeightBold,mint()),320,y,284,42);y+=46;
            }
            }
            note(@"Для солнечной фермы выделите площадь в меню «Территории». Внешний энергоузел ставится у края карты.");
            note(@"Энергия из отходов и коммунальные службы");
            for(int i=ca::civic::depotStart-1;i<ca::civic::depotEnd;i++){
                auto &c=ca::civic::catalog[i];
                button([NSString stringWithFormat:@"%@ · %d ₽",str(c.name),c.price*e.factor()/100],450+i);y+=46;
            }
            slider(@"Частота аварий · %",507,u.accidentRate,0,300);
        }else if(financeTab==22){
            note(@"При строительстве улиц 1–4 · оплата включена в смету. Замена сохраняет старые сети.");
            for(int i=0;i<3;i++)toggle(media[i],engine->editor.services&(1u<<i),610+i);
            toggle(@"Оптика вдоль улиц",engine->growth.autoFiber,650);
            toggle(@"Тепловые сети вдоль улиц",engine->growth.autoHeat,651);
            toggle(@"Автоматическое подключение вышек",engine->growth.autoTowers,652);
            button(@"Проверить электросеть",653);y+=47;
            button(@"Достроить выбранные сети на существующих улицах",654);y+=47;
            note(@"Вручную · соедините точки двумя касаниями. Окончание ЛЭП у границы открывает обмен.");
            button([NSString stringWithFormat:@"Уровень %d · кабель %d м, вода %d м, стоки %d м",1+u.depth,1+4*u.depth,2+4*u.depth,3+4*u.depth],603);y+=47;
            toggle(@"Автоматический выбор глубины",u.automaticDepth,630);
            toggle(@"Замена участка выбранной линией",u.replacement,604);
            toggle(@"Продолжать прокладку от конца линии",u.continuous,605);
            note(@"ВН соединяет мощные источники с подстанцией. Для домов используйте распределительные линии. Коснитесь здания для привязки.");
            for(int i=0;i<ca::utility::LineCount;i++){
                auto &v=ca::utility::lines[i];
                button([NSString stringWithFormat:@"%@ · %d %@ · %.1f ₽/м",CAString(v.name),v.cap,v.channel%3?@"м³/ч":@"кВт",(v.price+(v.depth>0?u.depth*2:0))*e.factor()/100.],500+i);y+=46;
            }
            button(@"Снести ручной участок",500+int(ca::utility::LineCount));y+=46;
            for(auto &a:u.net.arcs)if(a.run>=0&&a.run<int(u.runs.size())){
                auto &r=u.runs[a.run];row([NSString stringWithFormat:@"%@ · %.0f м · %.0f%%",CAString(ca::utility::lines[r.type].name),r.length(),r.condition],flow(a.use,a.cap));
            }
        }else if(financeTab==23){
            note(@"Финансирование служб · 100% соответствует обычному режиму");
            for(int i=0;i<3;i++)slider(media[i],8+i,e.fund[2+i],0,150);
            toggle(@"Импорт · 5 ₽/кВт·ч",u.buy,600);toggle(@"Экспорт · 1,25 ₽/кВт·ч",u.sell,601);
            toggle(@"Сначала обеспечить город",u.localFirst,602);
            slider(@"Предел импорта",40,u.importLimit,0,24000);slider(@"Предел экспорта",41,u.exportLimit,0,24000);
            NSArray *sectors=@[@"Жильё",@"Торговля",@"Промышленность",@"Офисы"];
            for(int t=0;t<4;t++){
                note([NSString stringWithFormat:@"%@ · ₽ за кВт·ч или м³",sectors[t]]);
                for(int c=0;c<3;c++)slider(media[c],50+t*3+c,u.tariffs[t][c],0,c?60:12);
            }
            note(@"Возмещение оплаты жителям и промышленности");
            for(int i=0;i<3;i++)slider(media[i],62+i,u.subsidy[i],0,80);
            note(@"Приоритет при дефиците · большее значение обслуживается раньше");
            NSArray *names=@[@"Критические объекты",@"Насосы воды",@"Канализация",@"Гос. объекты",@"Жильё",@"Магазины",@"Промышленность",@"Офисы",@"Медицина",@"Пожарные",@"Полиция",@"Транспорт"];
            for(int i=0;i<12;i++)slider(names[i],520+i,u.priority[i],0,10);
        }else if(financeTab==24){
            note(@"Последние 15 игровых минут · фактические показатели");
            row(@"Спрос / обеспечено, кВт",flow(st.demand[0],st.served[0]));
            row(@"Импорт / экспорт, кВт",flow(st.bought,st.sold));
            row(@"Номинал / доступно, кВт",flow(st.nominal,st.available));
            row(@"Генерация / потребление, кВт",flow(st.generation,st.served[0]));
            row(@"Запас / дефицит, кВт",flow(st.available-st.generation,st.demand[0]-st.served[0]));
            row(@"Импорт / экспорт, кВт·ч",flow(st.bought*.25f,st.sold*.25f));
            row(@"Забор / потребление воды, м³",flow(st.pumped*.25f,st.served[1]*.25f));
            row(@"Резерв / дефицит воды, м³",flow(st.stored,(st.demand[1]-st.served[1])*.25f));
            row(@"Качество питьевой воды",st.served[1]>0?[NSString stringWithFormat:@"%.1f%%",st.quality*100]:@"Нет подачи");
            row(@"Стоки / принято, м³",flow(st.demand[2]*.25f,st.served[2]*.25f));
            row(@"Очищено / сброшено без очистки, м³",flow(st.treated*.25f,st.dumped*.25f));
            row(@"Перелив / осадок, м³",flow(st.spill,st.sludge));
            for(int i=0;i<3;i++)row(media[i],[NSString stringWithFormat:@"Дефицит у %d объектов",st.outages[i]]);
            rub(@"Платежи и экспорт",st.income);rub(@"Сети, снабжение и льготы",st.cost);
#include "MeterPages.inc"
        }else if(financeTab==25){
            NSArray *layers=@[@"Обычный вид",@"Электроснабжение",@"Нагрузка электросети",@"Водоснабжение",@"Нагрузка водопровода",@"Канализация",@"Нагрузка канализации",@"Качество воды",@"Загрязнение воздуха",@"Загрязнение почвы",@"Загрязнение водоёмов",@"Подземные воды",@"Техническое состояние",@"Все сети",@"Оптоволокно",@"Метрополитен",@"Ж/д тоннели",@"Автотоннели"];
            note(@"Оптика · фиолетовая линия, метро · зелёная, тоннели · серые. Стрелки показывают поток, красные точки — свободные вводы.");
            for(int i=0;i<18;i++){button(layers[i],700+i,12+301*(i%2),294);if(i%2)y+=46;}
            note([NSString stringWithFormat:@"Предупреждения · %zu. Коснитесь строки для перехода к объекту",u.alerts.size()]);
            for(int i=0;i<std::min(80,int(u.alerts.size()));i++){
                if(!engine->district.lots.count(u.alerts[i]))continue;
                auto &site=engine->district.lots.at(u.alerts[i]);
                button([NSString stringWithFormat:@"%@ · %@",CAString(site.design.plant<0?ca::city::types[site.kind].title:ca::utility::catalog[site.design.plant].title),CAString(u.warning(site,p,e))],900+i);y+=46;
            }
        }else if(engine->district.lots.count(utilityKey)&&engine->district.lots.at(utilityKey).design.plant>=0){
            auto &site=engine->district.lots.at(utilityKey);int t=site.design.plant;
            auto &mtr=site.meter;auto &v=ca::utility::catalog[t];
            note(str(v.title));row(@"Состояние",str(u.warning(site,p,e)));
            row(!ca::utility::group(t)?@"Загрузка / номинал, кВт":@"Загрузка / номинал, м³/ч",flow(mtr.rate,v.cap));
            if(u.net.ports.count(utilityKey)){
                auto &port=u.net.ports.at(utilityKey);
                auto connected=[&](int i){return port.point[i]>=0&&!u.net.nodes[port.point[i]].arcs.empty();};
                row(@"Присоединения",[NSString stringWithFormat:@"⚡ %@  💧 %@  ◉ %@",connected(0)?@"✓":@"—",connected(1)?@"✓":@"—",connected(2)?@"✓":@"—"]);
                if(port.point[3]>=0)row(@"ЛЭП",u.net.nodes[port.point[3]].arcs.size()>size_t(t==8||t==9)?@"Подключена":@"Нет линии");
            }
            row(@"Персонал",[NSString stringWithFormat:@"%zu / %d",p.places.count(utilityKey)?p.places.at(utilityKey).workers.size():size_t(0),v.jobs]);
            row(@"Исправность",[NSString stringWithFormat:@"%.1f%%",mtr.wear]);
            rub(@"Содержание в месяц",e.quote(site).upkeep*mtr.funding/100);
            if(v.input>=0&&e.firms.count(utilityKey)){
                auto &stock=e.firms.at(utilityKey).goods;
                row(str(ca::trade::names[v.input]),[NSString stringWithFormat:@"%d ед. · в пути %d",stock.available(v.input),stock.incoming[v.input]]);
            }
            if(v.storage)row(ca::utility::battery(t)?@"Запас / ёмкость, кВт·ч":@"Запас / ёмкость, м³",flow(mtr.stored,v.storage));
            row(@"Электричество, кВт",flow(mtr.got[0],mtr.need[0]));row(@"Вода, м³/ч",flow(mtr.got[1],mtr.need[1]));
            toggle(@"В работе",mtr.enabled,800);
            slider(@"Финансирование",80,mtr.funding,0,150);slider(@"Предел загрузки",81,mtr.limit,0,100);
            button(@"Снести сооружение",801);y+=47;
        }else if(engine->district.lots.count(utilityKey)){
            auto &site=engine->district.lots.at(utilityKey);auto &m=site.meter;
            note(str(u.warning(site,p,e)));
            auto needs=site.demand();
            if(needs.power)row(@"Получено / требуется, кВт",flow(m.got[0],m.need[0]));
            if(needs.water){
                row(@"Вода, м³/ч",flow(m.got[1],m.need[1]));
                row(@"Качество, % / напор, м",flow(100*m.quality,m.pressure));
            }
            if(needs.sewer)row(@"Стоки, м³/ч",flow(m.got[2],m.need[2]));
            if(!needs.water&&!needs.sewer)note(@"Вода и канализация не требуются.");
            if(needs.power){button(@"Показать путь от источника электричества",640);y+=46;}
            if(needs.water){button(@"Показать путь от водозабора",641);y+=46;}
            if(needs.sewer){button(@"Показать путь до очистных или выпуска",642);y+=46;}
            rub(@"Оплачено за 15 мин.",m.bill[0]+m.bill[1]+m.bill[2]);
            auto &sites=engine->growth.sites;
            if(sites.count(utilityKey)){
                auto &v=sites.at(utilityKey);row(@"Связь / транспорт, %",flow(v.signal,v.reach));
                row(@"Почта",v.cover&(1<<ca::metro::Post)?@"В зоне обслуживания":@"Вне зоны");
                if(v.problem>=0)note(str(ca::metro::issues[v.problem]));
            }
            button(@"Статистика ЖКХ",324);y+=46;
        }else note(@"Коснитесь действующего коммунального объекта на карте.");
        if(financeTab==26&&engine->district.lots.count(utilityKey)){
            note(@"Проверить подключение · путь выделяется бирюзовым");
            for(int i=0;i<3;i++){button(media[i],640+i);y+=46;}
        }
