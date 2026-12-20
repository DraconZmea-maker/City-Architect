            row(@"Накоплено, кВт·ч / потери, кВт",flow(st.batteries,st.loss));
            row(@"Заряд / разряд, кВт",flow(st.charged,st.released));
            row(@"Водозабор / утечки, м³/ч",flow(st.waterCap,st.waterLoss));
            row(@"Напор, м / мощность стоков, м³/ч",flow(st.pressure,st.sewerCap));
            for(int i=0;i<3;i++){
                row(media[i],[NSString stringWithFormat:@"Получают %d · перегрузок %d",st.connected[i],st.overload[i]]);
                row(@"Прогноз на 7 / 30 дней",[NSString stringWithFormat:@"≈ %.1f / %.1f %@",
                    u.forecast(7,i,int(engine->district.lots.size())-int(u.clients.size())),
                    u.forecast(30,i,int(engine->district.lots.size())-int(u.clients.size())),i?@"м³":@"кВт·ч"]);
            }
            NSArray *periods=@[@"Сейчас · 15 мин.",@"Час",@"24 часа",@"7 дней",@"30 дней",@"С начала месяца",@"Год",@"Всё время"];
            NSArray *titles=@[@"Генерация, кВт·ч",@"Потребление, кВт·ч",@"Питьевая вода, м³",@"Стоки, м³",@"Дефицит, кВт·ч",@"Импорт, кВт·ч",@"Экспорт, кВт·ч",@"Расходы, ₽",@"Пик, кВт",@"Очищено, м³",@"Прямой сброс, м³",@"Доходы, ₽"];
            button(periods[u.window],620,12,230);button(titles[u.metric],621,252,356);y+=46;
            std::vector<double> points;
            auto summary=u.period(u.window,&points,u.metric);
            row(titles[u.metric],[NSString stringWithFormat:@"%.2f",summary.data[u.metric]]);
            if(u.window==7)note(@"Итог с основания города. На графике последний год.");
            if(!points.empty()){
                UIView *view=[UIView new];view.backgroundColor=[UIColor colorWithWhite:1 alpha:.06];place(financeBody,view,12,y,592,75);
                UIBezierPath *path=[UIBezierPath bezierPath];
                double maximum=*std::max_element(points.begin(),points.end());
                double peak=std::max(.01,maximum);
                int stride=std::max(1,(int(points.size())+589)/590);
                for(int i=0;i<int(points.size());i+=stride){
                    double value=*std::max_element(points.begin()+i,points.begin()+std::min(i+stride,int(points.size())));
                    CGPoint pt=CGPointMake(589.*i/std::max(1,int(points.size())-1),72-68*value/peak);
                    if(i)[path addLineToPoint:pt];else [path moveToPoint:pt];
                    if(points.size()==1)[path addLineToPoint:CGPointMake(589,pt.y)];
                }
                CAShapeLayer *stroke=[CAShapeLayer layer];stroke.path=path.CGPath;stroke.strokeColor=mint().CGColor;stroke.lineWidth=2;stroke.fillColor=UIColor.clearColor.CGColor;
                [view.layer addSublayer:stroke];y+=80;
                row(@"Максимум / последнее значение",flow(maximum,points.back()));
            }
            NSArray *cats=@[@"Жильё",@"Торговля",@"Офисы",@"Промышленность",@"Образование",@"Медицина",@"Службы",@"Транспорт",@"Дата-центры",@"Прочие"];
            note(@"По категориям · мощность в кВт, вода и стоки в м³/ч");
            for(int i=0;i<10;i++)row(cats[i],[NSString stringWithFormat:@"%.1f · %.2f · %.2f",st.totals[i][0],st.totals[i][1],st.totals[i][2]]);
            NSArray *items=@[@"Энергетика",@"Электросети",@"Водоснабжение",@"Канализация",@"Очистка"];
            for(int i=0;i<5;i++)row(items[i],[NSString stringWithFormat:@"%.2f ₽",st.operating[i]]);
            button(@"Интернет и почта",337,12,292);button(@"Потребности города",335,314,294);y+=46;
            NSArray *sort=@[@"Электричество",@"Вода",@"Стоки",@"Платежи",@"Обеспеченность",@"Категория"];
            button(u.producers?@"Производители":@"Потребители",623,12,268);
            button([NSString stringWithFormat:@"По полю «%@»",sort[u.sortBy]],622,288,320);y+=46;
            auto &lots=engine->district.lots;
            u.displayed.clear();
            toggle(@"Только с дефицитом услуг",u.filter,634);
            for(auto &entry:lots){
                auto &m=entry.second.meter;
                if(u.filter&&std::min({m.ratio(0),m.ratio(1),m.ratio(2)})>=.999f)continue;
                if(!u.producers||entry.second.design.plant>=0)u.displayed.push_back(entry.first);
            }
            auto score=[&](auto key)->double{
                auto &b=lots.at(key);auto &m=b.meter;
                if(u.sortBy<3)return u.producers&&ca::utility::group(b.design.plant)==u.sortBy?m.rate:m.got[u.sortBy];
                if(u.sortBy==3)return m.bill[0]+m.bill[1]+m.bill[2];
                if(u.sortBy==4)return -std::min({m.ratio(0),m.ratio(1),m.ratio(2)});
                return -u.sector(b);
            };
            std::sort(u.displayed.begin(),u.displayed.end(),[&](auto a,auto b){
                double x=score(a),z=score(b);return x==z?a<b:x>z;
            });
            int pages=std::max(1,(int(u.displayed.size())+19)/20);u.page=std::min(u.page,pages-1);
            row(@"Страница",[NSString stringWithFormat:@"%d / %d",u.page+1,pages]);
            if(u.page)button(@"Назад",624,12,292);
            if(u.page+1<pages)button(@"Далее",625,314,294);
            if(pages>1)y+=46;
            note(@"Коснитесь строки для перехода. В карточке здания нажмите на название, чтобы открыть счётчики.");
            for(int i=u.page*20;i<std::min(int(u.displayed.size()),u.page*20+20);++i){
                auto key=u.displayed[i];auto &b=lots.at(key);auto &m=b.meter;
                button([self addressName:key],2000+i);y+=45;
                if(u.producers){
                    auto &v=ca::utility::catalog[b.design.plant];
                    row(str(v.title),[NSString stringWithFormat:@"%.1f / %d · %.0f%%",m.rate,v.cap,m.wear]);
                    rub(@"Содержание за месяц",e.quote(b).upkeep);
                }else row(cats[u.sector(b)],[NSString stringWithFormat:@"%.1f · %.2f · %.2f · %lld ₽",m.got[0],m.got[1],m.got[2],m.bill[0]+m.bill[1]+m.bill[2]]);
            }
