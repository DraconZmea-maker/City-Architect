-(void)buildLibrary{
    buildEntry=[self button:@"Здания" symbol:@"building.2.fill" action:@selector(openLibrary) primary:YES];
    flowEntry=[self button:@"Трафик" symbol:@"car.fill" action:@selector(openFlow) primary:YES];
    swapEditor.titleLabel.numberOfLines=1;swapEditor.titleLabel.adjustsFontSizeToFitWidth=YES;
    for(UIButton *b in @[roadEntry,zoneEntry,buildEntry,flowEntry]){
        UIButtonConfiguration *cfg=b.configuration;
        cfg.attributedTitle=[[NSAttributedString alloc] initWithString:cfg.title attributes:@{NSFontAttributeName:[UIFont systemFontOfSize:13 weight:UIFontWeightBold]}];
        cfg.imagePlacement=NSDirectionalRectEdgeTop;cfg.imagePadding=2;
        cfg.preferredSymbolConfigurationForImage=[UIImageSymbolConfiguration configurationWithPointSize:16 weight:UIImageSymbolWeightMedium];
        b.configuration=cfg;b.titleLabel.numberOfLines=1;b.titleLabel.adjustsFontSizeToFitWidth=YES;
        [self.view addSubview:b];
    }
    [self configureShelf];
    modelDetail=plate();[self.view addSubview:modelDetail];
    modelTitle=label(nil,17,UIFontWeightBold,mint());modelTitle.numberOfLines=2;
    place(modelDetail,modelTitle,11,4,155,48);
    place(modelDetail,[self button:nil symbol:@"xmark" action:@selector(closeExtra) primary:NO],166,5,42,42);
    modelInfo=label(nil,12,UIFontWeightMedium,cloud());modelInfo.numberOfLines=10;place(modelDetail,modelInfo,11,48,196,149);
    toneControl=[[UISegmentedControl alloc] initWithItems:@[@"База",@"Кирп.",@"Свет.",@"Син.",@"Сер."]];
    toneControl.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;toneControl.selectedSegmentIndex=0;
    [toneControl addTarget:self action:@selector(setTone:) forControlEvents:UIControlEventValueChanged];place(modelDetail,toneControl,7,201,202,34);
    place(modelDetail,paintChoice=[self button:@"По зоне" symbol:@"square.grid.3x3.fill" action:@selector(paintModel) primary:NO],7,244,202,40);
    place(modelDetail,placeChoice=[self button:@"Вручную" symbol:@"hand.tap.fill" action:@selector(placeModel) primary:YES],7,289,202,43);
    galleryHint=label(@"Поворот пальцем · Масштаб двумя",13,UIFontWeightMedium,cloud());
    galleryHint.textAlignment=NSTextAlignmentCenter;[self.view addSubview:galleryHint];
    placePanel=plate();[self.view addSubview:placePanel];
    placeHint=label(nil,15,UIFontWeightSemibold,cloud());placeHint.numberOfLines=2;place(placePanel,placeHint,13,4,270,54);
    NSArray *icons=@[@"books.vertical",@"rotate.right",@"paintpalette",@"xmark",@"checkmark"];
    NSArray *names=@[@"Каталог",@"Повернуть",@"Цвет",@"Отмена",@"Построить"];
    for(int i=0;i<5;i++){
        UIButton *b=[self button:nil symbol:icons[i] action:@selector(siteAction:) primary:i==4];b.tag=i;b.accessibilityLabel=names[i];
        place(placePanel,b,289+50*i,8,46,46);if(i==4)placeConfirm=b;
    }
    extraTap=[[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(extraPoint:)];
    extraTap.delegate=self;[canvas addGestureRecognizer:extraTap];extraTap.enabled=NO;
    [self buildFlow];[self buildUtilities];
    servicesEntry=[self button:@"Rift" symbol:nil action:@selector(openRift) primary:YES];
    UIGraphicsImageRenderer *logo=[[UIGraphicsImageRenderer alloc]initWithSize:CGSizeMake(24,24)];
    UIImage *mark=[logo imageWithActions:^(UIGraphicsImageRendererContext *ctx){
        UIBezierPath *path=[UIBezierPath bezierPath];
        [path moveToPoint:CGPointMake(3,22)];[path addLineToPoint:CGPointMake(6,3)];[path addLineToPoint:CGPointMake(17,3)];
        [path addCurveToPoint:CGPointMake(15,13) controlPoint1:CGPointMake(24,3) controlPoint2:CGPointMake(22,13)];
        [path addLineToPoint:CGPointMake(10,13)];[path addLineToPoint:CGPointMake(19,22)];
        path.lineWidth=3.6;path.lineJoinStyle=kCGLineJoinRound;[UIColor.whiteColor setStroke];[path stroke];
    }];
    UIButtonConfiguration *logoConfig=servicesEntry.configuration;logoConfig.image=[mark imageWithRenderingMode:UIImageRenderingModeAlwaysTemplate];servicesEntry.configuration=logoConfig;
    [self.view addSubview:servicesEntry];
    riftCount=label(nil,11,UIFontWeightBold,UIColor.whiteColor);riftCount.textAlignment=NSTextAlignmentCenter;
    riftCount.backgroundColor=UIColor.systemRedColor;riftCount.layer.cornerRadius=9;riftCount.clipsToBounds=YES;riftCount.hidden=YES;
    place(servicesEntry,riftCount,0,-4,25,18);
}
-(void)layoutExtras:(CGRect)s{
    CGFloat cx=CGRectGetMidX(s),bot=CGRectGetMaxY(s)-6;
    CGFloat step=MIN(93.,(s.size.width-355)/6);
    NSArray<UIButton*> *items=@[roadEntry,zoneEntry,buildEntry,flowEntry,utilityEntry,servicesEntry];
    utilityPanel.frame=CGRectMake(cx-302,bot-65,604,65);
    for(int i=0;i<6;i++){
        UIButton *b=items[i];UIButtonConfiguration *cfg=b.configuration;
        cfg.imagePlacement=NSDirectionalRectEdgeTop;cfg.imagePadding=3;
        cfg.preferredSymbolConfigurationForImage=[UIImageSymbolConfiguration configurationWithPointSize:17 weight:UIImageSymbolWeightSemibold];
        cfg.titleLineBreakMode=NSLineBreakByClipping;
        cfg.contentInsets=NSDirectionalEdgeInsetsMake(2,1,2,1);
        cfg.attributedTitle=[[NSAttributedString alloc]initWithString:cfg.title?:@"" attributes:@{NSFontAttributeName:[UIFont systemFontOfSize:12 weight:UIFontWeightSemibold]}];
        b.configuration=cfg;b.titleLabel.numberOfLines=1;b.titleLabel.minimumScaleFactor=.72;
        b.titleLabel.adjustsFontSizeToFitWidth=YES;
        b.frame=CGRectMake(s.origin.x+142+i*step,bot-54,step-4,54);
    }
    distanceText.frame=CGRectMake(s.origin.x+6,bot-47,129,40);
    CGFloat left=s.origin.x+5;
    CGFloat shrink=MIN(1.,(s.size.height-112)/340.);
    modelDetail.bounds=CGRectMake(0,0,216,340);
    modelDetail.center=CGPointMake(CGRectGetMaxX(s)-113*shrink,s.origin.y+171*shrink+2);
    modelDetail.transform=CGAffineTransformMakeScale(shrink,shrink);
    CGFloat barScale=MIN(1.,(s.size.width-224*shrink-12)/682.);
    shelfBar.bounds=CGRectMake(0,0,682,46);shelfBar.center=CGPointMake(left+341*barScale,s.origin.y+24);
    shelfBar.transform=CGAffineTransformMakeScale(barScale,barScale);
    modelList.frame=CGRectMake(left,bot-101,s.size.width-10,101);
    galleryHint.frame=CGRectMake(left+6,bot-127,275,23);
    placePanel.frame=CGRectMake(cx-272,bot-62,544,62);
    flowPanel.frame=CGRectMake(cx-304,bot-108,608,108);
    flowSettings.frame=CGRectMake(cx-278,CGRectGetMidY(s)-162,556,324);
}
-(void)syncExtra{
    BOOL off=inMenu||!settings.hidden;
    BOOL show=engine->gallery,placeMode=engine->placement.active,flow=engine->trafficMap;
    BOOL wiring=engine->networks.tool>=0;
    BOOL extra=show||placeMode||flow||wiring;
    servicesEntry.hidden=utilityEntry.hidden=off||roadEntry.hidden||extra;utilityPanel.hidden=off||!wiring;
    buildEntry.hidden=flowEntry.hidden=roadEntry.hidden||extra;
    shelfBar.hidden=modelList.hidden=modelDetail.hidden=galleryHint.hidden=off||!show;
    placePanel.hidden=off||!placeMode;flowPanel.hidden=off||!flow||!flowSettings.hidden;
    if(extra){
        roadEntry.hidden=zoneEntry.hidden=distanceText.hidden=tools.hidden=YES;
        inspectTap.enabled=NO;
        if(show||!flowSettings.hidden)hud.hidden=timePanel.hidden=YES;
    }
    extraTap.enabled=!off&&(placeMode||flow||wiring)&&flowSettings.hidden;
    canvas.userInteractionEnabled=!off&&flowSettings.hidden;
}
-(void)closeExtra{
    if(engine->grading){engine->grading=false;engine->earth.clear();engine->previewEarth();}
    [self endTyping];
    engine->networks.tool=-1;engine->networks.resetTool();
    engine->gallery=engine->placement.active=engine->trafficMap=false;
    flowSettings.hidden=YES;[self syncPanels];
}
-(void)openLibrary{
    engine->placement.active=false;engine->gallery=true;
    [self syncPanels];[self applyShelf];[self describeModel];
}
-(void)setTone:(UISegmentedControl*)sender{
    engine->placement.choice.tone=int(sender.selectedSegmentIndex);[self describeModel];
}
-(void)describeModel{
    auto a=engine->placement.sample();engine->refreshPreview();
    auto str=[](const char *v){return [NSString stringWithUTF8String:v];};
    modelTitle.text=[NSString stringWithFormat:@"%@ «%@»",str(ca::city::types[a.kind].title),str(ca::city::series[a.style])];
    if(a.design.arcade)modelTitle.text=[modelTitle.text stringByAppendingString:@" · Аркада"];
    if(a.design.project>=0)modelTitle.text=str(ca::metro::list[a.design.project].name);
    if(a.design.civic>=0)modelTitle.text=str(ca::civic::catalog[a.design.civic].name);
    if(a.design.plant>=0)modelTitle.text=str(ca::utility::catalog[a.design.plant].title);
    if(a.design.parking)modelTitle.text=str(ca::city::parkingNames[a.design.parking]);
    if(a.design.recipe>=0)modelTitle.text=str(ca::trade::recipes[a.design.recipe].title);
    NSString *capacity=a.units(true)?[NSString stringWithFormat:@"%d кв. · до %d чел.",a.home()?1:(a.units(true)+2)/3,a.units(true)]:@"";
    if(a.units(false))capacity=[capacity stringByAppendingFormat:@"%@До %d рабочих мест",capacity.length?@"\n":@"",a.units(false)];
    modelInfo.text=[NSString stringWithFormat:@"%@\n%d × %d м  ·  %d этаж.\nУровень 1 / 5\n%@",a.design.parking?@"Городская парковка":str(ca::zone::catalog[int(a.use)].name),int(a.width),int(a.depth),a.floors(),capacity];
    if(a.design.project>=0){
        auto &spec=ca::metro::list[a.design.project];
        modelInfo.text=[NSString stringWithFormat:@"%@ · ур. %d\n%d × %d м · мест работы %d\n%@ · %d",
            str(ca::metro::sections[spec.group]),spec.level,int(a.width),int(a.depth),spec.jobs,
            spec.group==ca::metro::Radio?@"Мбит/с":ca::metro::depot(a.design.project)?@"Парк":spec.group==ca::metro::Compute?@"Вычисления":@"Вместимость",spec.capacity];
    }
    auto quote=engine->economy.quote(a);
    modelInfo.text=[modelInfo.text stringByAppendingFormat:@"\n%lld ₽ · %lld ₽/мес.\nПарковка на участке · %d",quote.price,quote.upkeep,a.bays()];
    auto &bank=engine->economy;int level=bank.required(a);
    BOOL unlock=bank.open(level);
    if(a.design.civic>=0){
        auto &v=ca::civic::catalog[a.design.civic];
        modelInfo.text=[NSString stringWithFormat:@"%@ · %d × %d м\n%d сотрудников · %d машин\n%lld ₽ · %lld ₽/мес.",CAString(ca::civic::names[v.branch]),int(a.width),int(a.depth),v.jobs,v.fleet,quote.price,quote.upkeep];
    }
    if(a.design.recipe>=0){
        auto &v=ca::trade::recipes[a.design.recipe];
        if(v.product>=0)modelInfo.text=[modelInfo.text stringByAppendingFormat:@"\n%@ · %d ед. за %d мин",CAString(ca::trade::names[v.product]),v.output,v.minutes];
    }
    if(!unlock){
        int need=ca::metro::thresholds[level-1],pop=engine->population.activeCount;
        modelInfo.text=[NSString stringWithFormat:@"🔒 Нужен уровень %d · сейчас %d\nНаселение %d из %d\nОсталось %d жителей\n%lld ₽ · %lld ₽/мес.",level,bank.level,pop,need,std::max(0,need-pop),quote.price,quote.upkeep];
    }
    placeChoice.enabled=unlock;
    paintChoice.enabled=unlock&&a.design.project<0&&a.design.civic<0&&a.design.plant<0&&!a.design.parking;
    [modelList reloadData];
    toneControl.selectedSegmentIndex=a.design.tone;
}
-(void)paintModel{
    if(engine->placement.choice.project>=0||engine->placement.choice.civic>=0||engine->placement.choice.plant>=0||engine->placement.choice.parking){[self placeModel];return;}
    auto &z=engine->zones;z.selectTool(ca::zone::Single);
    z.setUse(engine->placement.sample().use);z.selected=engine->placement.choice;
    z.selected.rotation=0;z.selected.anchor=0;
    [self closeExtra];[self toggleZones];
}
-(void)placeModel{
    [self endTyping];auto &a=engine->placement;a.active=true;a.pointed=a.valid=false;a.choice.rotation=0;
    a.reason="Коснитесь участка. Для переноса коснитесь другого места";
    if(!engine->zones.show)engine->zones.toggleGrid();
    engine->gallery=false;[self syncPanels];[self updatePlacement];
}
-(void)updatePlacement{
    auto &a=engine->placement;placeHint.text=[NSString stringWithUTF8String:a.reason];
    placeHint.textColor=!a.pointed?cloud():a.valid?mint():[UIColor systemOrangeColor];
    if(ca::metro::publicSite(a.choice.project)||a.choice.parking||a.choice.civic>=0||a.choice.plant>=0)payerButton.hidden=YES;
    if(a.valid&&(a.choice.plant==ca::utility::Well||ca::utility::bore(a.choice.plant))&&engine->networks.terrain[ca::utility::cell(a.preview.center)].maxVolume==0){
        a.valid=false;placeHint.text=@"Нет водоносного слоя";placeHint.textColor=UIColor.systemOrangeColor;
    }
    if(a.valid){
        auto &bank=engine->economy;auto q=bank.quote(a.preview);
        if(municipal||ca::metro::publicSite(a.choice.project)||a.choice.parking||a.choice.civic>=0||a.choice.plant>=0)placeHint.text=[NSString stringWithFormat:@"Стройка %lld ₽\n%@",q.price,[self moneyQuote:q]];
        else{
            BOOL ok=engine->district.pressure[ca::city::market(a.preview.use)]&&bank.developers>=q.price;
            placeHint.text=[NSString stringWithFormat:@"Частные средства %lld ₽\n%@",q.price,ok?@"Из казны 0 ₽ · подтвердите":@"Нет спроса или финансирования"];
            if(!ok)placeHint.textColor=UIColor.systemOrangeColor;
        }
    }
    if(a.valid&&a.choice.civic>=0){
        auto &v=ca::civic::catalog[a.choice.civic];auto q=engine->economy.quote(a.preview);
        placeHint.text=[NSString stringWithFormat:@"%@ · %lld ₽\n%d мест · %d машин · %lld ₽/мес.",CAString(v.name),q.price,v.jobs,v.fleet,q.upkeep];
    }
    if(a.valid&&a.choice.plant>=0){
        auto &spec=ca::utility::catalog[a.choice.plant];auto price=engine->economy.quote(a.preview);
        placeHint.text=[NSString stringWithFormat:@"%@ · %lld ₽\n%d %@ · %lld ₽/мес.",CAString(spec.title),price.price,spec.cap,!ca::utility::group(a.choice.plant)?@"кВт":@"м³/ч",price.upkeep];
        if(a.choice.plant==ca::utility::SunFarm){
            placeHint.text=[NSString stringWithFormat:@"%@ · %lld ₽\nДо %d кВт · нужна территория",CAString(spec.title),price.price,spec.cap];
        }else if(ca::utility::turbine(a.choice.plant)||ca::utility::solar(a.choice.plant)){
            float kw=ca::utility::System::potential(a.choice.plant,a.preview.center,engine->population.minute,1)*spec.cap;
            placeHint.text=[NSString stringWithFormat:@"%@ · %lld ₽\nПрогноз %.0f из %d кВт",CAString(spec.title),price.price,kw,spec.cap];
        }
    }
    if(a.valid&&(a.choice.recipe>=0||a.choice.parking)){
        auto &v=a.preview;
        int resource=a.choice.parking?-1:ca::trade::recipes[a.choice.recipe].source;
        if(v.frontageKey!=v.key){
            a.valid=false;placeHint.text=@"Нужен первый ряд с воротами к улице";
        }else if(resource>=0&&!engine->industry.resources.sample(engine->surface,v.center,resource,engine->population.day()).remaining){
            a.valid=false;placeHint.text=[NSString stringWithFormat:@"Нет ресурса · %@",CAString(ca::trade::minerals[resource])];
        }
        if(!a.valid)placeHint.textColor=UIColor.systemOrangeColor;
    }
    if(!engine->economy.open(engine->economy.required(a.sample()))){
        a.valid=false;placeHint.text=[NSString stringWithFormat:@"🔒 Доступно с уровня %d",engine->economy.required(a.sample())];placeHint.textColor=UIColor.systemOrangeColor;
    }
    if(a.valid&&a.choice.project>=0&&ca::metro::list[a.choice.project].group==ca::metro::Sea){
        ca::V shore=a.preview.streetGate;if(!ca::metro::berth(engine->surface,shore)){a.valid=false;placeHint.text=@"Нужен судоходный берег";}
    }
    if(engine->grading&&a.valid){
        bool publicFunds=municipal||ca::metro::publicSite(a.choice.project)||a.choice.parking||a.choice.civic>=0||a.choice.plant>=0;
        auto total=engine->earth.cost+(publicFunds?engine->economy.quote(a.preview).price:0);
        placeHint.text=[NSString stringWithFormat:@"Выровнять за %lld ₽\nИз казны всего %lld ₽",engine->earth.cost,total];
    }
    placeConfirm.enabled=a.valid;engine->refreshPreview();
}
-(void)siteAction:(UIButton*)b{
    auto &a=engine->placement;
    if(b.tag!=4&&engine->grading){engine->earth.clear();engine->grading=false;engine->previewEarth();}
    if(b.tag==0){[self openLibrary];return;}
    if(b.tag==3){[self closeExtra];return;}
    if(b.tag==4){
        if(engine->grading){
            if(!a.valid||!engine->earth.apply(engine->surface,engine->zones,engine->district,engine->editor.graph,engine->economy,&a,municipal)){
                placeHint.text=@"Участок занят или недостаточно средств";return;
            }
            engine->afterEarth();[self rememberModel];[self updatePlacement];[self updateCash];return;
        }
        if(engine->economy.place(a,engine->zones,engine->district,engine->surface,municipal)){[self rememberModel];a.reason="Проект принят · выберите ещё участок";[self updatePlacement];}
        else placeHint.text=(municipal||ca::metro::publicSite(a.choice.project)||a.choice.parking||a.choice.civic>=0||a.choice.plant>=0)?@"Недостаточно средств или участок занят":@"Нет спроса, свободной земли или средств";
        return;
    }
    if(b.tag==1)a.choice.rotation=(a.choice.rotation+1)%4;
    if(b.tag==2)a.choice.tone=(a.choice.tone+1)%5;
    if(a.pointed)engine->aimBuilding(a.last);
    [self updatePlacement];
}
-(void)extraPoint:(UITapGestureRecognizer*)gesture{
    CGSize size=canvas.bounds.size;CGPoint p=[gesture locationInView:canvas];
    auto f=engine->camera.frame(engine->surface,size.width/size.height);
    auto q=ca::road::pick(engine->surface,f,p.x/size.width,p.y/size.height,.29f);
    if(!q)return;
    if(engine->networks.tool>=0){[self tapUtility:*q];return;}
    if(engine->placement.active){
        engine->aimBuilding(*q);
        [self updatePlacement];
    }else if(engine->trafficMap){
        auto &sim=engine->trafficSim;
        float pickRange=std::clamp(engine->camera.distance*.018f,3.f,15.f);
        const ca::traffic::Agent *car=nullptr;
        for(auto &a:sim.agents)if(!a.foot&&a.step!=ca::traffic::Done&&!a.route.empty()){
            float delta=ca::road::flat(a.p-*q);if(delta<pickRange){car=&a;pickRange=delta;}
        }
        if(car){
            NSString *info=[NSString stringWithFormat:@"%@\nСкорость %.1f км/ч · ожидание %.1f с\nПолоса %d → %d · этап %zu из %zu\nПройдено %.0f м · поисков объезда %u",CAString(sim.status(*car)),car->speed*3.6,car->wait,car->track()+1,car->next()+1,car->hop+1,car->route.size(),car->travelled,car->searches];
            UIAlertController *card=[UIAlertController alertControllerWithTitle:[NSString stringWithFormat:@"Автомобиль №%u",car->id] message:info preferredStyle:UIAlertControllerStyleAlert];
            uint32_t key=car->id;
            [card addAction:[UIAlertAction actionWithTitle:@"Наблюдать" style:UIAlertActionStyleDefault handler:^(UIAlertAction *action){
                [self endFollow];self->followCar=key;self->engine->target.distance=64;
            }]];
            [card addAction:[UIAlertAction actionWithTitle:@"Закрыть" style:UIAlertActionStyleCancel handler:nil]];
            [self presentViewController:card animated:YES completion:nil];return;
        }
        auto &g=engine->editor.graph;int index=-1;float best=std::clamp(engine->camera.distance*.032f,8.f,32.f);
        for(int i=0;i<int(g.nodes.size());i++){
            float d=ca::road::flat(*q-g.nodes[i].p);
            if(g.eligible(i)&&d<best){index=i;best=d;}
        }
        if(index<0&&engine->stopMap){
            auto hit=g.closest(*q,18,true);
            if(hit.index>=0&&hit.index<int(sim.conditions.size())){
                auto &c=sim.conditions[hit.index];
                NSString *why=c.obstruction?@"ДТП или поломка":c.closed?@"Перекрытие":c.signal?@"Светофор":c.queued?@"Очередь":@"Нет остановок";
                [self projectNotice:[NSString stringWithFormat:@"%@ · машин %d\nСредняя скорость %.1f км/ч\nОчередь по полосам %.0f м · ожидание %.1f с",why,c.vehicles,c.speed/std::max(1,c.vehicles),c.queueLength,c.delay/std::max(1,c.queued)]];return;
            }
        }
        if(index<0){
            for(int j=0;j<int(g.nodes.size());j++)if(g.nodes[j].edges.size()==2&&ca::road::flat(g.nodes[j].p-*q)<best){index=j;break;}
        }
        if(index>=0){signalKey=g.junctionKey(index);[self utilityPage:50];}
        else{
            ca::V point=*q;
            [self confirmMoney:@"Установить светофор на прямом участке?" detail:@"Дорога будет разделена на два сегмента с общей точкой регулирования." run:^{
                auto &roads=self->engine->editor.graph;int node=roads.crossing(point);
                if(node<0){self->flowHint.text=@"Нужна городская дорога вдали от других узлов";return;}
                self->signalKey=roads.junctionKey(node);self->engine->rebuildStreets();[self utilityPage:50];
            }];
        }
    }
}
