-(NSArray<NSString*>*)regionNames{
    return @[@"Речная долина",@"Северное побережье",@"Горная местность",@"Большая равнина",@"Архипелаг",@"Озёрный край",@"Тропическое побережье",@"Пустыня",@"Снежные горы",@"Устье реки",@"Генератор карт"];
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
    UIScrollView *list=[UIScrollView new];place(regionPanel,list,6,8,252,298);
    NSArray *names=[self regionNames];
    for(int i=0;i<11;i++){
        UIButton *choice=[self button:names[i] symbol:nil action:@selector(selectRegion:) primary:i==r.kind];
        choice.tag=i;place(list,choice,3,i*46,240,42);
    }
    list.contentSize=CGSizeMake(244,506);list.contentOffset=CGPointMake(0,std::min(208,r.kind*46));
    UIScrollView *view=[UIScrollView new];place(regionPanel,view,264,8,388,244);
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
    UILabel *details=label([NSString stringWithFormat:@"%d × %d м\n%@ климат\nПочвы %d%% · руда %d%%\nЛес %d%% · горы %d%%\nВыезды · %d\nСложность · %@",2*r.extent,2*r.extent,r.temperature>10?@"Жаркий":r.temperature< -5?@"Холодный":@"Умеренный",r.fertility,r.ore,r.woods,r.mountains,r.connections,r.mountains>70||r.kind==4?@"высокая":r.relief<50?@"низкая":@"средняя"],14,UIFontWeightMedium,cloud());
    details.numberOfLines=0;place(view,details,166,31,218,160);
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
    place(regionPanel,[self button:@"Назад" symbol:nil action:@selector(closeRegions) primary:NO],266,261,133,44);
    place(regionPanel,[self button:@"Создать город" symbol:@"plus" action:@selector(createRegion) primary:YES],405,261,242,44);
}
-(void)regionParameter:(UISlider*)v{
    auto &r=chosenRegion;
    int *parameters[]={&r.relief,&r.mountains,&r.rivers,&r.lakes,&r.woods,&r.fertility,&r.ore,&r.temperature};
    if(v.tag==8)r.extent=512*int(roundf(v.value));else if(v.tag==9)r.connections=int(roundf(v.value));else *parameters[v.tag]=int(roundf(v.value));
    regionScroll=((UIScrollView*)v.superview).contentOffset.y;
    UIButton *b=[UIButton new];b.tag=-1;[self selectRegion:b];
}
-(void)newProject{
    [self beforeSwitch:^{[self selectRegion:[UIButton new]];}];
}
-(void)createRegion{
    [self projectName:[self regionNames][chosenRegion.kind] completion:^(NSString *name){
        auto state=std::make_unique<ca::projects::State>();
        state->region=self->chosenRegion;state->networks.autoMask=int([NSUserDefaults.standardUserDefaults integerForKey:@"autoNetworks"])&7;
        [self closeRegions];[self installCity:state.get() key:NSUUID.UUID.UUIDString name:name];[self saveCity];
    }];
}
