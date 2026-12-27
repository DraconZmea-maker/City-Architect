-(void)showMeterForSite{
    if(engine->district.lots.count(inspected)){utilityKey=inspected;[self utilityPage:26];}
}
-(void)buildPropertyPanel{
    inspectTap=[[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(inspectSite:)];
    inspectTap.delegate=self;[canvas addGestureRecognizer:inspectTap];
    propertyPanel=plate();[self.view addSubview:propertyPanel];
    propertyName=label(nil,18,UIFontWeightBold,mint());
    propertyName.userInteractionEnabled=YES;
    propertyName.accessibilityHint=@"Расход и обеспеченность здания";
    [propertyName addGestureRecognizer:[[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(showMeterForSite)]];
    propertyFacts=label(nil,14,UIFontWeightMedium,cloud());propertyFacts.numberOfLines=8;
    place(propertyPanel,propertyName,14,9,206,34);
    place(propertyPanel,[self button:nil symbol:@"xmark" action:@selector(dismissProperty) primary:NO],226,6,44,44);
    place(propertyPanel,propertyFacts,14,44,254,142);
    removeButton=[self button:@"Снос" symbol:@"trash" action:@selector(removeSite) primary:NO];
    upgradeButton=[self button:@"Улучшить" symbol:@"arrow.up" action:@selector(upgradeSite) primary:YES];
    place(propertyPanel,removeButton,10,191,106,44);
    place(propertyPanel,upgradeButton,123,191,145,44);
    residentList=[self button:@"Отчёт" symbol:@"person.2.fill" action:@selector(openRoster) primary:NO];
    place(propertyPanel,residentList,135,6,88,40);
    propertyName.frame=CGRectMake(12,9,117,34);
    propertyPanel.hidden=YES;
}
-(void)dismissProperty{
    propertyPanel.hidden=YES;inspected=0;shownPhase=-1;
}
-(void)inspectSite:(UITapGestureRecognizer*)sender{
    if(inMenu||editingRoads||zoningUI||!guide.hidden)return;
    CGSize size=canvas.bounds.size;CGPoint p=[sender locationInView:canvas];
    auto camera=engine->camera.frame(engine->surface,size.width/size.height);
    if(cityTool){auto point=ca::road::pick(engine->surface,camera,p.x/size.width,p.y/size.height,.29f);if(point)[self markCity:*point];return;}
    [self closeLife];
    CGFloat best=20;uint32_t hit=0;
    for(auto &pair:engine->visibleResidents()){
        auto rel=pair.first-camera.eye;
        float depth=ca::dot(rel,camera.forward);if(depth<=0)continue;
        CGFloat dx=(.5+.5*ca::dot(rel,camera.right)/(depth*camera.tx))*size.width-p.x;
        CGFloat dy=(.5-.5*ca::dot(rel,camera.up)/(depth*camera.ty))*size.height-p.y;
        CGFloat dist=hypot(dx,dy);if(dist<best){best=dist;hit=pair.second;}
    }
    uint32_t freight=0;
    for(auto &pair:engine->visibleFreight()){
        auto rel=pair.first-camera.eye;float z=ca::dot(rel,camera.forward);if(z<=0)continue;
        CGFloat dx=(.5+.5*ca::dot(rel,camera.right)/(z*camera.tx))*size.width-p.x;
        CGFloat dy=(.5-.5*ca::dot(rel,camera.up)/(z*camera.ty))*size.height-p.y;
        CGFloat dist=hypot(dx,dy);if(dist<best){freight=pair.second;best=dist;}
    }
    uint32_t unit=0;
    for(auto &pair:engine->visibleUnits()){
        auto rel=pair.first-camera.eye;float z=ca::dot(rel,camera.forward);if(z<=0)continue;
        CGFloat dx=(.5+.5*ca::dot(rel,camera.right)/(z*camera.tx))*size.width-p.x;
        CGFloat dy=(.5-.5*ca::dot(rel,camera.up)/(z*camera.ty))*size.height-p.y;
        CGFloat dist=hypot(dx,dy);if(dist<best){unit=pair.second;best=dist;}
    }
    auto &srv=engine->response;
    if(unit&&srv.units.count(unit)&&srv.posts.count(srv.units.at(unit).base)){
        auto v=srv.units.at(unit);auto &post=srv.posts.at(v.base);
        NSString *title=[NSString stringWithFormat:@"%@ №%u",CAString(ca::civic::vehicles[v.model]),unit];
        NSString *msg=[NSString stringWithFormat:@"%@ · %@\nВызов №%u · цель №%llu\nСостояние %.0f%% · в пути ещё ~%d мин.",CAString(ca::civic::catalog[post.type].name),CAString(ca::civic::stages[v.stage]),v.call,(unsigned long long)(v.target%10000),v.condition,std::max(0,v.due-engine->population.minute)];
        [self confirmMoney:title detail:msg run:^{self->followTruck=0;self->followUnit=unit;self->engine->target.distance=65;}];return;
    }
    if(freight&&engine->industry.orders.count(freight)){
        auto job=engine->industry.orders.at(freight);
        auto address=[](uint64_t key){return key?[NSString stringWithFormat:@"№%llu",(unsigned long long)(key%10000)]:@"Внешний рынок";};
        NSString *title=[NSString stringWithFormat:@"%@ · рейс %u",CAString(ca::trade::trucks[job.rig]),freight];
        NSString *msg=[NSString stringWithFormat:@"%@ → %@\n%@ · %d / %d ед.\n%@ · прогноз %d мин.\nПеревозка %lld ₽",address(job.from),address(job.to),CAString(ca::trade::names[job.good]),job.phase==ca::trade::Load?0:job.n,ca::trade::payload[job.rig],CAString(ca::trade::stages[job.phase]),std::max(0,job.eta-engine->population.minute),job.fee];
        UIAlertController *alert=[UIAlertController alertControllerWithTitle:title message:msg preferredStyle:UIAlertControllerStyleAlert];
        [alert addAction:[UIAlertAction actionWithTitle:@"Следить" style:UIAlertActionStyleDefault handler:^(UIAlertAction *action){
            self->followTruck=freight;self->engine->target.distance=65;
        }]];
        [alert addAction:[UIAlertAction actionWithTitle:@"Закрыть" style:UIAlertActionStyleCancel handler:nil]];
        [self presentViewController:alert animated:YES completion:nil];return;
    }
    if(hit&&engine->population.alive(hit)){[self showPerson:hit];return;}
    inspected=engine->district.pick(camera,p.x/size.width,p.y/size.height,engine->surface);
    shownPhase=-1;[self refreshProperty];
}
-(void)refreshProperty{
    auto &district=engine->district;
    auto found=district.lots.find(inspected);
    if(found==district.lots.end()){[self dismissProperty];return;}
    const auto &a=found->second;
    BOOL complete=a.phase==ca::city::Phase::Ready;
    residentList.enabled=complete&&engine->population.places.count(inspected);
    upgradeButton.enabled=complete&&a.level<5&&district.active.size()<district.limit;
    if(a.design.civic>=0&&complete){
        postKey=inspected;[self utilityPage:31];return;
    }
    if(a.design.plant>=0&&complete){
        utilityKey=inspected;financeTab=26;[self openFinance];return;
    }
    int stamp=(a.roadUID?0:10000)+int(a.phase)*1000+int(a.progress*100)+100*a.level;
    if(complete)stamp+=20000*((engine->networks.last+1)%10000);
    if(shownPhase==stamp&&!a.design.parking)return;
    shownPhase=stamp;propertyPanel.hidden=NO;[self hidePins];
    auto str=[](const char *v){return [NSString stringWithUTF8String:v];};
    propertyName.text=[NSString stringWithFormat:@"«%@» · %llu",str(ca::city::series[a.style]),(unsigned long long)(inspected%10000)];
    if(a.design.project>=0)propertyName.text=str(ca::metro::list[a.design.project].name);
    if(a.design.civic>=0)propertyName.text=str(ca::civic::catalog[a.design.civic].name);
    if(a.design.plant>=0)propertyName.text=str(ca::utility::catalog[a.design.plant].title);
    if(a.design.parking)propertyName.text=str(ca::city::parkingNames[a.design.parking]);
    if(a.production.recipe>=0)propertyName.text=str(ca::trade::recipes[a.production.recipe].title);
    NSString *state=str(ca::city::phases[int(a.phase)]);
    if(!complete)state=[NSString stringWithFormat:@"%@ · %d%%",state,int(a.progress*100)];
    NSString *capacity=a.units(true)?[NSString stringWithFormat:@"Жильё до %d чел.",a.units(true)]:@"";
    if(a.units(false))capacity=[capacity stringByAppendingFormat:@"%@%d раб. мест",capacity.length?@" · ":@"До ",a.units(false)];
    if(complete){
        int inside=0;for(auto &person:engine->population.people)inside+=person.id&&!person.moving&&person.where==inspected;
        capacity=[capacity stringByAppendingFormat:@" · Внутри %d",inside];
    }
    BOOL access=a.roadUID!=0;
    if(a.design.parking){
        int total=0,assigned=0,present=0;
        for(auto &slot:engine->trafficSim.net.spaces)if(slot.entry.site==a.key){
            ++total;assigned+=slot.owner!=0;
        }
        for(auto &v:engine->trafficSim.agents)if(v.step==ca::traffic::Parked&&v.goal.site==a.key)++present;
        capacity=[NSString stringWithFormat:@"Свободно %d · занято %d · резерв %d",total-assigned,present,assigned-present];
        upgradeButton.enabled=NO;
    }
    if(complete&&!a.design.parking){
        auto &m=a.meter;
        state=[NSString stringWithFormat:@"%@ · ⚡ %.0f%% · 💧 %.0f%% · ◉ %.0f%%",CAString(engine->networks.warning(a,engine->population,engine->economy)),100*m.ratio(0),100*m.ratio(1),100*m.ratio(2)];
        propertyFacts.text=[NSString stringWithFormat:@"%@ · ур. %d · %d этаж. · %d м²\n%@\n%@\n⚡ %.1f / %.1f кВт · %lld ₽\n💧 %.2f / %.2f м³/ч · %lld ₽\n◉ %.2f / %.2f м³/ч · %lld ₽\nСостояние %d%% · качество воды %.0f%%",str(ca::city::types[a.kind].title),a.level,a.floors(),a.area(),capacity,state,m.got[0],m.need[0],m.bill[0],m.got[1],m.need[1],m.bill[1],m.got[2],m.need[2],m.bill[2],a.condition,m.got[1]>0?100*m.quality:0];
        auto demand=a.demand();
        if(!demand.water&&!demand.sewer){
            NSString *power=demand.power?[NSString stringWithFormat:@"Электричество · %.1f / %.1f кВт",m.got[0],m.need[0]]:@"Электричество не требуется";
            propertyFacts.text=[NSString stringWithFormat:@"%@\n%@\nВода и канализация не требуются\nСостояние %d%%",capacity,power,a.condition];
        }
        if((a.home()||ca::metro::generationOf(a.design.project))&&engine->growth.sites.count(a.key)){
            auto &link=engine->growth.sites.at(a.key);
            if(ca::metro::generationOf(a.design.project)){
                propertyFacts.text=[propertyFacts.text stringByAppendingFormat:@"\n%@ · радиус %d м · %d абон.",str(ca::metro::linkIssues[link.connectionIssue]),ca::metro::radius(a.design.project),link.load];
                return;
            }
            propertyFacts.text=[propertyFacts.text stringByAppendingFormat:@"\n%@ · %d%%",link.signal>=75?@"Отличный сигнал":link.signal>=40?@"Хороший сигнал":link.signal?@"Слабый сигнал":@"Нет сигнала",link.signal];
            propertyFacts.text=[propertyFacts.text stringByAppendingFormat:@"\nИнтернет · %@ · %d Мбит/с",str(ca::metro::linkIssues[link.connectionIssue]),link.speed];
        }
        if(engine->economy.firms.count(a.key)&&a.industrial()){
            auto &firm=engine->economy.firms.at(a.key);
            auto &v=firm.current;
            propertyFacts.text=[NSString stringWithFormat:@"%@ · %@\n%@\nВыручка %lld ₽ · затраты %lld ₽\nЗарплата %lld · закупки %lld\nУход %lld · налоги %lld\nПрибыль %lld ₽ · вчера %lld ₽\nБаланс %lld ₽",str(ca::city::types[a.kind].title),a.municipal?@"Город":@"Частное",state,v.sales,v.cost(),v.payroll,v.supplies,v.care,v.tax,v.profit(),firm.last.profit(),firm.cash];
        }
        return;
    }
    propertyFacts.text=[NSString stringWithFormat:@"%@\n%@\nУровень %d / 5   ·   Этажей %d\nУчасток %d м²  ·  Подъезд %@\nПроектная вместимость\n%@\nСостояние здания %d%%",
        a.design.project>=0?str(ca::metro::sections[ca::metro::list[a.design.project].group]):a.design.parking?@"Городская парковка":str(ca::city::types[a.kind].title),state,a.level,a.floors(),a.area(),access?@"есть":@"⚠ потерян",capacity,a.condition];
}
-(void)upgradeSite{
    if(!engine->district.lots.count(inspected))return;
    auto &a=engine->district.lots.at(inspected);auto q=engine->economy.quote(a);
    auto improved=a;++improved.level;
    q.price/=5;q.upkeep=engine->economy.quote(improved).upkeep;
    NSString *details=a.municipal?[self moneyQuote:q]:@"Расходы оплатит частный застройщик";
    uint64_t key=inspected;
    [self confirmMoney:[NSString stringWithFormat:@"Улучшение · %lld ₽",q.price] detail:details run:^{
        if(self->engine->economy.upgrade(self->engine->district,self->engine->zones,key)){
            self->shownPhase=-1;[self refreshProperty];
        }
    }];
}
-(void)removeSite{
    auto &w=*engine;
    if([self protectStop:inspected])return;
    if(w.district.demolish(w.zones,inspected)){
        for(auto it=w.industry.orders.begin();it!=w.industry.orders.end();){
            auto job=(it++)->second;
            if(job.from==inspected||job.to==inspected)w.industry.release(job,false,w.economy,w.population,w.district,w.trafficSim);
        }
        w.district.reconcile(w.surface,w.zones,&w.editor.graph);
        w.trafficSim.updatePorts(w.editor.graph,w.zones,w.district);
        w.population.sync(w.trafficSim,w.district);w.economy.sync(w.population,w.district,w.trafficSim);
        w.industry.sync(w.economy,w.trafficSim);
    }
    [self dismissProperty];
}
