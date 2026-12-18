// A separate path palette leaves the map clear after a tool is chosen.
-(void)buildTrajectory {
    trajectory=plate();[self.view addSubview:trajectory];
    tune=plate();[self.view addSubview:tune];
    trajectory.hidden=tune.hidden=YES;
    modeNames=@[@"Прямая",@"Кривая",@"Ломаная",@"Свободная",@"Замена",@"Снос",@"Сложная",@"Параллель",@"Кольцо",@"Клевер",@"Ромб",@"Труба"];
    modeItems=[NSMutableArray array];
    int order[]={0,1,6,3,2,7,4,8,9,10,11,5};
    for(int j=0;j<12;j++){
        int i=order[j];
        UIButton *b=[UIButton buttonWithType:UIButtonTypeCustom];b.tag=i;b.accessibilityLabel=modeNames[i];
        b.layer.cornerRadius=11;
        UIImage *icon=i==5?[UIImage systemImageNamed:@"trash"]:trajectoryIcon(i);
        UIImageView *v=[[UIImageView alloc] initWithImage:icon];v.tintColor=UIColor.systemOrangeColor;
        v.contentMode=UIViewContentModeScaleAspectFit;
        place(b,v,5,12,44,30);
        place(b,label(modeNames[i],13,UIFontWeightSemibold,cloud()),52,8,86,37);
        [b addTarget:self action:@selector(changeTrajectory:) forControlEvents:UIControlEventTouchUpInside];
        [modeItems addObject:b];place(trajectory,b,7+(j%4)*146,7+(j/4)*59,141,54);
    }
    adjustName=label(@"",15,UIFontWeightSemibold,cloud());
    place(tune,adjustName,15,5,373,30);
    adjust=[[UISlider alloc] init];adjust.minimumTrackTintColor=mint();
    [adjust addTarget:self action:@selector(adjustPath:) forControlEvents:UIControlEventValueChanged];
    place(tune,adjust,17,38,364,39);
    chainSwitch=[UISwitch new];chainSwitch.onTintColor=mint();
    [chainSwitch addTarget:self action:@selector(setChain:) forControlEvents:UIControlEventValueChanged];
    place(tune,label(@"Продолжать от конца дороги",15,UIFontWeightMedium,cloud()),15,87,264,35);
    place(tune,chainSwitch,329,88,52,32);
    sideFlip=[self button:@"Сменить сторону" symbol:@"arrow.left.arrow.right" action:@selector(flipParallel) primary:NO];
    place(tune,sideFlip,15,132,224,42);
    UIButton *done=[self button:@"Готово" symbol:@"checkmark" action:@selector(closePopups) primary:YES];
    place(tune,done,248,132,137,42);
    controlDrag=[[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(dragPoint:)];
    controlDrag.maximumNumberOfTouches=1;controlDrag.delegate=self;[canvas addGestureRecognizer:controlDrag];
    controlDrag.enabled=NO;
}
-(void)closePopups{
    catalog.hidden=snaps.hidden=trajectory.hidden=tune.hidden=YES;
}
-(void)setChain:(UISwitch*)sender{engine->editor.continuous=sender.on;[self updateRoadUI];}
-(void)flipParallel{
    auto &r=engine->editor;
    if(r.mode==ca::road::Parallel)r.offset=-r.offset;
    else r.level=0;
    r.refresh(engine->surface);[self updateRoadUI];[self syncAdjust];
}
-(void)syncAdjust{
    auto &r=engine->editor;
    BOOL parallel=r.mode==ca::road::Parallel;
    UIButtonConfiguration *cfg=sideFlip.configuration;
    cfg.title=parallel?@"Сменить сторону":@"На уровень земли";sideFlip.configuration=cfg;
    sideFlip.hidden=r.structure();
    if(parallel){
        adjust.minimumValue=5;adjust.maximumValue=100;adjust.value=fabsf(r.offset);
        adjustName.text=[NSString stringWithFormat:@"Между осями   %.0f м",fabsf(r.offset)];
    }else if(r.mode==ca::road::Circle){
        adjust.minimumValue=0;adjust.maximumValue=3;adjust.value=r.ringSize;
        adjustName.text=(@[@"Маленькое кольцо  ·  радиус 14 м",@"Среднее кольцо  ·  радиус 22 м",@"Большое кольцо  ·  радиус 34 м",@"Очень большое кольцо  ·  радиус 48 м"])[r.ringSize];
    }else if(r.structure()){
        adjust.minimumValue=0;adjust.maximumValue=360;adjust.value=r.rotation*180/ca::pi;
        adjustName.text=[NSString stringWithFormat:@"Поворот развязки   %.0f°",adjust.value];
    }else if(r.mode==ca::road::Curve||r.mode==ca::road::Complex||r.mode==ca::road::Free){
        adjust.minimumValue=.25f;adjust.maximumValue=1.75f;adjust.value=r.tension;
        adjustName.text=[NSString stringWithFormat:@"Изгиб линии   %.0f %%",r.tension*100];
    }else{
        adjust.minimumValue=-36;adjust.maximumValue=36;adjust.value=r.level;
        adjustName.text=[NSString stringWithFormat:@"Высота дороги   %+.0f м",r.level];
    }
}
-(void)adjustPath:(UISlider*)sender{
    auto &r=engine->editor;float v=sender.value;
    if(r.mode==ca::road::Parallel)r.offset=copysignf(roundf(v),r.offset);
    else if(r.mode==ca::road::Circle)r.ringSize=int(roundf(v));
    else if(r.structure())r.rotation=v*ca::pi/180;
    else if(r.mode==ca::road::Curve||r.mode==ca::road::Complex||r.mode==ca::road::Free)r.tension=v;
    else r.level=roundf(v);
    [self syncAdjust];r.refresh(engine->surface);[self updateRoadUI];
}
-(void)changeTrajectory:(UIButton*)sender{
    auto &r=engine->editor;
    auto next=static_cast<ca::road::Mode>(sender.tag);
    if(next!=r.mode){
        if(r.structure()&&next>=ca::road::Circle){r.mode=next;r.refresh(engine->surface);}
        else{r.reset();r.mode=next;}
    }
    [self closePopups];[self updateRoadUI];
    if(r.mode==ca::road::Circle||r.mode==ca::road::Parallel){[self syncAdjust];tune.hidden=NO;}
}
-(int)handleAt:(CGPoint)point{
    if(!editingRoads||!catalog.hidden||!trajectory.hidden||!snaps.hidden||!tune.hidden)return -1;
    CGSize b=canvas.bounds.size;if(b.height<1)return -1;
    auto f=engine->camera.frame(engine->surface,b.width/b.height);
    auto &pts=engine->editor.points;int best=-1;float radius=24;
    for(size_t i=0;i<pts.size();i++){
        ca::V v=pts[i];v.y=std::max(v.y,0.f)+.85f;v=v-f.eye;
        float z=ca::dot(v,f.forward);if(z<=1)continue;
        float x=b.width*(.5f+.5f*ca::dot(v,f.right)/(z*f.tx));
        float y=b.height*(.5f-.5f*ca::dot(v,f.up)/(z*f.ty));
        float d=hypotf(point.x-x,point.y-y);
        if(d<radius){radius=d;best=int(i);}
    }
    return best;
}
-(BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer*)g{
    if(g==zoneStroke)return zoningUI&&zonePalette.hidden;
    if(g==controlDrag){
        CGPoint p=[controlDrag locationInView:canvas],delta=[controlDrag translationInView:canvas];
        handleIndex=[self handleAt:CGPointMake(p.x-delta.x,p.y-delta.y)];
        return handleIndex>=0;
    }
    if(g==trace)return [self handleAt:[g locationInView:canvas]]<0&&trajectory.hidden&&catalog.hidden&&snaps.hidden&&tune.hidden;
    return YES;
}
-(void)dragPoint:(UIPanGestureRecognizer*)g{
    if(!editingRoads||handleIndex<0)return;
    auto &r=engine->editor;
    CGPoint point=[g locationInView:canvas];ca::V q;
    if(g.state==UIGestureRecognizerStateBegan&&handleIndex<int(r.points.size()))previousPoint=r.points[handleIndex];
    if(g.state==UIGestureRecognizerStateCancelled&&handleIndex<int(r.points.size())){
        r.points[handleIndex]=previousPoint;r.refresh(engine->surface);[self updateRoadUI];return;
    }
    if(g.state==UIGestureRecognizerStateChanged&&CACurrentMediaTime()-lastTrace<.032)return;
    lastTrace=CACurrentMediaTime();
    if([self terrainPoint:point result:&q])r.movePoint(engine->surface,handleIndex,q,[self snapRadius]);
    [self updateRoadUI];
}
