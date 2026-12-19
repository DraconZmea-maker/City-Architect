-(void)buildPropertyPanel{
    inspectTap=[[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(inspectSite:)];
    inspectTap.delegate=self;[canvas addGestureRecognizer:inspectTap];
    propertyPanel=plate();[self.view addSubview:propertyPanel];
    propertyName=label(nil,18,UIFontWeightBold,mint());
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
    [self closeLife];
    CGFloat best=20;uint32_t hit=0;
    for(auto &pair:engine->visibleResidents()){
        auto rel=pair.first-camera.eye;
        float depth=ca::dot(rel,camera.forward);if(depth<=0)continue;
        CGFloat dx=(.5+.5*ca::dot(rel,camera.right)/(depth*camera.tx))*size.width-p.x;
        CGFloat dy=(.5-.5*ca::dot(rel,camera.up)/(depth*camera.ty))*size.height-p.y;
        CGFloat dist=hypot(dx,dy);if(dist<best){best=dist;hit=pair.second;}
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
    int stamp=int(a.phase)*1000+int(a.progress*100)+100*a.level;
    if(shownPhase==stamp)return;
    shownPhase=stamp;propertyPanel.hidden=NO;
    auto str=[](const char *v){return [NSString stringWithUTF8String:v];};
    propertyName.text=[NSString stringWithFormat:@"«%@» · %llu",str(ca::city::series[a.style]),(unsigned long long)(inspected%10000)];
    NSString *state=str(ca::city::phases[int(a.phase)]);
    if(!complete)state=[NSString stringWithFormat:@"%@ · %d%%",state,int(a.progress*100)];
    NSString *capacity=a.units(true)?[NSString stringWithFormat:@"Жильё до %d чел.",a.units(true)]:@"";
    if(a.units(false))capacity=[capacity stringByAppendingFormat:@"%@%d раб. мест",capacity.length?@" · ":@"До ",a.units(false)];
    auto cell=engine->zones.byKey.find(a.key);
    BOOL access=cell!=engine->zones.byKey.end()&&engine->zones.available(cell->second);
    propertyFacts.text=[NSString stringWithFormat:@"%@\n%@\nУровень %d / 5   ·   Этажей %d\nУчасток %d м²  ·  Подъезд %@\nПроектная вместимость\n%@\nСостояние здания %d%%",
        str(ca::city::types[a.kind].title),state,a.level,a.floors(),a.area(),access?@"есть":@"нет",capacity,a.condition];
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
    engine->district.demolish(engine->zones,inspected);[self dismissProperty];
}
