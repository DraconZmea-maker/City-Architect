// A single rotatable Metal model, with 108 lightweight catalogue rows.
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
    modelList=[UIScrollView new];modelList.backgroundColor=ink();modelList.layer.cornerRadius=16;
    modelList.showsVerticalScrollIndicator=YES;modelList.contentInsetAdjustmentBehavior=UIScrollViewContentInsetAdjustmentNever;
    [self.view addSubview:modelList];
    NSArray *sections=@[@"Частные дома",@"Коттеджи",@"Таунхаусы",@"Многоквартирные",@"Высотное жильё",@"Небоскрёбы",@"Магазины и кафе",@"Торговые центры",@"Промышленность",@"Склады",@"Офисы",@"Смешанные",@"Парковки"];
    const int group[]={0,0,1,2,3,3,4,5,3,6,6,6,6,7,7,8,8,8,9,9,8,10,10,10,10,10,11};
    static_assert(sizeof(group)/sizeof(*group)==ca::city::Count);
    CGFloat y=50;modelItems=[NSMutableArray array];
    UIButton *search=[self button:@"Найти" symbol:@"magnifyingglass" action:@selector(showCityCatalog) primary:NO];search.tag=499;place(modelList,search,7,5,75,41);
    UIButton *filter=[self button:@"Все категории" symbol:@"line.3.horizontal.decrease.circle" action:@selector(filterModels:) primary:NO];
    filter.tag=500;place(modelList,filter,84,5,118,41);
    for(int c=0;c<12;c++){
        place(modelList,label(sections[c],15,UIFontWeightBold,mint()),12,y,185,29);y+=32;
        for(int kind=0;kind<ca::city::Count;kind++)if(group[kind]==c){
            for(int style=0;style<4;style++){
                UIButton *b=[self button:nil symbol:@"cube" action:@selector(loadModel:) primary:NO];
                b.tag=kind*4+style;
                NSString *name=[NSString stringWithFormat:@"%@ · %@",[NSString stringWithUTF8String:ca::city::types[kind].title],[NSString stringWithUTF8String:ca::city::series[style]]];
                UIButtonConfiguration *cfg=b.configuration;cfg.imagePadding=6;
                cfg.attributedTitle=[[NSAttributedString alloc] initWithString:name attributes:@{NSFontAttributeName:[UIFont systemFontOfSize:12 weight:UIFontWeightMedium]}];
                b.configuration=cfg;b.titleLabel.numberOfLines=2;b.titleLabel.adjustsFontSizeToFitWidth=YES;
                b.contentHorizontalAlignment=UIControlContentHorizontalAlignmentLeading;
                place(modelList,b,7,y,194,43);[modelItems addObject:b];y+=46;
            }
        }
    }
    for(int i=0;i<ca::trade::plants;i++){
        if(i==0||i==11||i==23||i==ca::trade::stores){
            NSString *section=i==0?@"Добыча":i==11?@"Переработка":i==23?@"Изделия":@"Хранение";
            place(modelList,label(section,15,UIFontWeightBold,mint()),12,y,185,29);y+=32;
        }
        NSString *name=[NSString stringWithUTF8String:ca::trade::recipes[i].title];
        UIButton *b=[self button:name symbol:@"shippingbox" action:@selector(loadModel:) primary:NO];
        b.tag=1000+i;[modelItems addObject:b];place(modelList,b,7,y,194,43);y+=46;
    }
    place(modelList,label(@"Парковки",15,UIFontWeightBold,mint()),12,y,185,29);y+=32;
    for(int i=1;i<=3;i++){
        auto name=[NSString stringWithUTF8String:ca::city::parkingNames[i]];
        auto b=[self button:name symbol:@"parkingsign.circle" action:@selector(loadModel:) primary:NO];
        b.tag=2000+i;[modelItems addObject:b];place(modelList,b,7,y,194,43);y+=46;
    }
    modelList.contentSize=CGSizeMake(208,y+6);
    modelDetail=plate();[self.view addSubview:modelDetail];
    modelTitle=label(nil,17,UIFontWeightBold,mint());modelTitle.numberOfLines=2;
    place(modelDetail,modelTitle,11,4,155,48);
    place(modelDetail,[self button:nil symbol:@"xmark" action:@selector(closeExtra) primary:NO],166,5,42,42);
    modelInfo=label(nil,12,UIFontWeightMedium,cloud());modelInfo.numberOfLines=10;place(modelDetail,modelInfo,11,48,196,149);
    toneControl=[[UISegmentedControl alloc] initWithItems:@[@"База",@"Кирп.",@"Свет.",@"Син.",@"Сер."]];
    toneControl.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;toneControl.selectedSegmentIndex=0;
    [toneControl addTarget:self action:@selector(setTone:) forControlEvents:UIControlEventValueChanged];place(modelDetail,toneControl,7,201,202,34);
    place(modelDetail,[self button:@"По зоне" symbol:@"square.grid.3x3.fill" action:@selector(paintModel) primary:NO],7,244,202,40);
    place(modelDetail,[self button:@"Вручную" symbol:@"hand.tap.fill" action:@selector(placeModel) primary:YES],7,289,202,43);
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
    servicesEntry=[self button:@"Службы" symbol:@"cross.case.fill" action:@selector(openServices) primary:YES];
    [self.view addSubview:servicesEntry];
}
-(void)layoutExtras:(CGRect)s{
    CGFloat cx=CGRectGetMidX(s),bot=CGRectGetMaxY(s)-6;
    CGFloat step=MIN(93.,(s.size.width-355)/6);
    NSArray<UIButton*> *items=@[roadEntry,zoneEntry,buildEntry,flowEntry,utilityEntry,servicesEntry];
    utilityPanel.frame=CGRectMake(cx-302,bot-65,604,65);
    for(int i=0;i<6;i++)items[i].frame=CGRectMake(s.origin.x+142+i*step,bot-54,step-4,54);
    distanceText.frame=CGRectMake(s.origin.x+6,bot-47,129,40);
    modelList.frame=CGRectMake(s.origin.x+5,s.origin.y+5,208,s.size.height-10);
    modelDetail.frame=CGRectMake(CGRectGetMaxX(s)-221,CGRectGetMidY(s)-170,216,340);
    galleryHint.frame=CGRectMake(cx-145,bot-29,290,24);placePanel.frame=CGRectMake(cx-272,bot-62,544,62);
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
    modelList.hidden=modelDetail.hidden=galleryHint.hidden=off||!show;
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
    engine->networks.tool=-1;engine->networks.resetTool();
    engine->gallery=engine->placement.active=engine->trafficMap=false;
    flowSettings.hidden=YES;[self syncPanels];
}
-(void)openLibrary{
    if(engine->placement.choice.project>=0||engine->placement.choice.plant>=0||engine->placement.choice.civic>=0)engine->placement.choice={0,0,0,0};
    engine->placement.active=false;engine->gallery=true;[self syncPanels];[self describeModel];
}
-(void)filterModels:(UIButton*)sender{
    NSArray *names=@[@"Все категории",@"Жильё",@"Торговля",@"Промышленность",@"Офисы",@"Смешанные",@"Парковки"];
    int filter=(int(sender.tag)-500+1)%7;sender.tag=500+filter;
    UIButtonConfiguration *c=sender.configuration;c.title=names[filter];sender.configuration=c;
    CGFloat y=50;
    for(UIView *v in modelList.subviews){
        if(v==sender||v.tag==499)continue;
        if([v isKindOfClass:UILabel.class]){
            v.hidden=filter!=0;if(v.hidden)continue;
        }else if([v isKindOfClass:UIButton.class]){
            int category=ca::city::category(int(v.tag));
            v.hidden=filter&&filter!=category;if(v.hidden)continue;
        }else continue;
        CGRect r=v.frame;r.origin.y=y;v.frame=r;y+=r.size.height+3;
    }
    modelList.contentSize=CGSizeMake(208,y+6);modelList.contentOffset=CGPointZero;
}
-(void)loadModel:(UIButton*)sender{
    int idx=int(sender.tag);auto &choice=engine->placement.choice;choice.project=choice.civic=choice.plant=-1;choice.parking=idx>=2000?idx-2000:0;choice.recipe=!choice.parking&&idx>=1000?idx-1000:-1;
    choice.model=idx<1000?idx:(idx%3==0?ca::city::Plant:idx%3==1?ca::city::Factory:ca::city::Works)*4+idx%4;engine->galleryScale=1;[self describeModel];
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
    for(UIButton *b in modelItems)b.backgroundColor=b.tag==ca::metro::code(a.design)?[mint() colorWithAlphaComponent:.24]:UIColor.clearColor;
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
    auto &a=engine->placement;a.active=true;a.pointed=a.valid=false;a.choice.rotation=0;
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
    placeConfirm.enabled=a.valid;engine->refreshPreview();
}
-(void)siteAction:(UIButton*)b{
    auto &a=engine->placement;
    if(b.tag==0){if(a.choice.project>=0){[self closeExtra];[self utilityPage:33];}else if(a.choice.civic>=0){[self closeExtra];[self openServices];}else if(a.choice.plant>=0){[self closeExtra];[self openUtilities];}else [self openLibrary];return;}
    if(b.tag==3){[self closeExtra];return;}
    if(b.tag==4){
        if(engine->economy.place(a,engine->zones,engine->district,engine->surface,municipal)){[self rememberModel];a.reason="Проект принят · выберите ещё участок";[self updatePlacement];}
        else placeHint.text=(municipal||ca::metro::publicSite(a.choice.project)||a.choice.parking||a.choice.civic>=0||a.choice.plant>=0)?@"Недостаточно средств или участок занят":@"Нет спроса, свободной земли или средств";
        return;
    }
    if(b.tag==1)a.choice.rotation=(a.choice.rotation+1)%4;
    if(b.tag==2)a.choice.tone=(a.choice.tone+1)%5;
    if(a.pointed)a.aim(a.last,engine->surface,engine->zones,engine->district,engine->editor.graph);
    [self updatePlacement];
}
-(void)extraPoint:(UITapGestureRecognizer*)gesture{
    CGSize size=canvas.bounds.size;CGPoint p=[gesture locationInView:canvas];
    auto f=engine->camera.frame(engine->surface,size.width/size.height);
    auto q=ca::road::pick(engine->surface,f,p.x/size.width,p.y/size.height,.29f);
    if(!q)return;
    if(engine->networks.tool>=0){[self tapUtility:*q];return;}
    if(engine->placement.active){
        engine->placement.aim(*q,engine->surface,engine->zones,engine->district,engine->editor.graph);
        [self updatePlacement];
    }else if(engine->trafficMap){
        auto &g=engine->editor.graph;int index=-1;float best=std::clamp(engine->camera.distance*.032f,8.f,32.f);
        for(int i=0;i<int(g.nodes.size());i++){
            float d=ca::road::flat(*q-g.nodes[i].p);
            if(g.eligible(i)&&d<best){index=i;best=d;}
        }
        if(g.toggleSignal(index)){
            engine->rebuildStreets(true);
            flowHint.text=engine->trafficSim.net.nodes[index].signal?@"Светофоры включены":@"Светофоры отключены · приоритет по знакам";
        }else flowHint.text=@"Выберите перекрёсток улиц с тремя или более лучами";
    }
}
