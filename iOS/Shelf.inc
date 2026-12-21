-(void)configureShelf{
    UICollectionViewFlowLayout *layout=[UICollectionViewFlowLayout new];
    layout.scrollDirection=UICollectionViewScrollDirectionHorizontal;
    layout.itemSize=CGSizeMake(170,96);layout.minimumLineSpacing=7;
    modelList=[[UICollectionView alloc] initWithFrame:CGRectZero collectionViewLayout:layout];
    modelList.contentInsetAdjustmentBehavior=UIScrollViewContentInsetAdjustmentNever;
    modelList.dataSource=self;modelList.delegate=self;modelList.backgroundColor=ink();
    [modelList registerClass:UICollectionViewCell.class forCellWithReuseIdentifier:@"model"];
    [self.view addSubview:modelList];
    thumbnails=[NSCache new];thumbnails.countLimit=96;
    shelfBar=plate();[self.view addSubview:shelfBar];
    shelfSearch=[UITextField new];shelfSearch.placeholder=@"Название или услуга";shelfSearch.borderStyle=UITextBorderStyleRoundedRect;
    shelfSearch.clearButtonMode=UITextFieldViewModeWhileEditing;shelfSearch.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;
    [shelfSearch addTarget:self action:@selector(applyShelf) forControlEvents:UIControlEventEditingChanged];
    place(shelfBar,shelfSearch,6,4,197,38);
    shelfCategory=[self button:@"Категории" symbol:@"square.grid.2x2" action:@selector(endTyping) primary:NO];
    shelfCategory.showsMenuAsPrimaryAction=YES;place(shelfBar,shelfCategory,209,3,155,40);
    shelfFilter=[self button:@"Фильтры" symbol:@"line.3.horizontal.decrease" action:@selector(endTyping) primary:NO];
    shelfFilter.showsMenuAsPrimaryAction=YES;place(shelfBar,shelfFilter,370,3,122,40);
    shelfMode=[self button:@"Все" symbol:@"star" action:@selector(changeShelf) primary:NO];place(shelfBar,shelfMode,498,3,132,40);
    place(shelfBar,[self button:nil symbol:@"arrow.counterclockwise" action:@selector(resetShelf) primary:NO],635,3,42,40);
    shelfEmpty=label(@"Нет совпадений. Измените запрос или сбросьте фильтры.",14,UIFontWeightMedium,cloud());
    shelfEmpty.textAlignment=NSTextAlignmentCenter;modelList.backgroundView=shelfEmpty;
}
-(void)endTyping{[shelfSearch resignFirstResponder];}
-(void)changeShelf{cityShelf=(cityShelf+1)%3;[self applyShelf];}
-(void)resetShelf{cityShelf=shelfRule=0;selectedCategory=nil;shelfSearch.text=@"";[self applyShelf];}
-(void)applyShelf{
    auto &e=engine->economy;
    auto all=ca::metro::directory(e);
    NSMutableOrderedSet<NSString*> *groups=[NSMutableOrderedSet orderedSetWithObject:@"Все категории"];
    shelfEntries.clear();
    for(auto &item:all){
        NSString *group=CAString(ca::metro::categoryName(item).c_str());[groups addObject:group];
        if(selectedCategory&&![group isEqualToString:selectedCategory])continue;
        NSString *hay=CAString(ca::metro::searchText(item).c_str());
        if(shelfSearch.text.length&&![hay localizedCaseInsensitiveContainsString:shelfSearch.text])continue;
        if(cityShelf==1&&![starIDs containsObject:@(item.code)])continue;
        if(cityShelf==2&&![recentIDs containsObject:@(item.code)])continue;
        ca::city::Placement p;p.choice=item.plan;auto q=e.quote(p.sample());
        if((shelfRule==1&&!e.open(item.level))||(shelfRule==2&&e.open(item.level))||
           (shelfRule==3&&item.price>50000)||(shelfRule==4&&item.size>16)||(shelfRule==5&&item.capacity<50)||
           (shelfRule==6&&item.level>3)||(shelfRule==7&&q.upkeep>500)||
           (shelfRule==8&&!(item.plan.plant>=0||item.plan.recipe>=0||item.plan.civic>=0)))continue;
        shelfEntries.push_back(item);
    }
    if(cityShelf==2)std::stable_sort(shelfEntries.begin(),shelfEntries.end(),[&](const auto &a,const auto &b){
        return [recentIDs indexOfObject:@(a.code)]<[recentIDs indexOfObject:@(b.code)];
    });
    __weak Atlas *weakSelf=self;
    for(int pass=0;pass<2;pass++){
        NSArray *items=pass?@[@"Без ограничений",@"Доступные",@"С замком",@"До 50 000 ₽",@"Участок до 16 м",@"Вместимость от 50",@"До 3 уровня",@"До 500 ₽ в месяц",@"Производство и службы"] : groups.array;
        NSMutableArray *actions=[NSMutableArray array];
        for(int i=0;i<int(items.count);i++){
            NSString *title=items[i];
            [actions addObject:[UIAction actionWithTitle:title image:nil identifier:nil handler:^(UIAction *action){
                Atlas *owner=weakSelf;if(!owner)return;
                if(pass)owner->shelfRule=i;else owner->selectedCategory=i?title:nil;
                [owner endTyping];[owner applyShelf];
            }]];
        }
        UIButton *btn=pass?shelfFilter:shelfCategory;btn.menu=[UIMenu menuWithChildren:actions];
        UIButtonConfiguration *cfg=btn.configuration;cfg.title=pass?(shelfRule?items[shelfRule]:@"Фильтры"):(selectedCategory?:@"Категории");
        btn.configuration=cfg;btn.titleLabel.adjustsFontSizeToFitWidth=YES;
    }
    UIButtonConfiguration *cfg=shelfMode.configuration;cfg.title=(@[@"Все",@"Избранное",@"Недавние"])[cityShelf];shelfMode.configuration=cfg;
    shelfEmpty.hidden=!shelfEntries.empty();[modelList reloadData];modelList.contentOffset=CGPointZero;
}
-(NSInteger)collectionView:(UICollectionView*)view numberOfItemsInSection:(NSInteger)section{return shelfEntries.size();}
-(UICollectionViewCell*)collectionView:(UICollectionView*)view cellForItemAtIndexPath:(NSIndexPath*)path{
    UICollectionViewCell *cell=[view dequeueReusableCellWithReuseIdentifier:@"model" forIndexPath:path];
    UIView *body=cell.contentView;
    for(UIView *v in body.subviews.copy)[v removeFromSuperview];
    auto &item=shelfEntries.at(path.item);NSNumber *number=@(item.code);
    BOOL unlocked=engine->economy.open(item.level);
    body.layer.cornerRadius=13;body.backgroundColor=[UIColor colorWithWhite:1 alpha:.09];
    body.layer.borderWidth=item.code==ca::metro::code(engine->placement.choice)?2:0;body.layer.borderColor=mint().CGColor;
    UIImage *icon=[thumbnails objectForKey:number];
    if(!icon){
        auto pixels=ca::metro::thumbnail(item.plan);
        CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
        CGContextRef ctx=CGBitmapContextCreate(pixels.data(),128,96,8,512,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
        if(ctx){
            CGImageRef ref=CGBitmapContextCreateImage(ctx);
            if(ref){icon=[UIImage imageWithCGImage:ref];CGImageRelease(ref);}
            CGContextRelease(ctx);
        }
        CGColorSpaceRelease(space);
        if(icon)[thumbnails setObject:icon forKey:number];
    }
    UIImageView *image=[[UIImageView alloc] initWithImage:icon];image.alpha=unlocked?1:.4;place(body,image,4,4,64,48);
    UILabel *name=label(CAString(item.name.c_str()),12,UIFontWeightBold,cloud());name.numberOfLines=2;
    place(body,name,8,51,154,28);
    place(body,label(CAString(ca::metro::categoryName(item).c_str()),10,UIFontWeightMedium,mint()),7,78,156,15);
    place(body,label([NSString stringWithFormat:@"%lld ₽",item.price],12,UIFontWeightBold,cloud()),69,29,92,20);
    if(!unlocked)place(body,label([NSString stringWithFormat:@"🔒 Ур. %d",item.level],11,UIFontWeightBold,UIColor.systemOrangeColor),67,5,60,21);
    UIButton *star=[UIButton buttonWithType:UIButtonTypeSystem];star.tag=item.code;
    [star setImage:[UIImage systemImageNamed:[starIDs containsObject:number]?@"star.fill":@"star"] forState:UIControlStateNormal];
    star.tintColor=UIColor.systemYellowColor;[star addTarget:self action:@selector(starModel:) forControlEvents:UIControlEventTouchUpInside];
    place(body,star,127,0,43,38);body.alpha=unlocked?1:.7;return cell;
}
-(void)starModel:(UIButton*)b{
    NSNumber *n=@(b.tag);if([starIDs containsObject:n])[starIDs removeObject:n];else [starIDs addObject:n];
    [NSUserDefaults.standardUserDefaults setObject:starIDs forKey:@"stars12"];
    if(cityShelf==1)[self applyShelf];else [modelList reloadData];
}
-(void)collectionView:(UICollectionView*)view didSelectItemAtIndexPath:(NSIndexPath*)path{
    [self endTyping];engine->placement.choice=shelfEntries.at(path.item).plan;
    engine->galleryScale=1;[self describeModel];
}
