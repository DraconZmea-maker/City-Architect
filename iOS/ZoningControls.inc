// Atlas hosts the zoning editor. Gestures change a draft, never the land use directly.
-(void)buildZones{
    zoneEntry=[self button:@"Зоны" symbol:@"square.grid.3x3.fill" action:@selector(toggleZones) primary:YES];
    swapEditor=[self button:@"Зоны" symbol:@"square.grid.3x3.fill" action:@selector(switchEditor) primary:NO];
    swapEditor.backgroundColor=ink();swapEditor.layer.cornerRadius=12;
    [self.view addSubview:zoneEntry];[self.view addSubview:swapEditor];
    zonePanel=plate();zonePalette=plate();
    [self.view addSubview:zonePanel];[self.view addSubview:zonePalette];
    zoneType=[self button:nil symbol:@"house.fill" action:@selector(openZones) primary:NO];
    zoneHint=label(nil,13,UIFontWeightMedium,cloud());
    zoneArea=label(nil,16,UIFontWeightBold,mint());zoneArea.textAlignment=NSTextAlignmentRight;
    zoneArea.userInteractionEnabled=YES;
    zoneArea.accessibilityLabel=@"Площадь. Приблизить участки";
    [zoneArea addGestureRecognizer:[[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(focusLots)]];
    zoneDetail=label(nil,14,UIFontWeightSemibold,mint());
    brushScale=[UISlider new];brushScale.minimumValue=1;brushScale.maximumValue=6;brushScale.value=2;
    brushScale.minimumTrackTintColor=mint();
    [brushScale addTarget:self action:@selector(sizeBrush:) forControlEvents:UIControlEventValueChanged];
    bankSwitch=[[UISegmentedControl alloc] initWithItems:@[@"Нет",@"Слева",@"Справа",@"Обе"]];
    bankSwitch.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;
    [bankSwitch addTarget:self action:@selector(changeBanks:) forControlEvents:UIControlEventValueChanged];
    for(UIView *v in @[zoneType,zoneHint,zoneArea,zoneDetail,brushScale,bankSwitch])[zonePanel addSubview:v];
    zoneItems=[NSMutableArray array];zoneActions=[NSMutableArray array];
    NSArray<NSString *> *icons=@[@"house.fill",@"building.2.fill",@"building.fill",@"house.and.flag.fill",
        @"person.3.fill",@"basket.fill",@"cart.fill",@"gearshape.2.fill",@"briefcase.fill",
        @"building.columns.fill",@"square.stack.3d.up.fill",@"chevron.down"];
    for(int i=0;i<12;i++){
        NSString *title=@"Свернуть";UIColor *color=cloud();
        if(i<11){
            auto &item=ca::zone::catalog[i+1];auto rgb=item.color;
            title=[NSString stringWithUTF8String:item.name];
            color=[UIColor colorWithRed:rgb.x green:rgb.y blue:rgb.z alpha:1];
        }
        UIButton *b=[self button:nil symbol:icons[i] action:@selector(chooseZone:) primary:NO];
        b.tag=i+1;b.accessibilityLabel=title;
        UIButtonConfiguration *cfg=b.configuration;
        cfg.attributedTitle=[[NSAttributedString alloc] initWithString:title attributes:@{NSFontAttributeName:[UIFont systemFontOfSize:13 weight:UIFontWeightSemibold]}];
        cfg.imagePadding=6;cfg.baseForegroundColor=color;
        if(!cfg.image)cfg.image=[UIImage systemImageNamed:@"house.circle.fill"];
        b.configuration=cfg;[zonePalette addSubview:b];[zoneItems addObject:b];
    }
    NSArray<NSString *> *names=@[@"Клетка",@"Кисть",@"Рамка",@"Квартал",@"Стороны",@"Стереть",@"Сетка",@"Назад",@"Сброс",@"Готово",@"Выход",@"Повтор"];
    NSArray<NSString *> *symbols=@[@"square.dashed",@"paintbrush.fill",@"rectangle.dashed",@"square.grid.3x3.fill",
        @"arrow.left.and.right",@"eraser.fill",@"grid",@"arrow.uturn.backward",@"xmark",@"checkmark",@"chevron.down",@"arrow.uturn.forward"];
    for(int i=0;i<12;i++){
        UIButton *b=[self button:nil symbol:symbols[i] action:@selector(zoneAction:) primary:i==9];
        b.tag=i;b.accessibilityLabel=names[i];
        UIButtonConfiguration *cfg=b.configuration;
        cfg.imagePlacement=NSDirectionalRectEdgeTop;cfg.imagePadding=2;
        cfg.preferredSymbolConfigurationForImage=[UIImageSymbolConfiguration configurationWithPointSize:17 weight:UIImageSymbolWeightMedium];
        cfg.attributedTitle=[[NSAttributedString alloc] initWithString:names[i] attributes:@{NSFontAttributeName:[UIFont systemFontOfSize:11 weight:UIFontWeightSemibold]}];
        cfg.contentInsets=NSDirectionalEdgeInsetsMake(2,1,2,1);
        b.configuration=cfg;[zonePanel addSubview:b];[zoneActions addObject:b];
    }
    zoneTap=[[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(zonePoint:)];
    zoneStroke=[[UILongPressGestureRecognizer alloc] initWithTarget:self action:@selector(dragZones:)];
    zoneStroke.minimumPressDuration=.24;zoneStroke.allowableMovement=8;
    zoneTap.delegate=self;zoneStroke.delegate=self;
    [canvas addGestureRecognizer:zoneTap];[canvas addGestureRecognizer:zoneStroke];
}
-(void)layoutZones:(CGRect)s{
    CGFloat cx=CGRectGetMidX(s),bot=CGRectGetMaxY(s)-6,w=MIN(740.,s.size.width-12);
    zoneEntry.frame=CGRectMake(cx+5,bot-51,118,48);
    swapEditor.frame=CGRectMake(s.origin.x+332,s.origin.y+10,MIN(122.,s.size.width-575),44);
    zonePanel.frame=CGRectMake(cx-w*.5,bot-109,w,109);
    zoneType.frame=CGRectMake(7,6,186,46);zoneDetail.frame=CGRectMake(202,6,w-332,21);
    zoneHint.frame=CGRectMake(202,28,w-210,23);
    if(zoningUI)[self layoutZoneText];
    zoneArea.frame=CGRectMake(w-128,6,116,21);
    brushScale.frame=CGRectMake(w-302,6,158,44);
    bankSwitch.frame=CGRectMake(w-388,10,248,37);
    CGFloat step=(w-12)/12;
    for(int i=0;i<12;i++)zoneActions[i].frame=CGRectMake(7+(i==11?8:(i>=8?i+1:i))*step,56,step-3,47);
    CGFloat cw=MIN(w,634.);
    zonePalette.frame=CGRectMake(cx-cw*.5,bot-311,cw,196);
    for(int i=0;i<12;i++)zoneItems[i].frame=CGRectMake(7+i%3*((cw-12)/3),6+i/3*46,(cw-12)/3-3,44);
}
-(void)focusLots{
    auto &z=engine->zones;
    if(z.plots.empty())return;
    auto pivot=engine->camera.focus(engine->surface);float best=1e7f;int winner=-1;
    for(int i=0;i<int(z.plots.size());i++){
        if(!z.chosen.empty()&&!z.chosen.count(i))continue;
        if(!z.available(i)&&z.tool!=ca::zone::Frontage)continue;
        float d=ca::road::flat(z.plots[i].center-pivot);
        if(d<best){best=d;winner=i;}
    }
    if(winner<0){z.issue="Включите стороны улицы";[self updateZoneUI];return;}
    auto &p=z.plots[winner];
    engine->target.x=p.center.x;engine->target.z=p.center.z;
    engine->target.pitch=1.29f;engine->target.distance=142;engine->target.limit();
    if(!z.show)z.toggleGrid();
    [self updateZoneUI];
}
-(void)toggleZones{
    zoningUI=!zoningUI;engine->zoning=zoningUI;engine->zones.clear();
    [self syncPanels];
}
-(void)switchEditor{
    if(editingRoads){[self toggleRoads];[self toggleZones];}
    else if(zoningUI){[self toggleZones];[self toggleRoads];}
}
-(void)openZones{zonePalette.hidden=!zonePalette.hidden;}
-(void)chooseZone:(UIButton*)sender{
    zonePalette.hidden=YES;if(sender.tag>11)return;
    auto &z=engine->zones;
    if(z.tool==ca::zone::Frontage)z.selectTool(ca::zone::Single);
    z.setUse(ca::zone::Use(sender.tag));[self updateZoneUI];
}
-(void)sizeBrush:(UISlider*)sender{
    engine->zones.brush=int(lroundf(sender.value));[self updateZoneUI];
}
-(void)changeBanks:(UISegmentedControl*)sender{
    engine->zones.setBanks(unsigned(sender.selectedSegmentIndex));[self updateZoneUI];
}
-(void)zoneAction:(UIButton*)sender{
    zonePalette.hidden=YES;auto &z=engine->zones;int i=int(sender.tag);
    if(i<=4)z.selectTool(ca::zone::Tool(i));
    if(i==5){if(z.tool==ca::zone::Frontage)z.selectTool(ca::zone::Single);z.toggleErase();}
    if(i==6)z.toggleGrid();
    if(i==7)z.undo();
    if(i==8)z.clear();
    if(i==11)z.redo();
    if(i==9&&!z.anchor&&z.apply()&&!z.erase&&z.tool!=ca::zone::Frontage)
        z.issue=engine->clock.running?"Зона создана · Выход к стройке":"Снимите паузу для стройки";
    if(i==10){[self toggleZones];return;}
    [self updateZoneUI];
}
-(void)layoutZoneText{
    BOOL banks=engine->zones.tool==ca::zone::Frontage,brush=engine->zones.tool==ca::zone::Brush;
    CGFloat room=zonePanel.bounds.size.width-(banks?598:(brush?512:332));
    CGRect frame=zoneDetail.frame;frame.size.width=MAX(80.,room);zoneDetail.frame=frame;
    frame=zoneHint.frame;frame.size.width=MAX(80.,(banks||brush)?room:zonePanel.bounds.size.width-210);zoneHint.frame=frame;
}
-(void)updateZoneUI{
    auto &z=engine->zones;
    UIButtonConfiguration *switchCfg=swapEditor.configuration;
    switchCfg.title=zoningUI?@"Дороги":@"Зоны";
    switchCfg.image=[UIImage systemImageNamed:zoningUI?@"road.lanes":@"square.grid.3x3.fill"];
    swapEditor.configuration=switchCfg;
    zoneTap.enabled=zoningUI;
    zoneStroke.enabled=zoningUI&&(z.tool==ca::zone::Single||z.tool==ca::zone::Brush||z.tool==ca::zone::Rectangle);
    if(!zoningUI)return;
    BOOL banks=z.tool==ca::zone::Frontage,brush=z.tool==ca::zone::Brush;
    bankSwitch.hidden=!banks;bankSwitch.enabled=z.selectedEdge>=0;bankSwitch.selectedSegmentIndex=z.sides;
    brushScale.hidden=!brush;
    int k=int(z.current);
    UIButtonConfiguration *typeCfg=zoneItems[k-1].configuration;
    typeCfg.baseBackgroundColor=[typeCfg.baseForegroundColor colorWithAlphaComponent:.18];
    zoneType.configuration=typeCfg;zoneType.accessibilityLabel=@"Выбрать тип и плотность зоны";
    zoneDetail.text=[NSString stringWithUTF8String:ca::zone::catalog[k].detail];
    zoneArea.text=[NSString stringWithFormat:@"⊕  %d м²",z.area()];
    NSArray<NSString *> *hints=@[@"Касайтесь клеток для выбора или снятия выделения",
        @"Удерживайте и ведите кисть",z.anchor?@"Укажите второй угол рамки":@"Два угла или удержание и протяжка",
        @"Коснитесь клетки для заливки связанного квартала",@"Коснитесь дороги"];
    zoneHint.text=hints[int(z.tool)];
    if(z.erase&&!banks)zoneDetail.text=@"Удаление зонирования";
    if(z.plots.empty())zoneHint.text=engine->editor.graph.edges.empty()?@"Сначала постройте улицу":@"Коснитесь дороги для проверки";
    if(brush)zoneDetail.text=[NSString stringWithFormat:@"%@ · Ø %d м",z.erase?@"Ластик":@"Кисть",z.brush*16-8];
    if(banks){
        zoneDetail.text=@"Стороны дороги";
        if(z.selectedEdge>=0)zoneHint.text=@"Красный — отключить";
    }
    if(z.selected.model>=0&&!z.erase&&!banks){
        auto kind=ca::city::Kind(z.selected.model/4);
        int sideCount=ca::city::plotSize(kind);
        zoneDetail.text=[NSString stringWithFormat:@"%@ · %d × %d кл.",[NSString stringWithUTF8String:ca::city::types[kind].title],sideCount,sideCount];
    }
    if(z.issue)zoneHint.text=[NSString stringWithUTF8String:z.issue];
    [self layoutZoneText];
    for(int i=0;i<12;i++){
        UIButton *b=zoneActions[i];UIButtonConfiguration *cfg=b.configuration;
        BOOL active=i==int(z.tool)||(i==5&&z.erase&&!banks)||(i==6&&z.show)||i==9;
        cfg.baseBackgroundColor=active?(i==5?[UIColor systemOrangeColor]:mint()):[UIColor colorWithWhite:1 alpha:.115];
        cfg.baseForegroundColor=active?ink():cloud();b.configuration=cfg;
        zoneItems[i].backgroundColor=i==k-1?[mint() colorWithAlphaComponent:.2]:UIColor.clearColor;
    }
    BOOL draft=!z.chosen.empty()||z.anchor.has_value();
    zoneActions[11].enabled=!draft&&!z.future.empty();
    zoneActions[7].enabled=draft||!z.history.empty();zoneActions[8].enabled=draft;
    zoneActions[9].enabled=!z.chosen.empty()&&!z.anchor;
}
-(BOOL)zoneHit:(UIGestureRecognizer*)g result:(ca::V*)q{
    if(!zoningUI||g.numberOfTouches>1)return NO;
    CGPoint p=[g locationInView:canvas];CGSize size=canvas.bounds.size;
    if(!CGRectContainsPoint(canvas.bounds,p)||CGRectContainsPoint(zonePanel.frame,p))return NO;
    auto f=engine->camera.frame(engine->surface,size.width/size.height);
    auto hit=ca::road::pick(engine->surface,f,p.x/size.width,p.y/size.height,.29f);
    if(hit)*q=*hit;
    return hit.has_value();
}
-(void)zonePoint:(UITapGestureRecognizer*)g{
    if(!zonePalette.hidden){zonePalette.hidden=YES;return;}
    ca::V q;if(![self zoneHit:g result:&q])return;
    auto &z=engine->zones;
    z.preview(q,engine->editor.graph);
    if((z.tool==ca::zone::Frontage&&z.selectedEdge<0)||
       ((z.tool==ca::zone::Single||z.tool==ca::zone::Block)&&z.pick(q)<0)||
       ((z.tool==ca::zone::Brush||z.tool==ca::zone::Rectangle)&&z.chosen.empty()&&!z.anchor))
        z.issue=z.reason(engine->surface,engine->editor.graph,q);
    [self updateZoneUI];
}
-(void)dragZones:(UILongPressGestureRecognizer*)g{
    if(g.state==UIGestureRecognizerStateEnded||g.state==UIGestureRecognizerStateCancelled){
        [self updateZoneUI];return;
    }
    if(g.state!=UIGestureRecognizerStateBegan&&g.state!=UIGestureRecognizerStateChanged)return;
    ca::V q;if(![self zoneHit:g result:&q])return;
    auto &z=engine->zones;
    if(g.state==UIGestureRecognizerStateBegan){strokeStart=q;z.issue=nullptr;}
    if(z.tool==ca::zone::Rectangle){z.clear();z.rectangle(strokeStart,q);}
    if(z.tool==ca::zone::Brush||z.tool==ca::zone::Single){
        int steps=std::max(1,int(ceilf(ca::road::flat(q-strokeStart)/3.f)));
        for(int i=1;i<=steps;i++){
            auto point=strokeStart+(q-strokeStart)*(float(i)/steps);
            if(z.tool==ca::zone::Brush)z.dab(point);else z.choose(z.pick(point));
        }
        strokeStart=q;
    }
    zoneArea.text=[NSString stringWithFormat:@"⊕  %d м²",z.area()];
    if(z.chosen.empty())z.issue=z.reason(engine->surface,engine->editor.graph,q);
    else z.issue=nullptr;
    zoneActions[11].enabled=NO;
    zoneActions[7].enabled=!z.chosen.empty()||!z.history.empty();
    zoneActions[8].enabled=zoneActions[9].enabled=!z.chosen.empty();
}
