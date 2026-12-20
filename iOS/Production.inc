        auto &mkt=engine->industry;auto &stats=mkt.totals;
        auto num=[](long long n){return [NSString stringWithFormat:@"%lld",n];};
        auto &district=engine->district;
        if(financeTab==10){
            note(@"Соедините улицу с западным въездом у стартовой равнины. Ворота ставьте к улице.");
            note(@"Подключите сети в разделе «ЖКХ». Нужны также работники, сырьё и деньги.");
            row(@"Добыто / выпущено всего",[NSString stringWithFormat:@"%d / %d",stats.mined,stats.madeCount]);
            row(@"Покупки, единиц",num(stats.consumed));
            rub(@"Баланс товаров без перевозки",stats.revenue-stats.spent);
            NSArray *layers=@[@"Обычная карта",@"Ресурсы",@"Выпуск",@"Запасы",@"Заполнение складов",@"Грузовики",@"Маршруты",@"Обеспеченность",@"Импорт и экспорт",@"Свободные места"];
            for(int j=0;j<10;j++){action(layers[j],60+j,12+305*(j%2),296);if(j%2)y+=47;}
        }else if(financeTab==11){
            note(@"Запасы в центре экрана. Выберите ресурс, чтобы увидеть его на карте.");
            for(int i=0;i<8;i++){
                auto dep=mkt.resources.sample(engine->surface,engine->camera.focus(engine->surface),i,p.day());
                action(str(ca::trade::minerals[i]),80+i,12,204);
                place(financeBody,label([NSString stringWithFormat:@"%d ед. · до %d за цикл · %d ₽/ед.",dep.remaining,dep.rate(),dep.cost()],14,UIFontWeightMedium,cloud()),236,y,375,40);y+=46;
            }
        }else if(financeTab>=12&&financeTab<=15){
            note(@"Проекты доступны в «Зданиях». Число справа — действующие площадки и общий выпуск.");
            for(int j=0;j<ca::trade::plants;j++){
                int page=j<11?12:j<23?13:j<ca::trade::stores?14:15;if(page!=financeTab)continue;
                int sites=0,n=0;
                for(auto &v:e.firms)if(v.second.goods.recipe==j&&!p.places.at(v.first).closed){
                    sites++;n+=page==15?v.second.goods.used():v.second.goods.produced;
                }
                auto &r=ca::trade::recipes[j];
                row(str(r.title),[NSString stringWithFormat:@"%d шт. · %d ед.",sites,n],sites>0);
                if(r.product>=0){
                    NSMutableString *flow=[NSMutableString string];
                    if(r.source>=0)[flow appendFormat:@"%@ ",CAString(ca::trade::minerals[r.source])];
                    if(r.a>=0)[flow appendFormat:@"%@ × %d ",CAString(ca::trade::names[r.a]),r.unitsA];
                    if(r.b>=0)[flow appendFormat:@"+ %@ × %d ",CAString(ca::trade::names[r.b]),r.unitsB];
                    [flow appendFormat:@"→ %@ × %d · %d мин.",CAString(ca::trade::names[r.product]),r.output,r.minutes];
                    if(r.second>=0)[flow appendFormat:@" + %@",CAString(ca::trade::names[r.second])];
                    note(flow);
                }
            }
        }else if(financeTab==16){
            int trucks=0,late=0;
            for(auto &v:engine->trafficSim.agents)trucks+=v.freight!=0;
            for(auto &entry:mkt.orders)late+=p.minute>entry.second.eta+30;
            row(@"Грузовики на карте",num(trucks));row(@"Выполнено / с задержкой",[NSString stringWithFormat:@"%d / %d",stats.delivered,stats.late]);
            row(@"Текущие задержки",num(late));rub(@"Стоимость перевозок",stats.shipping);
            note(@"Нажмите на грузовик на карте, чтобы открыть карточку и следовать за ним.");
            for(auto &entry:mkt.orders){
                auto &j=entry.second;
                row([NSString stringWithFormat:@"№%u · %@ × %d",j.id,CAString(ca::trade::names[j.good]),j.n],str(ca::trade::stages[j.phase]));
            }
        }else if(financeTab<=19){
            if(financeTab==17)rub(@"Оплаченный импорт",stats.spent);
            if(financeTab==18)rub(@"Выручка от экспорта",stats.revenue);
            if(financeTab==19)note(@"В наличии / в резерве / заказано");
            for(int g=0;g<ca::trade::Count;g++){
                int held=0,reserved=0,due=0;
                for(auto &v:e.firms){auto &f=v.second.goods;held+=f.qty[g];reserved+=f.reserved[g];due+=f.incoming[g];}
                row(str(ca::trade::names[g]),financeTab==19?[NSString stringWithFormat:@"%d / %d / %d",held,reserved,due]:num((financeTab==17?stats.imports:stats.exports)[g]));
            }
        }else{
            int shortage=0,full=0;
            for(auto &v:e.firms)if(!district.lots.at(v.first).office()){
                shortage+=v.second.goods.state==ca::trade::NoInput;full+=v.second.goods.free()==0;
            }
            row(@"Нужны поставки",num(shortage));row(@"Заполнены",num(full));
            note(@"По часам за последние семь суток. Столбцы показывают прирост за час.");
            int n=int(mkt.history.size());
            for(int j=0;j<3&&n>1;j++){
                auto value=[&](int i){auto &t=mkt.history[i];return j==0?t.madeCount:j==1?t.delivered:t.consumed;};
                int peak=1;for(int i=1;i<n;i++)peak=std::max(peak,value(i)-value(i-1));
                row((@[@"Выпуск",@"Доставки",@"Потребление"])[j],num(value(n-1)-value(n-2)));
                CGFloat w=595./(n-1);
                for(int i=1;i<n;i++){
                    UIView *bar=[UIView new];bar.backgroundColor=mint();
                    CGFloat h=46.*(value(i)-value(i-1))/peak;place(financeBody,bar,12+(i-1)*w,y+46-h,w*.87,h);
                }
                y+=54;
            }
        }
