-(void)buildFlow{
    flowPanel=plate();[self.view addSubview:flowPanel];
    flowStats=label(nil,12,UIFontWeightSemibold,cloud());flowStats.numberOfLines=3;place(flowPanel,flowStats,12,4,480,49);
    flowHint=label(nil,12,UIFontWeightMedium,mint());place(flowPanel,flowHint,12,77,580,25);
    NSArray *titles=@[@"Свободно",@"Умеренно",@"Плотно",@"Пробка"];
    NSArray *colors=@[mint(),UIColor.systemYellowColor,UIColor.systemOrangeColor,UIColor.systemRedColor];
    for(int i=0;i<4;i++)place(flowPanel,label([@"●  " stringByAppendingString:titles[i]],12,UIFontWeightBold,colors[i]),12+i*116,53,112,26);
    place(flowPanel,[self button:nil symbol:@"slider.horizontal.3" action:@selector(trafficSettings) primary:NO],499,9,46,46);
    place(flowPanel,[self button:nil symbol:@"chevron.down" action:@selector(closeExtra) primary:YES],551,9,46,46);
    flowSettings=plate();flowSettings.hidden=YES;[self.view addSubview:flowSettings];
    place(flowSettings,label(@"Транспорт и пешеходы",20,UIFontWeightBold,cloud()),14,5,376,39);
    auto &p=engine->trafficSim.settings;
    NSArray *values=[NSUserDefaults.standardUserDefaults arrayForKey:@"mobility6"];
    if(values.count==10){
        p.cars=[values[0] intValue];p.people=[values[1] intValue];p.parked=[values[2] intValue];
        p.carRange=[values[3] intValue];p.walkRange=[values[4] intValue];
        p.vehicles=[values[5] intValue];p.humans=[values[6] intValue];
        p.animate=[values[7] boolValue];p.automatic=[values[8] boolValue];p.mode=[values[9] intValue];
    }
    NSArray *names=@[@"Автомобили",@"Пешеходы",@"На парковках",@"Дальность авто",@"Дальность людей"];
    int vals[]={p.cars,p.people,p.parked,p.carRange,p.walkRange};
    flowValues=[NSMutableArray array];
    for(int i=0;i<5;i++){
        CGFloat y=46+37*i;
        place(flowSettings,label(names[i],13,UIFontWeightMedium,cloud()),12,y,116,34);
        UISlider *s=[UISlider new];s.minimumValue=i==0?10:i<3?0:60;s.maximumValue=i<3?100:i==3?1600:900;
        s.value=vals[i];s.tag=i;s.minimumTrackTintColor=mint();
        [s addTarget:self action:@selector(flowValue:) forControlEvents:UIControlEventValueChanged];place(flowSettings,s,128,y,109,34);
        UILabel *v=label([NSString stringWithFormat:@"%d %@",vals[i],i<3?@"%":@"м"],12,UIFontWeightSemibold,mint());
        v.textAlignment=NSTextAlignmentRight;place(flowSettings,v,239,y,51,34);[flowValues addObject:v];
    }
    for(int i=0;i<3;i++){
        NSArray *items=i==2?@[@"Экономный",@"Баланс",@"Реалистичный",@"Максимум"]:@[@"Низкая",@"Средняя",@"Высокая"];
        UISegmentedControl *seg=[[UISegmentedControl alloc] initWithItems:items];
        seg.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;seg.selectedSegmentIndex=i==0?p.vehicles:i==1?p.humans:p.mode;
        seg.tag=i+5;[seg addTarget:self action:@selector(flowDetail:) forControlEvents:UIControlEventValueChanged];
        if(i==2){
            place(flowSettings,label(@"Сложность симуляции",13,UIFontWeightMedium,mint()),14,244,270,23);
            place(flowSettings,seg,13,271,530,41);
        }else{
            place(flowSettings,label(i?@"Детализация людей":@"Детализация авто",12,UIFontWeightMedium,mint()),306,40+i*58,231,21);
            place(flowSettings,seg,304,62+i*58,240,32);
        }
    }
    for(int i=0;i<2;i++){
        UISwitch *sw=[UISwitch new];sw.tag=i;sw.on=i?p.automatic:p.animate;
        [sw addTarget:self action:@selector(flowToggle:) forControlEvents:UIControlEventValueChanged];
        place(flowSettings,label(i?@"Автоплотность по FPS":@"Анимация людей",13,UIFontWeightMedium,cloud()),306,164+i*36,183,34);
        place(flowSettings,sw,492,165+i*36,51,32);
    }
    place(flowSettings,[self button:@"Готово" symbol:@"checkmark" action:@selector(saveFlow) primary:YES],414,5,130,38);
}
-(void)flowValue:(UISlider*)s{
    auto &p=engine->trafficSim.settings;
    int *items[]={&p.cars,&p.people,&p.parked,&p.carRange,&p.walkRange};
    int v=int(lroundf(s.value));*items[s.tag]=v;
    flowValues[s.tag].text=[NSString stringWithFormat:@"%d %@",v,s.tag<3?@"%":@"м"];
    [self persistFlow];
}
-(void)flowDetail:(UISegmentedControl*)s{
    auto &p=engine->trafficSim.settings;
    int *items[]={&p.vehicles,&p.humans,&p.mode};*items[s.tag-5]=int(s.selectedSegmentIndex);[self persistFlow];
}
-(void)flowToggle:(UISwitch*)s{
    auto &p=engine->trafficSim.settings;
    if(s.tag)p.automatic=s.on;else p.animate=s.on;
    [self persistFlow];
}
-(void)persistFlow{
    auto &p=engine->trafficSim.settings;
    [NSUserDefaults.standardUserDefaults setObject:@[@(p.cars),@(p.people),@(p.parked),@(p.carRange),@(p.walkRange),@(p.vehicles),@(p.humans),@(p.animate),@(p.automatic),@(p.mode)] forKey:@"mobility6"];
}
-(void)saveFlow{flowSettings.hidden=YES;[self syncPanels];}
-(void)trafficSettings{flowSettings.hidden=NO;[self syncPanels];[self.view bringSubviewToFront:flowSettings];}
-(void)openFlow{
    engine->stopMap=false;engine->trafficMap=true;[self syncPanels];[self.view bringSubviewToFront:flowPanel];
    flowHint.text=@"Коснитесь перекрёстка или дороги для настройки светофора";
    [self updateFlow];
}
-(void)updateFlow{
    auto &sim=engine->trafficSim;auto &st=sim.stats;
    if(engine->stopMap)flowHint.text=[NSString stringWithFormat:@"Задержка от 8 с · %u авто · красный — частые остановки",sim.blockedCount];
    int waiting=0,reserved=0;
    for(auto &n:sim.net.nodes)waiting+=n.waiting;
    for(auto &spot:sim.net.spaces)reserved+=spot.owner!=0;
    int trucks=0;float heat=0;
    for(auto &a:sim.agents)trucks+=a.freight&&a.step!=ca::traffic::Done;
    for(float v:sim.net.heat)heat+=v;
    int cars=st.moving+engine->population.distantCars,walks=st.walking+engine->population.distantWalks;
    flowStats.text=[NSString stringWithFormat:@"Всего %d · едут %d · идут %d · стоят %d · грузовые %d\nВ кадре %d авто + %d пеш. + %d на стоянке · заданий %zu\nСеть %.0f%% · %.1f км/ч · ждут %d · свободно %d/%zu",
        cars+walks+st.parked,cars,walks,st.parked,trucks,st.drawCars,st.drawPeople,st.drawParked,
        engine->industry.orders.size(),heat*100/std::max<size_t>(1,sim.net.heat.size()),st.kmh,waiting,int(sim.net.spaces.size())-reserved,sim.net.spaces.size()];
}
