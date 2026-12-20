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
            note(@"Старт · поставьте ВЭУ, скважину и очистные на одной улице. Реагенты привезут по дороге.");
            note(@"ТЭС, АЭС и ГЭС требуют ЛЭП и подстанцию. Ветер, солнце и биомасса питают улицы напрямую.");
            button(@"Линии и трубы",322,12,292);button(@"Тарифы и приоритеты",323,314,294);y+=46;
            button(@"Статистика",324,12,292);button(@"Слои и предупреждения",325,314,294);y+=46;
            for(int i=0;i<ca::utility::Count;i++){
                if(i==0||i==8||i==10||i==17)note(i==0?@"Электростанции":i==8?@"Подстанции":i==10?@"Водоснабжение":@"Канализация и очистка");
                auto &def=ca::utility::catalog[i];
                button(str(def.title),400+i,12,298);
                NSString *v=[NSString stringWithFormat:@"%d %@ · %d ₽",def.cap,i<10?@"кВт":@"м³/ч",def.cost*e.factor()/100];
                place(financeBody,label(v,14,UIFontWeightBold,mint()),320,y,284,42);y+=46;
            }
        }else if(financeTab==22){
            note(@"При строительстве улиц 1–4 · оплата включена в смету. Замена сохраняет старые сети.");
            for(int i=0;i<3;i++)toggle(media[i],engine->editor.services&(1u<<i),610+i);
            note(@"Вручную · соедините точки двумя касаниями. Окончание ЛЭП у границы открывает обмен.");
            button([NSString stringWithFormat:@"Уровень %d · кабель %d м, вода %d м, стоки %d м",1+u.depth,1+4*u.depth,2+4*u.depth,3+4*u.depth],603);y+=47;
            for(int i=0;i<7;i++){
                auto &v=ca::utility::lines[i];
                button([NSString stringWithFormat:@"%@ · %d %@ · %.1f ₽/м",CAString(v.name),v.cap,v.channel%3?@"м³/ч":@"кВт",(v.price+(v.depth>0?u.depth*2:0))*e.factor()/100.],500+i);y+=46;
            }
            button(@"Снести ручной участок",507);y+=46;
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
            NSArray *names=@[@"Критические объекты",@"Насосы воды",@"Канализация",@"Гос. объекты",@"Жильё",@"Магазины",@"Промышленность",@"Офисы"];
            for(int i=0;i<8;i++)slider(names[i],70+i,u.priority[i],0,10);
        }else if(financeTab==24){
            note(@"Последние 15 игровых минут · фактические показатели");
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
            for(int j=0;j<3;j++){
                note([NSString stringWithFormat:@"%@ · потребление за 7 суток или с начала игры",media[j]]);
                UIView *view=[UIView new];view.backgroundColor=[UIColor colorWithWhite:1 alpha:.06];place(financeBody,view,12,y,592,66);
                UIBezierPath *path=[UIBezierPath bezierPath];float peak=.01f;
                for(auto &r:u.history)peak=std::max(peak,r.served[j]);
                int n=0;for(auto &r:u.history){
                    CGPoint pt=CGPointMake(590.*n/std::max(1,int(u.history.size())-1),63-60*r.served[j]/peak);
                    if(n++)[path addLineToPoint:pt];else [path moveToPoint:pt];
                }
                CAShapeLayer *stroke=[CAShapeLayer layer];stroke.path=path.CGPath;stroke.strokeColor=mint().CGColor;stroke.lineWidth=2;stroke.fillColor=UIColor.clearColor.CGColor;
                [view.layer addSublayer:stroke];y+=73;
            }
        }else if(financeTab==25){
            NSArray *layers=@[@"Обычный вид",@"Электроснабжение",@"Нагрузка электросети",@"Водоснабжение",@"Нагрузка водопровода",@"Канализация",@"Нагрузка канализации",@"Качество воды",@"Загрязнение воздуха",@"Загрязнение почвы",@"Загрязнение водоёмов",@"Подземные воды",@"Техническое состояние",@"Все сети"];
            for(int i=0;i<14;i++){button(layers[i],700+i,12+301*(i%2),294);if(i%2)y+=46;}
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
            row(t<10?@"Загрузка / номинал, кВт":@"Загрузка / номинал, м³/ч",flow(mtr.rate,v.cap));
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
            if(v.storage)row(@"Запас / ёмкость, м³",flow(mtr.stored,v.storage));
            row(@"Электричество, кВт",flow(mtr.got[0],mtr.need[0]));row(@"Вода, м³/ч",flow(mtr.got[1],mtr.need[1]));
            toggle(@"В работе",mtr.enabled,800);
            slider(@"Финансирование",80,mtr.funding,0,150);slider(@"Предел загрузки",81,mtr.limit,0,100);
            button(@"Снести сооружение",801);y+=47;
        }else note(@"Коснитесь действующего коммунального объекта на карте.");
