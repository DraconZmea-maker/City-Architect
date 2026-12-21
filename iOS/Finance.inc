-(void)buildEconomy{
    [self setupExpansion];
    difficulty=[[UISegmentedControl alloc] initWithItems:@[@"Лёгкий",@"Стандарт",@"Сложный",@"Песочница"]];
    difficulty.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;difficulty.selectedSegmentIndex=1;
    [difficulty setTitleTextAttributes:@{NSFontAttributeName:[UIFont systemFontOfSize:11 weight:UIFontWeightSemibold]} forState:UIControlStateNormal];
    difficulty.accessibilityLabel=@"Сложность экономики";
    place(menu,difficulty,12,128,278,32);
    place(menu,label(@"5 млн ₽       1 млн ₽       500 тыс. ₽      ∞",12,UIFontWeightBold,mint()),23,161,258,20);
    financeButton=[UIButton buttonWithType:UIButtonTypeCustom];
    [financeButton addTarget:self action:@selector(openTreasury) forControlEvents:UIControlEventTouchUpInside];
    financeButton.backgroundColor=ink();financeButton.layer.cornerRadius=15;
    financeButton.contentHorizontalAlignment=UIControlContentHorizontalAlignmentLeading;
    financeButton.accessibilityLabel=@"Экономика";[self.view addSubview:financeButton];
    place(financeButton,label(@"Экономика",14,UIFontWeightBold,cloud()),9,4,87,22);
    cashText=label(nil,13,UIFontWeightSemibold,mint());cashText.textAlignment=NSTextAlignmentRight;
    cashDelta=label(nil,12,UIFontWeightMedium,cloud());
    place(financeButton,cashText,98,4,95,22);place(financeButton,cashDelta,9,26,184,21);
    noticeText=label(nil,13,UIFontWeightBold,UIColor.systemOrangeColor);
    layerText=label(nil,13,UIFontWeightBold,cloud());layerText.numberOfLines=2;
    for(UILabel *l in @[noticeText,layerText]){
        l.backgroundColor=ink();l.textAlignment=NSTextAlignmentCenter;l.layer.cornerRadius=10;
        l.clipsToBounds=YES;l.hidden=YES;[self.view addSubview:l];
    }
    payerButton=[self button:@"Частная стройка" symbol:@"arrow.triangle.2.circlepath" action:@selector(togglePayer) primary:YES];
    [self.view addSubview:payerButton];
    financeShade=[UIView new];financeShade.backgroundColor=[UIColor colorWithWhite:0 alpha:.38];
    financeShade.hidden=YES;[self.view addSubview:financeShade];
    financePanel=plate();financePanel.hidden=YES;[self.view addSubview:financePanel];
    financeTabs=[UIScrollView new];financeTabs.showsHorizontalScrollIndicator=YES;
    place(financePanel,financeTabs,58,6,521,49);
    financeBack=[self button:nil symbol:@"chevron.left" action:@selector(returnSection) primary:NO];financeBack.accessibilityLabel=@"Назад";
    place(financePanel,financeBack,8,6,46,43);
    island=[UIView new];island.backgroundColor=UIColor.blackColor;island.layer.cornerRadius=9;island.hidden=YES;place(financePanel,island,264,9,112,18);
    NSArray *titles=@[@"Обзор",@"Бюджет",@"Налоги",@"Финансирование",@"Кредиты",@"Субсидии",@"Статистика",@"Операции",@"Слои",@"События",@"Производство",@"Ресурсы",@"Добыча",@"Переработка",@"Изделия",@"Склады",@"Логистика",@"Импорт",@"Экспорт",@"Запасы",@"Динамика",@"ЖКХ",@"Сети",@"Тарифы",@"Статистика ЖКХ",@"Карта ЖКХ",@"Объект",@"Службы",@"Вызовы",@"Настройки служб",@"Карта служб",@"Учреждение",@"Город",@"Каталог",@"Учёба",@"Потребности",@"Rift",@"Связь и почта",@"Транспорт",@"Территории",@"Карты",@"Динамика города",@"Обращения",@"Отопление",@"Районы",@"Законы",@"Расширенные налоги",@"Поддержка",@"Население",@"Жители",@"Светофоры",@"Мои города",@"Погода",@"Гражданская оборона",@"Зимние службы"];
    CGFloat x=0;
    for(int i=0;i<int(titles.count);i++){
        NSString *title=titles[i];CGFloat width=MAX(94.,ceil([title sizeWithAttributes:@{NSFontAttributeName:[UIFont boldSystemFontOfSize:18]}].width)+36);
        UIButton *b=[self button:title symbol:@"circle.fill" action:@selector(selectFinance:) primary:NO];
        UIButtonConfiguration *cfg=b.configuration;cfg.image=nil;cfg.imagePadding=0;b.configuration=cfg;b.titleLabel.numberOfLines=1;
        b.tag=i;place(financeTabs,b,x,1,width,42);x+=width+6;
    }
    financeTabs.contentSize=CGSizeMake(x,46);
    place(financePanel,[self button:nil symbol:@"xmark" action:@selector(closeFinance) primary:NO],585,6,46,43);
    forecastText=label(nil,13,UIFontWeightBold,mint());place(financePanel,forecastText,15,55,612,26);
    financeBody=[UIScrollView new];financeBody.contentInsetAdjustmentBehavior=UIScrollViewContentInsetAdjustmentNever;
    place(financePanel,financeBody,5,84,630,232);
    loanSize=50000;loanMonths=12;noticeStamp=-1;
}
-(void)togglePayer{
    municipal=!municipal;
    UIButtonConfiguration *c=payerButton.configuration;c.title=municipal?@"За счёт города":@"Частная стройка";
    payerButton.configuration=c;[self updatePlacement];
}
-(NSString*)moneyQuote:(ca::money::Quote)q{
    auto &e=engine->economy;
    if(e.unlimited())return [NSString stringWithFormat:@"Казна ∞ · содержание %lld ₽/мес.",q.upkeep];
    return [NSString stringWithFormat:@"%@%lld → %lld ₽ · %lld ₽/мес.",e.afford(q.price)?@"":@"Не хватает · ",e.cash,e.cash-q.price,q.upkeep];
}
-(void)updateCash{
    auto &e=engine->economy;
    if(!e.begun)return;
    NSString *amount=e.unlimited()?@"∞":[NSString stringWithFormat:@"%lld ₽",e.cash];
    cashText.text=amount;cashDelta.text=[NSString stringWithFormat:@"%+lld ₽ за месяц",e.month.change()];
    cashText.textColor=e.cash<0&&!e.unlimited()?UIColor.systemOrangeColor:mint();
    if(!e.notes.empty()&&(!financeButton.hidden)&&(noticeStamp!=e.notes.front().minute||lastNotices!=e.notes.size())){
        auto n=e.notes.front();noticeStamp=n.minute;lastNotices=e.notes.size();
        noticeText.text=[NSString stringWithUTF8String:ca::money::messages[n.code]];noticeEnd=CACurrentMediaTime()+4;
    }
    auto &hub=engine->response;
    if(!financeButton.hidden&&!hub.calls.empty()&&hub.calls.rbegin()->first>lastCall){
        auto &c=hub.calls.rbegin()->second;lastCall=c.id;
        int category=c.type==ca::civic::Crash||c.type==ca::civic::Breakdown?1:c.fire>0?2:c.need[ca::civic::Aid]?4:16;
        if(c.type!=ca::civic::Beat&&(engine->climate.notifications&category)){
            noticeText.text=[NSString stringWithFormat:@"№%u · %@ · %@",c.id,CAString(c.name()),CAString(c.why?ca::civic::reasons[c.why]:ca::civic::states[c.state])];
            noticeEnd=CACurrentMediaTime()+4;
        }
    }
    auto &cl=engine->climate;
    if((cl.notifications&8)&&cl.warned>=0){
        noticeText.text=[NSString stringWithFormat:@"⚠ %@ · через %d мин",CAString(ca::metro::disasters[cl.warned]),std::max(0,cl.warningTime-engine->population.minute)];
        noticeEnd=CACurrentMediaTime()+1;
    }
    noticeText.hidden=financeButton.hidden||!financePanel.hidden||projectShelf||CACurrentMediaTime()>noticeEnd;
}
-(void)openTreasury{[self utilityPage:0];}
-(void)openFinance{
    [self dismissProperty];[self closeLife];guide.hidden=YES;
    tools.userInteractionEnabled=lifeBar.userInteractionEnabled=timePanel.userInteractionEnabled=NO;
    financeShade.hidden=NO;[self.view bringSubviewToFront:financeShade];
    financePanel.hidden=NO;[self hidePins];canvas.userInteractionEnabled=NO;
    [self.view bringSubviewToFront:financePanel];[self showFinance];
}
-(void)closeFinance{
    financeShade.hidden=YES;financePanel.hidden=YES;canvas.userInteractionEnabled=YES;
    tools.userInteractionEnabled=lifeBar.userInteractionEnabled=timePanel.userInteractionEnabled=YES;
    engine->economy.tune(engine->trafficSim);[self updateCash];
}
-(void)returnSection{int dest=priorTab==financeTab?32:priorTab;priorTab=32;financeTab=dest;[self showFinance];}
-(void)selectFinance:(UIButton*)sender{
    priorTab=financeTab;financeTab=int(sender.tag);historyPage=0;
    [financeTabs scrollRectToVisible:sender.frame animated:YES];
    [self showFinance];
}
-(void)confirmMoney:(NSString*)title detail:(NSString*)text run:(void(^)(void))run{
    UIAlertController *a=[UIAlertController alertControllerWithTitle:title message:text preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:nil]];
    [a addAction:[UIAlertAction actionWithTitle:@"Подтвердить" style:UIAlertActionStyleDefault handler:^(UIAlertAction *action){run();}]];
    [self presentViewController:a animated:YES completion:nil];
}
-(void)financeForecast{
    auto &e=engine->economy;long long debtCost=0;
    for(auto &l:e.loans)if(l.left)debtCost+=l.part()+l.interest();
    forecastText.text=[NSString stringWithFormat:@"%@ · Прогноз на 30 дней · Налоги +%lld ₽ · Содержание и займы −%lld ₽",e.unlimited()?@"Казна ∞":[NSString stringWithFormat:@"Казна %lld ₽",e.cash],e.forecast(),e.infrastructure()+e.facilities()+debtCost];
}
-(void)financeSlider:(UISlider*)sender{
    auto &e=engine->economy;
    int k=int(sender.tag),n=int(lroundf(sender.value));
    auto &u=engine->networks;
    if(k>=500)[self setCityParameter:k value:n];else if(k>=200)e.funding(k-200,n);else if(k>=90){[self serviceSlider:k value:n];}
    else if(k>=80&&engine->district.lots.count(utilityKey)){
        auto &m=engine->district.lots.at(utilityKey).meter;
        if(k==80)m.funding=n;else m.limit=n;
    }else if(k>=70&&k<78)u.priority[k-70]=n;
    else if(k>=62&&k<65)u.subsidy[k-62]=n;
    else if(k>=50&&k<62)u.tariffs[(k-50)/3][(k-50)%3]=n;
    else if(k==40)u.importLimit=n;
    else if(k==41)u.exportLimit=n;
    else if(k<6)e.tax(k,n);
    else if(k<21)e.funding(k-6,n);
    else if(k<25)e.subsidy(k-21,n);
    else if(k==25){loanSize=n*10000;n=loanSize;}
    else loanMonths=n;
    UILabel *v=(UILabel*)[financeBody viewWithTag:300+k];
    v.text=[NSString stringWithFormat:@"%d %@",n,(k>=500|| (k>=70&&k<78))?@"":(k==40||k==41)?@"кВт":(k<21||k>=62)?@"%":k==26?@"мес.":@"₽"];
    [self financeForecast];
    if(financeTab==5){
        long long total=e.aid[0]*engine->population.stats.families;
        for(auto &it:e.firms)if(!engine->population.places.at(it.first).closed){
            auto &site=engine->district.lots.at(it.first);total+=e.aid[site.industrial()?2:site.office()?3:1];
        }
        UILabel *sum=(UILabel*)[financeBody viewWithTag:710];sum.text=[NSString stringWithFormat:@"%lld ₽",total];
    }
}
-(void)financeAction:(UIButton*)b{
    auto &e=engine->economy;int tag=int(b.tag);
    if((tag>=60&&tag<90)||(tag>=20&&tag<=25)){engine->networks.layer=0;engine->resourceDay=-1;}
    if(tag==50){
        financeTab=10;[self showFinance];
        for(UIView *v in financeTabs.subviews)if(v.tag==10)[financeTabs scrollRectToVisible:v.frame animated:YES];
    }else if(tag>=60&&tag<90){
        auto &w=engine->industry;e.layer=0;e.paint(engine->population,engine->district);
        w.layer=tag>=80?1:tag-60;if(tag>=80)w.resource=tag-80;
        w.visualMinute=-1;layerText.hidden=NO;
        layerText.text=[NSString stringWithFormat:@"%@\n%@",b.configuration.title,
            w.layer==1?@"Жёлтый — богатый участок":w.layer==8?@"Экспорт красный · импорт жёлтый":@"Карта производства"];
        [self closeFinance];
    }else if(tag==1){
        if(loanSize>e.limit()){forecastText.text=@"Сумма превышает кредитный лимит";return;}
        NSString *detail=[NSString stringWithFormat:@"%d мес. · %d%% годовых · первый платёж %d ₽",loanMonths,e.apr(),(loanSize+loanMonths-1)/loanMonths+(loanSize*e.apr()+1199)/1200];
        [self confirmMoney:[NSString stringWithFormat:@"Получить %d ₽?",loanSize] detail:detail run:^{
            self->engine->economy.borrow(self->loanSize,self->loanMonths);[self showFinance];
        }];
    }else if(tag==2){
        auto &net=engine->trafficSim.net;
        auto n=e.newBays(net)*e.bayCost();
        if(!n)return;
        ca::money::Quote q{n,e.roadService(n)};
        [self confirmMoney:[NSString stringWithFormat:@"Разметить места за %lld ₽?",n] detail:[self moneyQuote:q] run:^{
            self->engine->economy.improveParking(self->engine->trafficSim.net);[self showFinance];
        }];
    }else if(tag>=100){
        auto &l=e.loans.at(tag-100);
        auto n=l.left+(l.interest()*std::clamp(e.day()-l.due+30,0,30)+29)/30;
        if(!e.afford(n)){forecastText.text=@"Для досрочного погашения недостаточно средств";return;}
        [self confirmMoney:@"Погасить кредит?" detail:[NSString stringWithFormat:@"С процентами %lld ₽",n] run:^{
            self->engine->economy.repay(tag-100,true);[self showFinance];
        }];
    }else if(tag>=40){historyPage=MAX(0,historyPage+(tag==40?-1:1));[self showFinance];}
    else if(tag>=20){
        engine->industry.layer=0;e.layer=tag-20;e.paint(engine->population,engine->district);
        layerText.hidden=!e.layer;
        layerText.text=[NSString stringWithFormat:@"%@\nКрасный — хуже · зелёный — лучше",b.configuration.title];
        if(e.layer==2)layerText.text=@"Цена жилья\nКрасный — дешевле · зелёный — дороже";
        [self closeFinance];
    }else{graphPeriod=tag-10;[self showFinance];}
}
-(void)showFinance{
    if(financeTab==51){financeTab=32;[self closeFinance];[self myCities];return;}
    if(financeTab==33){financeTab=32;[self closeFinance];[self openLibrary];return;}
    auto &e=engine->economy;auto &p=engine->population;
    for(UIView *v in financeTabs.subviews)if([v isKindOfClass:UIButton.class]){
        UIButton *b=(UIButton*)v;UIButtonConfiguration *c=b.configuration;
        c.baseBackgroundColor=b.tag==financeTab?mint():[UIColor colorWithWhite:1 alpha:.105];
        c.baseForegroundColor=b.tag==financeTab?ink():cloud();b.configuration=c;
        if(b.tag==financeTab)[financeTabs scrollRectToVisible:CGRectInset(b.frame,-6,0) animated:NO];
    }
    for(UIView *v in financeBody.subviews.copy)if(![v isKindOfClass:UIImageView.class])[v removeFromSuperview];
    financeBody.contentOffset=CGPointZero;[self financeForecast];
    BOOL phone=financeTab==36;
    financeTabs.hidden=phone;island.hidden=!phone;
    financePanel.layer.cornerRadius=phone?34:18;financePanel.layer.borderWidth=phone?5:1;
    financePanel.layer.borderColor=[UIColor colorWithWhite:.68 alpha:phone?.85:.22].CGColor;
    financeShade.backgroundColor=[UIColor colorWithWhite:.025 alpha:phone?.96:.38];
    financePanel.backgroundColor=phone?[UIColor colorWithRed:.045 green:.058 blue:.12 alpha:1]:ink();
    if(phone){engine->growth.unread=0;riftCount.hidden=YES;forecastText.text=@"Rift     /     Городская сеть";forecastText.textAlignment=NSTextAlignmentCenter;}
    else forecastText.textAlignment=NSTextAlignmentLeft;
    CGFloat y=0;
    auto str=[](const char *t){return [NSString stringWithUTF8String:t];};
    auto row=[&](NSString *title,NSString *value,BOOL accent=NO){
        UIColor *color=accent?mint():cloud();
        place(financeBody,label(title,15,UIFontWeightMedium,color),12,y,345,30);
        UILabel *v=label(value,15,UIFontWeightSemibold,color);v.textAlignment=NSTextAlignmentRight;
        place(financeBody,v,362,y,248,30);y+=31;
    };
    auto rub=[&](NSString *title,long long amount){row(title,[NSString stringWithFormat:@"%lld ₽",amount]);};
    auto note=[&](NSString *title){UILabel *hint=label(title,14,UIFontWeightMedium,mint());hint.numberOfLines=0;hint.lineBreakMode=NSLineBreakByWordWrapping;
        CGFloat h=MAX(27.,ceil([hint sizeThatFits:CGSizeMake(596,CGFLOAT_MAX)].height)+6);
        place(financeBody,hint,12,y,596,h);y+=h+2;};
    auto action=[&](NSString *title,int tag,CGFloat x,CGFloat width){
        UIButton *b=[self button:title symbol:@"chevron.right" action:@selector(financeAction:) primary:NO];
        b.tag=tag;place(financeBody,b,x,y,width,41);
    };
    auto slider=[&](NSString *name,int code,int n,int lo,int hi){
        place(financeBody,label(name,14,UIFontWeightMedium,cloud()),12,y,210,40);
        UISlider *s=[UISlider new];s.minimumTrackTintColor=mint();s.minimumValue=lo;s.maximumValue=hi;
        s.tag=code;s.value=n;s.accessibilityLabel=name;
        [s addTarget:self action:@selector(financeSlider:) forControlEvents:UIControlEventValueChanged];
        place(financeBody,s,225,y,271,40);
        auto v=label([NSString stringWithFormat:@"%d %@",code==25?n*10000:n,(code>=500|| (code>=70&&code<78))?@"":(code==40||code==41)?@"кВт":(code<21||code>=62)?@"%":code==26?@"мес.":@"₽"],14,UIFontWeightBold,mint());
        v.tag=300+code;v.textAlignment=NSTextAlignmentRight;place(financeBody,v,500,y,110,40);y+=43;
    };
    auto date=[](int minute){
        auto t=ca::life::calendar(minute/1440);
        return [NSString stringWithFormat:@"%02d.%02d.%d %02d:%02d",t.day,t.month,t.year,minute/60%24,minute%60];
    };
    auto &m=e.month;
    if(financeTab>=32){
#include "ExpansionPages.inc"
    }else if(financeTab==0){
        action(@"Производство, ресурсы и торговля",50,12,598);y+=47;
        row(@"Казна",e.unlimited()?@"Песочница · ∞":[NSString stringWithFormat:@"%lld ₽",e.cash],YES);
        rub(@"Доходы с начала месяца",m.revenue);rub(@"Расходы с начала месяца",m.expense);
        rub(@"В том числе стройка и сети",m.construction());rub(@"Прочие расходы без стройки",m.regular());
        rub(@"Результат без стройки",m.revenue-m.regular());
        rub(m.result()<0?@"Дефицит":@"Профицит",m.result());
        rub(@"Изменение с учётом кредитов",m.change());rub(@"Государственный долг",e.debt());
        if(m.result()<0)note(@"Дефицит бюджета · расходы превышают доходы");
        if(m.revenue||m.expense){
            UIProgressView *ratio=[[UIProgressView alloc]initWithProgressViewStyle:UIProgressViewStyleDefault];
            ratio.progressTintColor=mint();ratio.trackTintColor=UIColor.systemOrangeColor;
            ratio.progress=float(m.revenue)/float(m.revenue+m.expense);
            place(financeBody,ratio,12,y+4,592,6);y+=15;note(@"Доходы • зелёный     Расходы • оранжевый");
        }
        if(!e.points.empty()){
            int n=std::min(30,int(e.points.size()));long long trend=0;
            for(int i=0;i<n;i++)trend+=e.points[e.points.size()-i-1].net+e.points[e.points.size()-i-1].construction;
            rub(@"Прогноз казны через 7 дней",e.cash+7*trend/n);
            rub(@"Прогноз казны через 30 дней",e.cash+30*trend/n);
            note([NSString stringWithFormat:@"Прогноз по среднему результату за %d дн. Без новой стройки и займов.",n]);
        }
        for(int i=0;i<37;i++)if(e.active(i)&&e.fund[i]<50)note([NSString stringWithFormat:@"Риск остановки · %@",str(ca::money::services[i])]);
        if(e.debt()>e.limit()*8/10&&e.debt())note(@"Высокая долговая нагрузка");
        if(e.cash<0&&!e.unlimited())note(@"Стройка ограничена. Измените ставки, расходы или проверьте лимит кредита.");
        note(@"Вкладки прокручиваются вбок. Во время управления финансами город на паузе.");
    }else if(financeTab==1){
        note(@"Налоги за текущий месяц");
        for(int i=0;i<6;i++)rub(str(ca::money::titles[i]),m.lines[i]);
        note(@"Остальные поступления и списания");
        for(int i=6;i<ca::money::ReasonCount;i++)if(m.lines[i]||i==ca::money::Maintenance||i==ca::money::PublicCare)
            rub(str(ca::money::titles[i]),m.lines[i]);
        int n=e.newBays(engine->trafficSim.net);
        if(n){
            action([NSString stringWithFormat:@"Разметить придорожные места · %d шт. · %lld ₽",n,n*e.bayCost()],2,10,601);y+=46;
        }
        slider(@"Стоянка · ₽ в сутки",571,e.council.parkingFee,0,120);
        row(@"Обслуживаемые парковочные места",[NSString stringWithFormat:@"%d",int(e.bays.size())]);
    }else if(financeTab==2){
        auto extended=[self button:@"Расширенные налоги и льготы" symbol:@"slider.horizontal.3" action:@selector(cityAction:) primary:NO];
        extended.tag=1046;place(financeBody,extended,12,y,596,42);y+=47;
        note(@"С доходов, стоимости жилья и выручки. Прогноз основан на накопленной базе.");
        for(int i=0;i<6;i++)slider(str(ca::money::titles[i]),i,e.rates[i],0,30);
    }else if(financeTab==3){
        note(@"Недофинансирование замедляет движение и снижает комфорт городского жилья.");
        for(int i=0;i<37;i++)if(e.active(i))slider(str(ca::money::services[i]),200+i,e.fund[i],0,150);
        row(@"Состояние дорог",[NSString stringWithFormat:@"%d%%",e.wear]);
        for(int i=1;i<14;i++)if(!e.active(i))row(str(ca::money::services[i]),@"Запланировано · 0 ₽");
    }else if(financeTab==4){
        row(e.cash<0?@"Экстренный кредит":@"Доступно в кредит",[NSString stringWithFormat:@"%lld ₽ · %d%% годовых",e.limit(),e.apr()],YES);
        int cap=int(e.limit()/10000);loanSize=std::min(loanSize,std::max(1,cap)*10000);
        if(cap>0){
            slider(@"Сумма займа",25,loanSize/10000,1,std::max(2,cap));slider(@"Срок",26,loanMonths,1,36);
            action(@"Получить кредит",1,12,599);y+=46;
        }
        note(@"Платёж каждые 30 дней. Проценты начисляются на остаток долга.");
        for(size_t i=0;i<e.loans.size();i++){
            auto &l=e.loans[i];
            row([NSString stringWithFormat:@"%@ · %lld ₽ · %d%%",date(l.opened*1440),l.borrowed,l.rate],l.left?[NSString stringWithFormat:@"Долг %lld ₽",l.left]:@"Погашен");
            if(l.left){
                row(@"Следующий платёж",[NSString stringWithFormat:@"%@ · %lld ₽",date(l.due*1440),l.part()+l.interest()]);
                action(@"Погасить досрочно",100+int(i),12,601);y+=46;
            }
        }
    }else if(financeTab==5){
        note(@"Рублей в сутки на получателя. Ноль отключает выплату. Выплаты идут при наличии денег.");
        NSArray *names=@[@"Жильё · на семью",@"Торговля",@"Промышленность",@"Офисы"];
        long long cost=0;
        for(int i=0;i<4;i++){slider(names[i],21+i,e.aid[i],0,500);cost+=e.aid[i]*(i==0?p.stats.families:0);}
        for(auto &it:e.firms)if(!p.places.at(it.first).closed){
            auto &b=engine->district.lots.at(it.first);cost+=e.aid[b.industrial()?2:b.office()?3:1];
        }
        rub(@"Оценка выплат в сутки",cost);financeBody.subviews.lastObject.tag=710;
    }else if(financeTab==6){
        auto &v=e.stats;
        note(@"Доходы с начала суток. В полночь показаны итоги дня. Накопления и цены на момент расчёта.");
        rub(@"Средняя зарплата до налога",v.pay);rub(@"Средний доход семьи",v.family);
        rub(@"Личные накопления в среднем",v.savings);rub(@"Средняя стоимость жилья",v.price);
        row(@"Безработица",[NSString stringWithFormat:@"%d%%",p.stats.unemployment()]);
        row(@"Прибыль / убыток / закрыты",[NSString stringWithFormat:@"%d / %d / %d",v.green,v.red,v.closed]);
        row(@"Банкротства за всё время",[NSString stringWithFormat:@"%d",e.failed]);
        NSArray *periods=@[@"Сутки",@"7 дней",@"30 дней",@"Месяц",@"Год",@"Вся история"];
        for(int j=0;j<6;j++){action(periods[j],10+j,10+(j%3)*202,197);if(j%3==2)y+=47;}
        int size=int(e.points.size()),limits[]={1,7,30,ca::life::calendar(e.day()).day,365,size},n=std::min(size,limits[graphPeriod]);
        long long inc=0,spent=0;for(int j=size-n;j<size;j++){inc+=e.points[j].revenue;spent+=e.points[j].expense;}
        note([NSString stringWithFormat:@"Факт · %@ · %d дн.",periods[graphPeriod],n]);
        rub(@"Доходы",inc);rub(@"Расходы",spent);rub(@"Результат",inc-spent);
        if(n<2)note(@"Для графиков нужны данные за два разных игровых дня.");
        for(int j=0;j<7&&n>=2;j++){
            auto value=[&](int i){auto &v=e.points[size-n+i];return j==0?v.cash:j==1?v.net:j==2?v.taxes:j==3?v.debt:j==4?v.wage:j==5?v.revenue:v.expense;};
            long long lo=value(0),hi=lo;
            for(int i=1;i<n;i++){lo=std::min(lo,value(i));hi=std::max(hi,value(i));}
            row((@[@"Казна",@"Результат дня",@"Налоги",@"Долг",@"Зарплата",@"Доходы",@"Расходы"])[j],[NSString stringWithFormat:@"%lld → %lld ₽",value(0),value(n-1)]);
            UIView *plot=[UIView new];plot.backgroundColor=[UIColor colorWithWhite:1 alpha:.06];
            place(financeBody,plot,12,y,600,66);y+=72;
            UIBezierPath *path=[UIBezierPath bezierPath];
            for(int i=0;i<n;i++){
                CGPoint point=CGPointMake(4.+592.*i/(n-1),61.-56.*(value(i)-lo)/std::max(1LL,hi-lo));
                if(i)[path addLineToPoint:point];else [path moveToPoint:point];
            }
            CAShapeLayer *stroke=[CAShapeLayer layer];stroke.path=path.CGPath;stroke.lineWidth=2;
            stroke.strokeColor=mint().CGColor;stroke.fillColor=UIColor.clearColor.CGColor;[plot.layer addSublayer:stroke];
        }
    }else if(financeTab==7){
        int size=int(e.ledger.size());
        note(@"Операции казны · однотипные налоги и выплаты объединяются за минуту.");
        if(!size)note(@"Операций пока нет.");
        historyPage=std::min(historyPage,std::max(0,(size-1)/32));
        if(size>32){
            action(@"Новее",40,12,290);action(@"Раньше",41,309,290);y+=46;
        }
        for(int i=32*historyPage;i<std::min(size,32*historyPage+32);i++){
            auto &r=e.ledger[i];
            row([NSString stringWithFormat:@"%@   %@",date(r.minute),str(ca::money::titles[r.reason])],[NSString stringWithFormat:@"%+lld ₽",r.amount]);
        }
    }else if(financeTab==8){
        NSArray *names=@[@"Обычная карта",@"Благосостояние",@"Цена жилья",@"Безработица",@"Активность бизнеса",@"Прибыльность"];
        note(@"Серый — без данных. Выберите здание на карте и нажмите «Отчёт» для отчёта.");
        for(int i=0;i<6;i++){action(names[i],20+i,12+305*(i%2),296);if(i%2)y+=48;}
    }else if(financeTab>=27){
#include "ServicePages.inc"
    }else if(financeTab>=21){
#include "UtilityPages.inc"
    }else if(financeTab>=10){
#include "Production.inc"
    }else{
        if(e.notes.empty())note(@"Экономических уведомлений пока нет.");
        for(auto n:e.notes)row(str(ca::money::messages[n.code]),date(n.minute));
    }
    financeBody.contentSize=CGSizeMake(625,y+12);
}
