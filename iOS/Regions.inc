-(NSArray<NSString*>*)regionNames{
    return @[@"Речная долина",@"Северное побережье",@"Горная местность",@"Большая равнина",@"Архипелаг",@"Озёрный край",@"Тропическое побережье",@"Пустыня",@"Снежные горы",@"Устье реки",@"Генератор карт"];
}
-(void)startGenerator{
    [self beforeSwitch:^{self->startFunds=0;UIButton *b=[UIButton new];b.tag=10;[self selectRegion:b];}];
}
-(void)chooseBudget{
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"Стартовый бюджет" message:@"В песочнице средства не ограничены." preferredStyle:UIAlertControllerStyleAlert];
    for(NSNumber *amount in @[@0,@500000,@1000000,@5000000,@20000000]){
        NSString *name=amount.intValue?[NSString stringWithFormat:@"%@ ₽",amount]:@"По сложности";
        [a addAction:[UIAlertAction actionWithTitle:name style:UIAlertActionStyleDefault handler:^(UIAlertAction *v){
            self->startFunds=amount.longLongValue;UIButton *b=[UIButton new];b.tag=-1;[self selectRegion:b];
        }]];
    }
    [self presentViewController:a animated:YES completion:nil];
}
-(void)closeRegions{[regionPanel removeFromSuperview];regionPanel=nil;}
-(void)selectRegion:(UIButton*)b{
    [self closeRegions];
    int k=int(b.tag);
    if(k>=0){
        chosenRegion=ca::regions[k%10];
        if(k==10){chosenRegion.kind=k;chosenRegion.seed=arc4random_uniform(999999);
            chosenRegion.lakes=arc4random_uniform(8);chosenRegion.rivers=1+arc4random_uniform(3);
            chosenRegion.mountains=arc4random_uniform(90);chosenRegion.relief=30+arc4random_uniform(140);}
    }
    auto &r=chosenRegion;
    regionPanel=plate();[self.view addSubview:regionPanel];
    regionPanel.frame=CGRectMake(CGRectGetMidX(self.view.bounds)-330,CGRectGetMidY(self.view.bounds)-157,660,314);
    UIScrollView *list=[UIScrollView new];place(regionPanel,list,8,6,644,48);
    NSArray *names=[self regionNames];
    for(int i=0;i<11;i++){
        UIButton *choice=[self button:names[i] symbol:nil action:@selector(selectRegion:) primary:i==r.kind];
        choice.tag=i;place(list,choice,i*201,2,195,44);
    }
    list.contentSize=CGSizeMake(2211,48);list.contentOffset=CGPointMake(std::min(1567,r.kind*201),0);
    UIScrollView *view=[UIScrollView new];place(regionPanel,view,10,58,388,248);
    place(view,label(names[r.kind],18,UIFontWeightBold,mint()),4,0,374,28);
    ca::Surface sample(r);
    UIGraphicsBeginImageContextWithOptions(CGSizeMake(128,128),YES,1);
    CGContextRef ctx=UIGraphicsGetCurrentContext();
    for(int i=0;i<128;i++)for(int j=0;j<128;j++){
        auto v=sample.land.vertices[(256+(j-64)*r.extent/512)*513+256+(i-64)*r.extent/512];auto color=v.p.y<0?ca::V{.08f,.42f,.69f}:v.color;
        float shade=.66f+.34f*v.n.y+.38f*v.n.x;
        CGContextSetRGBFillColor(ctx,color.x*shade,color.y*shade,color.z*shade,1);
        CGContextFillRect(ctx,CGRectMake(i,j,1,1));
    }
    UIImage *img=UIGraphicsGetImageFromCurrentImageContext();UIGraphicsEndImageContext();
    place(view,[[UIImageView alloc] initWithImage:img],4,35,152,152);
    UILabel *details=label([NSString stringWithFormat:@"%d × %d м\nПоправка · %+d °C\nПочвы %d%% · руда %d%%\nЛес %d%% · горы %d%%\nВыезды · %d\nСложность · %@",2*r.extent,2*r.extent,r.temperature,r.fertility,r.ore,r.woods,r.mountains,r.connections,r.mountains>70||r.kind==4?@"высокая":r.relief<50?@"низкая":@"средняя"],14,UIFontWeightMedium,cloud());
    details.numberOfLines=0;place(view,details,166,31,218,160);
    if(r.kind!=10){
        place(view,label(@"Поправка температуры",13,UIFontWeightMedium,cloud()),4,194,178,38);
        UISlider *slider=[UISlider new];slider.tag=7;slider.minimumValue=-40;slider.maximumValue=40;slider.value=r.temperature;
        slider.continuous=NO;[slider addTarget:self action:@selector(regionParameter:) forControlEvents:UIControlEventValueChanged];
        place(view,slider,186,194,185,38);
    }
    if(r.kind==10){
        NSArray *fields=@[@"Высота (%)",@"Горы (%)",@"Реки",@"Озёра",@"Лес (%)",@"Плодородие (%)",@"Ископаемые (%)",@"Климат (Δ °C)",@"Сторона (×1024 м)",@"Выезды"];
        int values[]={r.relief,r.mountains,r.rivers,r.lakes,r.woods,r.fertility,r.ore,r.temperature,r.extent/512,r.connections};
        int maxima[]={300,100,4,20,200,200,200,40,4,4};
        for(int j=0;j<10;j++){
            UILabel *name=label([NSString stringWithFormat:@"%@ · %d",fields[j],values[j]],13,UIFontWeightMedium,cloud());
            place(view,name,4,194+j*40,178,38);
            UISlider *slider=[UISlider new];slider.tag=j;slider.minimumValue=j==7?-40:j==8?2:j==9?1:0;slider.maximumValue=maxima[j];slider.value=values[j];
            slider.continuous=NO;[slider addTarget:self action:@selector(regionParameter:) forControlEvents:UIControlEventValueChanged];
            place(view,slider,186,194+j*40,185,38);
        }
        view.contentSize=CGSizeMake(378,602);if(k<0)view.contentOffset=CGPointMake(0,regionScroll);
    }
    [difficulty removeFromSuperview];difficulty.enabled=YES;
    place(regionPanel,difficulty,398,68,255,37);
    place(regionPanel,[self button:startFunds?[NSString stringWithFormat:@"Казна · %lld ₽",startFunds]:@"Бюджет по сложности" symbol:nil action:@selector(chooseBudget) primary:NO],403,112,247,42);
    UILabel *climate=label(nil,14,UIFontWeightSemibold,mint());
    ca::metro::Climate model;model.configure(sample);
    climate.text=CAString(model.zones[model.profile]);place(regionPanel,climate,408,158,238,26);
    place(regionPanel,[self button:@"Назад" symbol:nil action:@selector(closeRegions) primary:NO],403,251,247,44);
    place(regionPanel,[self button:@"Создать город" symbol:@"plus" action:@selector(createRegion) primary:YES],403,195,247,49);
}
-(void)regionParameter:(UISlider*)v{
    auto &r=chosenRegion;
    int *parameters[]={&r.relief,&r.mountains,&r.rivers,&r.lakes,&r.woods,&r.fertility,&r.ore,&r.temperature};
    if(v.tag==8)r.extent=512*int(roundf(v.value));else if(v.tag==9)r.connections=int(roundf(v.value));else *parameters[v.tag]=int(roundf(v.value));
    regionScroll=((UIScrollView*)v.superview).contentOffset.y;
    UIButton *b=[UIButton new];b.tag=-1;[self selectRegion:b];
}
-(void)newProject{
    [self beforeSwitch:^{self->startFunds=0;[self selectRegion:[UIButton new]];}];
}
-(void)createRegion{
    [self projectName:[self regionNames][chosenRegion.kind] completion:^(NSString *name){
        auto state=std::make_unique<ca::projects::State>();
        state->region=self->chosenRegion;state->networks.autoMask=int([NSUserDefaults.standardUserDefaults integerForKey:@"autoNetworks"])&7;
        [self closeRegions];[self installCity:state.get() key:NSUUID.UUID.UUIDString name:name prepared:nullptr];[self saveCity];
    }];
}
