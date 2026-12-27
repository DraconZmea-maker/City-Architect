-(void)buildCensus{
    lifeBar=plate();[self.view addSubview:lifeBar];
    speedButton=[self button:@"×1" symbol:nil action:@selector(stepSpeed) primary:NO];
    speedButton.accessibilityLabel=@"Скорость симуляции";
    UIButtonConfiguration *speedConfig=speedButton.configuration;
    speedConfig.contentInsets=NSDirectionalEdgeInsetsMake(2,4,2,4);speedButton.configuration=speedConfig;
    speedButton.titleLabel.numberOfLines=1;speedButton.titleLabel.adjustsFontSizeToFitWidth=YES;
    place(lifeBar,speedButton,5,5,69,44);
    dateText=label(nil,12,UIFontWeightMedium,cloud());place(lifeBar,dateText,83,5,126,20);
    headcount=label(nil,17,UIFontWeightBold,mint());place(lifeBar,headcount,83,24,76,24);
    growth=label(nil,12,UIFontWeightSemibold,cloud());place(lifeBar,growth,159,25,46,22);
    meters=[NSMutableArray array];
    NSArray<UIColor *> *colors=@[mint(),UIColor.systemGreenColor,UIColor.systemTealColor,UIColor.systemBlueColor,UIColor.systemYellowColor,UIColor.systemPurpleColor];
    for(int i=0;i<6;i++){
        UIView *well=[UIView new];well.layer.cornerRadius=2;well.backgroundColor=[colors[i] colorWithAlphaComponent:.2];
        place(lifeBar,well,208+i*7,12,5,30);
        UIView *meter=[UIView new];meter.backgroundColor=colors[i];meter.layer.cornerRadius=2;
        [well addSubview:meter];[meters addObject:meter];
    }
    censusButton=[self button:nil symbol:@"person.3.fill" action:@selector(openCensus) primary:YES];
    censusButton.accessibilityLabel=@"Население и спрос";place(lifeBar,censusButton,254,5,44,44);
    lifePanel=plate();lifePanel.hidden=YES;[self.view addSubview:lifePanel];
    lifeTitle=label(nil,18,UIFontWeightBold,mint());place(lifePanel,lifeTitle,14,3,264,39);
    place(lifePanel,[self button:nil symbol:@"xmark" action:@selector(closeLife) primary:NO],286,3,42,39);
    lifeScroll=[UIScrollView new];lifeScroll.contentInsetAdjustmentBehavior=UIScrollViewContentInsetAdjustmentNever;
    [lifePanel addSubview:lifeScroll];
}
-(void)stepSpeed{
    auto &p=engine->population;p.speed=p.speed<3?p.speed+1:p.speed==3?5:p.speed==5?10:1;
    UIButtonConfiguration *cfg=speedButton.configuration;
    cfg.title=[NSString stringWithFormat:@"×%d",p.speed];speedButton.configuration=cfg;
    if(!engine->clock.running)[self pause];
}
-(void)closeLife{
    lifePanel.hidden=YES;personKey=0;roster=0;lifeMode=0;lifePage=0;following=NO;
}
-(void)lifeView:(int)mode{
    [self dismissProperty];guide.hidden=YES;lifeMode=mode;lifePage=0;
    lifeScroll.contentOffset=CGPointZero;lifePanel.hidden=NO;[self hidePins];[self.view bringSubviewToFront:lifePanel];
    [self refreshCensus];
}
-(void)openCensus{
    [self closeLife];[self utilityPage:48];
}
-(void)openRoster{roster=inspected;following=NO;[self lifeView:2];}
-(void)showPerson:(uint32_t)key{following=NO;personKey=key;[self lifeView:3];}
-(void)choosePerson:(UIButton*)b{[self showPerson:uint32_t(b.tag)];}
-(void)focusPerson:(UIButton*)b{
    auto &pop=engine->population;
    if(!pop.alive(personKey))return;
    if(b.tag==2){
        following=!following;
        if(following)engine->target.distance=66;
        [self refreshCensus];return;
    }
    auto &p=pop.people[personKey];auto k=b.tag?p.work:p.home;
    if(!engine->district.lots.count(k))return;
    auto &a=engine->district.lots.at(k);engine->target.x=a.center.x;engine->target.z=a.center.z;
    engine->target.distance=std::max(85.f,a.height()*2);engine->target.limit();
    [self closeLife];inspected=k;shownPhase=-1;[self refreshProperty];
}
-(void)rosterPage:(UIButton*)sender{
    lifePage=MAX(0,lifePage+int(sender.tag));lifeScroll.contentOffset=CGPointZero;[self refreshCensus];
}
-(void)matchSun{
    engine->clock.hour=engine->population.solarHour();[self refreshCensus];
}
-(NSString*)addressName:(uint64_t)key{
    auto &sites=engine->district.lots;
    if(!sites.count(key))return @"—";
    const auto &a=sites.at(key);
    if(a.design.plant>=0)return CAString(ca::utility::catalog[a.design.plant].title);
    if(a.production.recipe>=0)return CAString(ca::trade::recipes[a.production.recipe].title);
    if(a.design.project>=0)return CAString(ca::metro::list[a.design.project].name);
    if(a.design.civic>=0)return [NSString stringWithFormat:@"%@ №%llu",CAString(ca::civic::catalog[a.design.civic].name),(unsigned long long)(key%10000)];
    return [NSString stringWithFormat:@"%@ · %@ %llu",[NSString stringWithUTF8String:ca::city::types[a.kind].title],[NSString stringWithUTF8String:ca::city::series[a.style]],(unsigned long long)(key%10000)];
}
-(void)refreshCensus{
    if(lifeBar.hidden)return;
    auto &pop=engine->population;auto &s=pop.stats;
    auto str=[](const char *v){return [NSString stringWithUTF8String:v];};
    auto date=ca::life::calendar(pop.day());
    NSArray *week=@[@"Пн",@"Вт",@"Ср",@"Чт",@"Пт",@"Сб",@"Вс"];
    dateText.text=[NSString stringWithFormat:@"%@ %02d.%02d.%04d  %02d:%02d",week[pop.day()%7],date.day,date.month,date.year,pop.hour()/60,pop.hour()%60];
    headcount.text=[NSString stringWithFormat:@"%d чел.",s.count];
    growth.text=[NSString stringWithFormat:@"%+d",s.delta];
    growth.textColor=s.delta<0?UIColor.systemOrangeColor:mint();
    auto &d=engine->district.pressure;
    for(int i=0;i<6;i++){
        CGFloat h=d[i]*.30;meters[i].frame=CGRectMake(0,30-h,5,h);
    }
    if(!lifeMode||lifeScroll.dragging||lifeScroll.decelerating||lifeScroll.tracking)return;
    for(UIView *item in lifeScroll.subviews.copy)if(item.tag==770||[item isKindOfClass:UIButton.class])[item removeFromSuperview];
    CGFloat y=0;
    auto line=[&](NSString *text,bool accent=false){
        UILabel *l=label(text,accent?14:13,accent?UIFontWeightBold:UIFontWeightMedium,accent?mint():cloud());
        l.tag=770;place(lifeScroll,l,14,y,302,accent?29:22);y+=accent?29:22;
    };
    auto personButton=[&](uint32_t key){
        if(!pop.alive(key))return;
        auto &p=pop.people[key];
        NSString *name=[NSString stringWithFormat:@"%@  ·  %d",[NSString stringWithUTF8String:p.name().c_str()],int(p.age)];
        UIButton *b=[self button:name symbol:@"person.crop.circle" action:@selector(choosePerson:) primary:NO];
        b.tag=key;place(lifeScroll,b,12,y,308,40);y+=44;
    };
    if(lifeMode==1){
        lifeTitle.text=[NSString stringWithFormat:@"Население   %d   (%+d за день)",s.count,s.delta];
        line([NSString stringWithFormat:@"Семей %d    ·    Возраст в среднем %d лет",s.families,s.average]);
        line([NSString stringWithFormat:@"Счастье %d%%    ·    Свободное жильё %d",s.happy,s.homes]);
        line([NSString stringWithFormat:@"Работают %d    ·    Вакансий %d",s.workers,s.vacancies]);
        line([NSString stringWithFormat:@"Безработных %d    ·    Безработица %d%%",s.jobless,s.unemployment()]);
        line(@"Спрос на застройку",true);
        line([NSString stringWithFormat:@"Жильё    низ. %d%%    сред. %d%%    выс. %d%%",d[0],d[1],d[2]]);
        line([NSString stringWithFormat:@"Торговля %d%%   Пром. %d%%   Офисы %d%%",d[3],d[4],d[5]]);
        if(!s.count){
            line(@"Для заселения нужен готовый дом и",true);
            line(@"маршрут от въезда на границе карты.");
        }
        line(@"Миграция",true);
        line([NSString stringWithUTF8String:pop.migrationState]);
        line([NSString stringWithFormat:@"Прибыло семей %d · в пути %zu",pop.arrivedFamilies,pop.pending.size()]);
        line([NSString stringWithFormat:@"Мест %d · броней квартир %d",s.capacity,s.reserved]);
        line([NSString stringWithFormat:@"Доступных квартир с въездом %d",s.reachable]);
        if(pop.canceled)line([NSString stringWithFormat:@"Отмены %d · %@",pop.canceled,CAString(pop.lastCancel)]);
        line(@"С начала игры",true);
        line([NSString stringWithFormat:@"Прибыло %d    ·    Уехало %d",s.in,s.out]);
        line([NSString stringWithFormat:@"Родилось %d    ·    Умерло %d",s.born,s.died]);
        line([NSString stringWithFormat:@"Прирост · миграция %+d, естественный %+d",s.in-s.out,s.born-s.died]);
        line([NSString stringWithFormat:@"Семей на авто %d · на такси %d",pop.carArrivals,pop.taxiArrivals]);
        line(@"Возрастные группы",true);
        NSArray *ages=@[@"Младенцы",@"Дети",@"Подростки",@"Молодёжь",@"Взрослые",@"Пожилые"];
        for(int i=0;i<6;i++)line([NSString stringWithFormat:@"%@     %d",ages[i],s.ages[i]]);
        auto &history=pop.history;
        if(history.size()>1){
            line([NSString stringWithFormat:@"Динамика за %d ч",int(history.size()-1)],true);
            for(int j=0;j<3;j++){
                auto metric=[&](const ca::life::Snapshot &sample){return j==0?sample.count:j==1?sample.workers:sample.happy;};
                int top=1;for(auto &v:history)top=std::max(top,metric(v));
                line([NSString stringWithFormat:@"%@   ·   %d → %d",(@[@"Население",@"Работающие",@"Счастье, %"])[j],metric(history.front()),metric(history.back())]);
                UIView *plot=[UIView new];plot.tag=770;plot.backgroundColor=[UIColor colorWithWhite:1 alpha:.055];
                plot.layer.cornerRadius=6;place(lifeScroll,plot,14,y,302,54);y+=59;
                UIBezierPath *path=[UIBezierPath bezierPath];
                for(size_t i=0;i<history.size();i++){
                    CGPoint point=CGPointMake(4+294.*i/(history.size()-1),49-44.*metric(history[i])/top);
                    if(i)[path addLineToPoint:point];else [path moveToPoint:point];
                }
                CAShapeLayer *stroke=[CAShapeLayer layer];stroke.path=path.CGPath;
                stroke.lineWidth=2;stroke.strokeColor=mint().CGColor;stroke.fillColor=UIColor.clearColor.CGColor;
                [plot.layer addSublayer:stroke];
            }
        }else line(@"Графики появятся после двух часовых замеров.");
        line(@"Ползунок солнца меняет только освещение.");
        place(lifeScroll,[self button:@"Солнце по часам города" symbol:@"sun.max" action:@selector(matchSun) primary:NO],12,y,308,42);y+=46;
    }else if(lifeMode==2){
        if(!pop.places.count(roster)){[self closeLife];return;}
        auto &a=pop.places.at(roster);lifeTitle.text=[self addressName:roster];
        int present=0,joy=0;
        for(auto key:a.workers){
            auto &p=pop.people[key];present+=!p.moving&&p.where==roster&&p.doing==ca::life::Job;
        }
        if(a.capacity){
            for(auto key:a.families){
                auto &h=pop.families[key];for(int j=0;j<h.count;j++)joy+=pop.people[h.members[j]].happy;
            }
            int vacant=std::max(0,std::min(a.freeBeds(),a.apartments-int(a.families.size())-a.waiting));
            line([NSString stringWithFormat:@"Жителей %d / %d   ·   Семей %d",a.occupied,a.capacity,int(a.families.size())],true);
            if(a.waiting)line([NSString stringWithFormat:@"В пути семей · %d",a.waiting]);
            line([NSString stringWithFormat:@"Свободно квартир %d   ·   Счастье %d%%",vacant,joy/std::max(1,a.occupied)]);
        }
        if(a.jobs){
            line([NSString stringWithFormat:@"Работают %d / %d   ·   На смене %d",int(a.workers.size()),a.jobs,present],true);
            line([NSString stringWithFormat:@"Вакансий %d",a.jobs-int(a.workers.size())]);
        }
        auto &bank=engine->economy;
        if(bank.estates.count(roster)){
            auto &asset=bank.estates.at(roster);
            line([NSString stringWithFormat:@"Жильё %lld ₽  ·  Аренда %lld ₽/сут.",asset.value,asset.rent],true);
        }
        if(bank.firms.count(roster)){
            auto &firm=bank.firms.at(roster);auto &c=firm.current;
            auto &inv=firm.goods;
            if(inv.recipe>=0){
                auto &r=ca::trade::recipes[inv.recipe];
                line([NSString stringWithFormat:@"%@ · %@",CAString(r.title),CAString(ca::trade::statuses[inv.state])],true);
                if(r.product>=0){
                    line([NSString stringWithFormat:@"%@ · до %d за %d мин. · выпущено %d",CAString(ca::trade::names[r.product]),r.output,r.minutes,inv.produced]);
                    if(r.source>=0)line([NSString stringWithFormat:@"Участок · %@",CAString(ca::trade::minerals[r.source])]);
                    if(r.a>=0)line([NSString stringWithFormat:@"Вход · %@ × %d",CAString(ca::trade::names[r.a]),r.unitsA]);
                    if(r.b>=0)line([NSString stringWithFormat:@"Вход · %@ × %d",CAString(ca::trade::names[r.b]),r.unitsB]);
                }
            }
            if(inv.recipe>=0||engine->district.lots.at(roster).shop()){
                line([NSString stringWithFormat:@"Запас %d / %d · %@",inv.used(),inv.limit,CAString(ca::trade::statuses[inv.state])]);
                for(int g=0;g<ca::trade::Count;g++)if(inv.qty[g]||inv.incoming[g])
                    line([NSString stringWithFormat:@"%@ · %d   в пути %d   резерв %d",CAString(ca::trade::names[g]),inv.qty[g],inv.incoming[g],inv.reserved[g]]);
                for(auto &pair:engine->industry.orders){
                    auto &j=pair.second;if(j.from!=roster&&j.to!=roster)continue;
                    line([NSString stringWithFormat:@"№%u · %@ × %d · %@",j.id,CAString(ca::trade::names[j.good]),j.n,CAString(ca::trade::stages[j.phase])]);
                }
            }
            NSString *state=a.closed?(firm.failed?@"Банкротство":@"Приостановлено"):c.profit()<0?@"Убыток":@"Открыто";
            line([NSString stringWithFormat:@"%@   ·   Счёт %lld ₽",state,firm.cash],true);
            line([NSString stringWithFormat:@"Выручка %lld ₽   ·   Расходы %lld ₽",c.sales,c.cost()]);
            line([NSString stringWithFormat:@"Зарплаты %lld ₽   ·   Налоги %lld ₽",c.payroll,c.tax]);
            line([NSString stringWithFormat:@"Закупки %lld ₽  ·  Здание %lld ₽",c.supplies,c.care]);
            line([NSString stringWithFormat:@"Итог за сутки %+lld ₽   ·   Вчера %+lld ₽",c.profit(),firm.last.profit()]);
        }
        int total=int(a.families.size()+a.workers.size());
        lifePage=std::min(lifePage,std::max(0,(total-1)/8));
        if(total>8){
            for(int i=0;i<2;i++){
                UIButton *b=[self button:i?@"Далее":@"Назад" symbol:i?@"arrow.right":@"arrow.left" action:@selector(rosterPage:) primary:NO];
                b.tag=i?1:-1;b.enabled=i?(lifePage+1)*8<total:lifePage>0;place(lifeScroll,b,12+i*157,y,152,39);
            }
            y+=43;
        }
        for(int i=lifePage*8;i<std::min(total,(lifePage+1)*8);i++){
            if(i<int(a.families.size())){
                auto &h=pop.families[a.families[i]];
                line([NSString stringWithFormat:@"Семья №%u  ·  %d чел.  ·  %d авто",h.id,h.count,h.cars],true);
                for(int j=0;j<h.count;j++)personButton(h.members[j]);
            }else{
                if(i==lifePage*8||i==int(a.families.size()))line(@"Сотрудники",true);
                personButton(a.workers[i-a.families.size()]);
            }
        }
    }else{
        if(!pop.alive(personKey)){[self closeLife];return;}
        auto &p=pop.people[personKey];auto &h=pop.families[p.family];
        auto b=ca::life::calendar(p.birth);
        NSString *face=p.age<3?@"👶":p.age<18?(p.female?@"👧":@"👦"):p.age>=65?(p.female?@"👵":@"👴"):(p.female?@"👩":@"👨");
        lifeTitle.text=[NSString stringWithFormat:@"%@  %@",face,[NSString stringWithUTF8String:p.name().c_str()]];
        line([NSString stringWithFormat:@"%d лет  ·  %02d.%02d.%04d  ·  %@",int(p.age),b.day,b.month,b.year,str(ca::life::status[p.relation])]);
        line([NSString stringWithFormat:@"Счастье %d%%   ·   Здоровье %d%%",p.happy,p.health],true);
        if(p.schoolKey&&engine->district.lots.count(p.schoolKey)&&engine->district.lots.at(p.schoolKey).design.project>=0)line([NSString stringWithFormat:@"Учёба · %@ · %d%%",CAString(ca::metro::list[engine->district.lots.at(p.schoolKey).design.project].name),p.study/30]);
        line([NSString stringWithFormat:@"Образование   %@",str(ca::life::school[p.education])]);
        if(p.moving){
            line([NSString stringWithFormat:@"%@   →   %@",p.mode==ca::life::Transit?@"На линии":p.mode==ca::life::Cab?@"Такси":p.mode==ca::life::Car?@"На машине":@"Пешком",str(ca::life::activity[p.goal])],true);
            line([self addressName:p.target]);
        }else line([NSString stringWithFormat:@"Сейчас   %@",str(ca::life::activity[p.doing])],true);
        if(p.caseID){
            line([NSString stringWithFormat:@"Событие №%u · временно не работает",p.caseID],true);
            line((@[@"Ожидает",@"Вызвана помощь",@"В машине",@"Лечение",@"Задержание",@"Отбывает срок"])[std::clamp(p.care,0,5)]);
            if(p.institution)line([NSString stringWithFormat:@"Учреждение №%llu",(unsigned long long)(p.institution%10000)]);
        }
        NSArray *names=@[@"Дом",@"Работа",following?@"Стоп":@"Следить"];
        for(int i=0;i<3;i++){
            UIButton *button=[self button:names[i] symbol:(@[@"house",@"briefcase",@"scope"])[i] action:@selector(focusPerson:) primary:i==2];
            button.tag=i;button.enabled=i!=1||p.work!=0;place(lifeScroll,button,10+i*105,y,101,42);
        }
        y+=48;
        line([NSString stringWithFormat:@"Дом   %@",[self addressName:p.home]]);
        line([NSString stringWithFormat:@"Работа   %@",[self addressName:p.work]]);
        line([NSString stringWithFormat:@"Семья №%u   ·   Доступно авто %d / %d",h.id,h.cars-h.away,h.cars],true);
        auto &bank=engine->economy;
        if(personKey<bank.personal.size()&&h.id<bank.budgets.size()){
            auto &pay=bank.personal[personKey];auto &w=bank.budgets[h.id];
            int role=p.work&&engine->district.lots.count(p.work)?bank.occupation(engine->district.lots.at(p.work),p.education):0;
            line([NSString stringWithFormat:@"%@  ·  С начала суток",str(ca::money::roles[role])],true);
            line([NSString stringWithFormat:@"Зарплата %lld ₽  ·  Налог %lld ₽",pay.gross,pay.withheld]);
            line([NSString stringWithFormat:@"После удержаний %lld ₽",pay.gross-pay.withheld]);
            line([NSString stringWithFormat:@"Личные средства %lld ₽  ·  Траты %lld ₽",pay.cash,pay.spent]);
            line([NSString stringWithFormat:@"Семья  ·  %@",str(ca::money::brackets[w.grade])],true);
            line([NSString stringWithFormat:@"Доход после НДФЛ %lld ₽",w.net]);
            line([NSString stringWithFormat:@"Счёт %lld ₽  ·  Траты с жильём %lld ₽",w.cash,w.out()]);
            line([NSString stringWithFormat:@"Еда %lld ₽  ·  Товары и услуги %lld ₽",w.food,w.goods]);
            line([NSString stringWithFormat:@"Транспорт %lld ₽  ·  Налог на жильё %lld ₽",w.travel,w.tax]);
            if(bank.estates.count(h.home)){
                auto &e=bank.estates.at(h.home);
                line([NSString stringWithFormat:@"Стоимость жилья %lld ₽",e.value]);
                line([NSString stringWithFormat:@"%@ %lld ₽/сут.  ·  Оплачено %lld ₽",w.owned==h.home?@"Содержание":@"Аренда",w.owned==h.home?e.rent/4:e.rent,w.rent]);
            }
            line([NSString stringWithFormat:@"Субсидия за прошлые сутки %lld ₽",w.support]);
        }
        for(int j=0;j<h.count;j++)if(h.members[j]!=personKey)personButton(h.members[j]);
        if(h.count==1)line(@"Живёт один");
    }
    lifeScroll.contentSize=CGSizeMake(330,y+8);
}
