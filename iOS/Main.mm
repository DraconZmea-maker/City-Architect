#import <UIKit/UIKit.h>
#import <mach/mach.h>
#import <AVFoundation/AVFoundation.h>
#import <QuartzCore/QuartzCore.h>
#import "Renderer.hpp"
#include <memory>
#include "../Core/Projects.hpp"

// Foundation's %s uses the system encoding. All engine catalogues are UTF-8.
static NSString *CAString(const char *text){
    if(!text)return @"—";
    NSString *value=[NSString stringWithUTF8String:text];
    NSCAssert(value!=nil,@"Некорректная строка UTF-8");
    return value?:@"Ошибка UTF-8";
}
static UIColor *ink(){return [UIColor colorWithRed:.025 green:.105 blue:.15 alpha:.92];}
static UIColor *mint(){return [UIColor colorWithRed:.45 green:.95 blue:.78 alpha:1];}
static UIColor *cloud(){return [UIColor colorWithWhite:1 alpha:.96];}
static UILabel *label(NSString *title,CGFloat size,UIFontWeight weight,UIColor *color){
    UILabel *l=[UILabel new];l.text=title;l.textColor=color;
    l.font=[UIFont systemFontOfSize:size weight:weight];l.adjustsFontSizeToFitWidth=YES;l.minimumScaleFactor=.72;
    return l;
}
static UIView *plate(){
    UIView *p=[UIView new];p.backgroundColor=ink();p.layer.cornerRadius=17;
    p.layer.cornerCurve=kCACornerCurveContinuous;p.layer.borderWidth=.6;
    p.layer.borderColor=[UIColor colorWithWhite:1 alpha:.21].CGColor;
    return p;
}
static void place(UIView *parent,UIView *child,CGFloat x,CGFloat y,CGFloat w,CGFloat h){
    child.frame=CGRectMake(x,y,w,h);[parent addSubview:child];
}
#include "RoadIcons.hpp"
@interface Atlas : UIViewController<MTKViewDelegate,UIGestureRecognizerDelegate,UICollectionViewDataSource,UICollectionViewDelegate,UIDocumentPickerDelegate>
@end
@implementation Atlas {
    std::unique_ptr<ca::Renderer> engine;
    MTKView *canvas;
    NSString *projectID,*projectName;
    ca::PlayTime appTime,allCities,cityTime;
    double lastPlaySample,nextTimeSave,dayCheck;
    int realDay,timeWindow,projectPage;
    bool showPlayTime;
    NSMutableArray<NSString*> *techLog;
    double deviceFPS,actualRate;
    uint64_t footprint;
    double projectSeconds,lastAutosave;
    BOOL writingCity;
    int saveMinutes;
    UIView *projectShelf;
    dispatch_queue_t fileQueue;
    UIView *menu,*hud,*settings,*timePanel,*tools,*guide;
    UILabel *timeText,*fpsText,*distanceText;
    UIButton *weatherButton;
    UIButton *pauseButton,*sunButton,*speedButton,*censusButton;
    UIView *lifePanel,*lifeBar;
    UIScrollView *lifeScroll;
    UILabel *lifeTitle,*dateText,*headcount,*growth;
    NSMutableArray<UIView *> *meters;
    UIButton *residentList;
    uint32_t personKey;
    uint64_t roster;
    BOOL following;
    UIButton *stopFollow;
    uint32_t followCar;
    NSMutableArray<UIButton*> *crashButtons;
    int lifePage,lifeMode;
    UISlider *hourSlider;
    UIButton *financeButton,*payerButton,*cityMenu;
    int cityGroup,cityFilter,citySort,cityDensity,cityShelf,cityTool,cityChart,cityPeriod,cityTopic,shownLevel;
    uint64_t cityKey;
    NSString *cityQuery,*personQuery,*sectionQuery,*riftQuery;
    int districtID,personGroup,educationFilter,happyFilter,rosterOffset,sectionShelf,riftMode;
    BOOL filterDistrict;
    NSMutableArray<NSNumber*> *sectionStars,*sectionRecent;
    NSMutableArray<NSNumber*> *recentIDs,*starIDs,*cityKeys;
    NSMutableArray<UIButton*> *pins;
    double pinTime;
    NSString *layerQuery,*settingQuery;
    int riftCategory;
    float preferences[12];
    long long startFunds;
    UIView *regionPanel;ca::Region chosenRegion;CGFloat regionScroll;
    UIView *surveyBar;
    UILabel *surveyCaption;
    UIView *financePanel,*financeShade,*island;
    UILabel *riftCount;
    UIButton *financeBack;
    int priorTab,riftStart;
    NSMutableArray<NSDictionary*> *riftArchive;
    UIScrollView *financeBody,*financeTabs;
    UILabel *forecastText,*cashDelta,*cashText,*noticeText,*layerText;
    UISegmentedControl *difficulty;
    uint32_t followTruck,followUnit;
    UIButton *servicesEntry;
    int serviceGroup,callType,callLevel,callState;
    int dispatchTab,dispatchView,policeMode,dispatchAge,dispatchOffset;
    uint32_t dispatchTarget;
    NSString *dispatchQuery;
    BOOL dispatchDistrict;
    uint32_t lastCall;
    uint64_t postKey,signalKey;
    AVAudioPlayer *tones[12];
    double nextTone;
    int financeTab,graphPeriod,loanSize,loanMonths;
    BOOL municipal;
    double noticeEnd;
    size_t lastNotices;
    int noticeStamp,historyPage;
    UIButton *utilityEntry;
    UIView *utilityPanel;
    UILabel *utilityHint;
    uint64_t utilityKey;
    int resolution,frameLimit,slowSamples,performanceMode;
    UIScrollView *visuals;
    BOOL adaptiveScale,orbitMovie,photoMode;
    NSMutableArray<UIView *> *hiddenViews;
    float renderRatio;
    float sensitivity;
    BOOL inMenu,displayFPS;
    double last,measureStart;
    int frames;
    BOOL editingRoads,zoningUI;
    UIView *zonePanel,*zonePalette;
    UIButton *zoneEntry,*swapEditor,*zoneType;
    UILabel *zoneHint,*zoneArea,*zoneDetail;
    UISlider *brushScale;
    UISegmentedControl *bankSwitch;
    NSMutableArray<UIButton *> *zoneActions,*zoneItems;
    UITapGestureRecognizer *zoneTap;
    UILongPressGestureRecognizer *zoneStroke;
    ca::V strokeStart;
    UITapGestureRecognizer *inspectTap;
    UIView *propertyPanel;
    UILabel *propertyName,*propertyFacts;
    UIButton *upgradeButton,*removeButton;
    uint64_t inspected;
    int shownPhase;
    UIButton *buildEntry,*flowEntry,*placeConfirm;
    UICollectionView *modelList;
    std::vector<ca::metro::Entry> shelfEntries;
    UIButton *shelfCategory,*shelfFilter,*shelfMode,*paintChoice,*placeChoice;
    UILabel *shelfEmpty;
    UIView *shelfBar;
    UITextField *shelfSearch;
    NSString *selectedCategory;
    int shelfRule;
    NSCache<NSNumber*,UIImage*> *thumbnails;
    UIView *modelDetail,*placePanel,*flowPanel,*flowSettings;
    UISegmentedControl *toneControl;
    UILabel *modelTitle,*modelInfo,*galleryHint,*placeHint,*flowStats,*flowHint;
    NSMutableArray<UILabel *> *flowValues;

    UITapGestureRecognizer *extraTap;
    double lastTrace;
    UIView *roadPanel,*catalog,*snaps;
    UIButton *roadEntry,*roadSelect,*plainButton;
    NSMutableArray<UIButton *> *roadActions,*catalogItems;
    NSMutableArray<UIImage *> *catalogIcons;
    UIView *trajectory,*tune;
    UILabel *adjustName;
    UISlider *adjust;
    UISwitch *chainSwitch;
    UIButton *sideFlip;
    UIPanGestureRecognizer *controlDrag;
    int handleIndex;
    ca::V previousPoint;
    NSArray<NSString *> *modeNames;
    NSMutableArray<UIButton *> *modeItems;
    UILabel *roadHint,*roadStats,*roadQuote;
    UITapGestureRecognizer *roadTap;
    UILongPressGestureRecognizer *trace;
}
-(UIInterfaceOrientationMask)supportedInterfaceOrientations{return UIInterfaceOrientationMaskLandscape;}
-(BOOL)prefersStatusBarHidden{return YES;}
-(BOOL)prefersHomeIndicatorAutoHidden{return YES;}
-(UIButton*)button:(NSString*)title symbol:(NSString*)symbol action:(SEL)selector primary:(BOOL)primary {
    UIButton *b=[UIButton buttonWithType:UIButtonTypeSystem];
    UIButtonConfiguration *c=[UIButtonConfiguration filledButtonConfiguration];
    c.baseBackgroundColor=primary?mint():[UIColor colorWithWhite:1 alpha:.115];
    c.baseForegroundColor=primary?ink():cloud();
    c.cornerStyle=UIButtonConfigurationCornerStyleMedium;
    c.titleLineBreakMode=NSLineBreakByWordWrapping;c.title=title;c.image=symbol.length?[UIImage systemImageNamed:symbol]:nil;c.imagePadding=title.length?9:0;
    c.contentInsets=NSDirectionalEdgeInsetsMake(3,4,3,4);b.configuration=c;b.titleLabel.numberOfLines=2;b.titleLabel.adjustsFontSizeToFitWidth=YES;b.titleLabel.minimumScaleFactor=.7;
    [b addTarget:self action:selector forControlEvents:UIControlEventTouchUpInside];return b;
}
#include "PlayTime.inc"
-(void)viewDidLoad {
    [super viewDidLoad];
    techLog=[NSMutableArray array];
    appTime=[self readTime:@"app.time19"];allCities=[self readTime:@"cities.time19"];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(pauseTracking:) name:UIApplicationWillResignActiveNotification object:nil];
    fileQueue=dispatch_queue_create("ca.projects",DISPATCH_QUEUE_SERIAL);
    [NSUserDefaults.standardUserDefaults registerDefaults:@{@"saveMinutes":@5}];
    saveMinutes=(int)[NSUserDefaults.standardUserDefaults integerForKey:@"saveMinutes"];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(backgroundCity:) name:UIApplicationDidEnterBackgroundNotification object:nil];self.view.backgroundColor=ink();
    auto dev=MTLCreateSystemDefaultDevice();
    engine=std::make_unique<ca::Renderer>();
    engine->growth.autoTowers=![NSUserDefaults.standardUserDefaults boolForKey:@"disableRadioLink"];
    if(!dev||!engine->start(dev)){
        UILabel *l=label(@"Не удалось запустить Metal. Проверьте сборку и устройство.",18,UIFontWeightMedium,cloud());
        l.frame=self.view.bounds;l.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
        l.textAlignment=NSTextAlignmentCenter;[self.view addSubview:l];return;
    }
    NSUserDefaults *prefs=NSUserDefaults.standardUserDefaults;
    [prefs registerDefaults:@{@"scale":@1,@"shadows":@2,@"mirror":@1,@"fps":@YES,@"touch":@1.0}];
    resolution=int([prefs integerForKey:@"scale"]);engine->shadows=int([prefs integerForKey:@"shadows"]);
    engine->mirrors=int([prefs integerForKey:@"mirror"]);displayFPS=[prefs boolForKey:@"fps"];
    sensitivity=[prefs floatForKey:@"touch"];
    [prefs registerDefaults:@{@"autoNetworks":@7,@"utilityIncidents":@100,@"cabFare":@28}];
    auto &utilities=engine->networks;
    engine->editor.services=utilities.autoMask=int([prefs integerForKey:@"autoNetworks"])&7;
    utilities.accidentRate=std::clamp(int([prefs integerForKey:@"utilityIncidents"]),0,300);
    engine->growth.transit.cabFare=std::clamp(int([prefs integerForKey:@"cabFare"]),0,180);
    for(int k=0;k<12;++k){
        NSString *key=[NSString stringWithFormat:@"priority.%d",k];
        if([prefs objectForKey:key])utilities.priority[k]=std::clamp(int([prefs integerForKey:key]),0,10);
    }
    canvas=[[MTKView alloc] initWithFrame:self.view.bounds device:dev];
    canvas.colorPixelFormat=MTLPixelFormatBGRA8Unorm;canvas.depthStencilPixelFormat=MTLPixelFormatDepth32Float;
    canvas.autoResizeDrawable=NO;canvas.multipleTouchEnabled=YES;
    [self.view addSubview:canvas];
    UIPanGestureRecognizer *pan=[[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(move:)];
    pan.maximumNumberOfTouches=1;
    UIPanGestureRecognizer *tilt=[[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(tilt:)];
    tilt.minimumNumberOfTouches=2;tilt.maximumNumberOfTouches=2;
    UIPinchGestureRecognizer *pinch=[[UIPinchGestureRecognizer alloc] initWithTarget:self action:@selector(zoom:)];
    UIRotationGestureRecognizer *rotate=[[UIRotationGestureRecognizer alloc] initWithTarget:self action:@selector(turn:)];
    UITapGestureRecognizer *tap=[[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(doubleTap:)];
    tap.numberOfTapsRequired=2;
    for(UIGestureRecognizer *g in @[pan,tilt,pinch,rotate,tap]){
        g.delegate=self;[canvas addGestureRecognizer:g];
    }
    [self buildMenu];[self buildHUD];[self buildSettings];[self buildRoadControls];[self buildZones];[self buildPropertyPanel];[self buildLibrary];[self buildCensus];[self buildEconomy];
    [extraTap requireGestureRecognizerToFail:pan];
    [extraTap requireGestureRecognizerToFail:tap];
    [inspectTap requireGestureRecognizerToFail:tap];
    [inspectTap requireGestureRecognizerToFail:pan];
    [zoneTap requireGestureRecognizerToFail:tap];
    [zoneTap requireGestureRecognizerToFail:pan];
    [zoneTap requireGestureRecognizerToFail:zoneStroke];
    [pan requireGestureRecognizerToFail:zoneStroke];
    [roadTap requireGestureRecognizerToFail:controlDrag];
    [pan requireGestureRecognizerToFail:controlDrag];
    [roadTap requireGestureRecognizerToFail:tap];
    [roadTap requireGestureRecognizerToFail:pan];
    [roadTap requireGestureRecognizerToFail:trace];
    [pan requireGestureRecognizerToFail:trace];
    crashButtons=[NSMutableArray array];
    stopFollow=[self button:@"Выйти из наблюдения" symbol:@"xmark" action:@selector(endFollow) primary:YES];
    stopFollow.hidden=YES;[self.view addSubview:stopFollow];
    [self showMenu];
    canvas.delegate=self;
}
-(void)buildMenu {
    menu=plate();[self.view addSubview:menu];
    UIImageView *art=[[UIImageView alloc] initWithImage:[UIImage imageNamed:@"Icon60@3x.png"]];
    art.layer.cornerRadius=12;art.clipsToBounds=YES;
    place(menu,art,18,16,54,54);
    place(menu,label(@"CITY  ARCHITECT",23,UIFontWeightHeavy,cloud()),85,14,268,32);
    place(menu,label(@"0.21    /    ГОРОДСКОЙ СИМУЛЯТОР",12,UIFontWeightBold,mint()),86,45,315,21);
    NSArray *titles=@[@"Продолжить",@"Мои города",@"Новый город",@"Выбор карты",@"Генератор карт",@"Настройки"];
    NSArray *icons=@[@"play.fill",@"building.2",@"plus",@"map",@"mountain.2",@"gearshape"];
    SEL actions[]={@selector(continueProject),@selector(myCities),@selector(newProject),@selector(newProject),@selector(startGenerator),@selector(openSettings)};
    for(int j=0;j<6;j++)place(menu,[self button:titles[j] symbol:icons[j] action:actions[j] primary:j==0],16+201*(j%2),83+54*(j/2),194,48);
    place(menu,[self button:@"Об игре" symbol:@"info.circle" action:@selector(aboutCity) primary:NO],16,251,395,45);
    menu.alpha=0;[UIView animateWithDuration:.32 animations:^{self->menu.alpha=1;}];
}
-(void)aboutCity{
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"City Architect · 0.21" message:@"Автономный градостроительный симулятор. Начните с дороги и жилых зон. Проверьте доступность воды, электричества и рабочих мест в разделе информационных карт." preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"Закрыть" style:UIAlertActionStyleCancel handler:nil]];
    [self presentViewController:a animated:YES completion:nil];
}
-(void)buildHUD {
    hud=[UIView new];hud.userInteractionEnabled=NO;[self.view addSubview:hud];
    fpsText=label(@"— FPS",13,UIFontWeightBold,mint());fpsText.backgroundColor=ink();
    fpsText.textAlignment=NSTextAlignmentCenter;fpsText.layer.cornerRadius=12;fpsText.clipsToBounds=YES;
    [hud addSubview:fpsText];
    timePanel=plate();[self.view addSubview:timePanel];
    sunButton=[self button:nil symbol:@"sun.max.fill" action:@selector(nextTime) primary:NO];
    sunButton.accessibilityLabel=@"Сменить время суток";
    place(timePanel,sunButton,5,5,44,44);
    timeText=label(@"08:30",17,UIFontWeightBold,cloud());
    timeText.font=[UIFont monospacedDigitSystemFontOfSize:17 weight:UIFontWeightBold];
    place(timePanel,timeText,59,5,60,44);
    hourSlider=[UISlider new];hourSlider.minimumValue=0;hourSlider.maximumValue=23.99;
    hourSlider.minimumTrackTintColor=mint();hourSlider.accessibilityLabel=@"Время суток";
    [hourSlider addTarget:self action:@selector(changeHour:) forControlEvents:UIControlEventValueChanged];
    place(timePanel,hourSlider,119,5,60,44);
    weatherButton=[self button:nil symbol:nil action:@selector(openForecast) primary:NO];
    weatherButton.accessibilityLabel=@"Прогноз погоды";place(timePanel,weatherButton,182,5,76,44);
    pauseButton=[self button:nil symbol:@"pause.fill" action:@selector(pause) primary:YES];
    pauseButton.accessibilityLabel=@"Пауза времени";
    place(timePanel,pauseButton,261,5,44,44);
    tools=plate();[self.view addSubview:tools];
    NSArray *names=@[@"Главное меню",@"Настройки",@"Вернуть камеру",@"Управление"];
    NSArray *symbols=@[@"house.fill",@"slider.horizontal.3",@"scope",@"questionmark"];
    SEL actions[]={@selector(showMenu),@selector(openSettings),@selector(reset),@selector(help)};
    for(int i=0;i<4;i++){
        UIButton *b=[self button:nil symbol:symbols[i] action:actions[i] primary:NO];
        b.accessibilityLabel=names[i];place(tools,b,5+49*i,5,44,44);
    }
    distanceText=label(@"",13,UIFontWeightSemibold,cloud());distanceText.textAlignment=NSTextAlignmentCenter;
    distanceText.backgroundColor=ink();distanceText.clipsToBounds=YES;distanceText.layer.cornerRadius=12;
    [hud addSubview:distanceText];
    guide=plate();[self.view addSubview:guide];
    place(guide,label(@"Камера",18,UIFontWeightBold,mint()),18,10,230,26);
    NSArray *tips=@[@"Один палец — перемещение",@"Сведите или разведите два пальца — зум",@"Поверните два пальца — вращение",@"Два пальца вверх или вниз — наклон",@"Двойное касание — приблизить точку"];
    for(int i=0;i<5;i++)place(guide,label(tips[i],14,UIFontWeightMedium,cloud()),18,42+23*i,302,21);
    UIButton *close=[self button:nil symbol:@"xmark" action:@selector(help) primary:NO];
    close.accessibilityLabel=@"Закрыть подсказки";place(guide,close,289,5,42,39);
}
#include "Visuals.inc"
-(void)buildSettings {
    settings=plate();[self.view addSubview:settings];
    place(settings,label(@"Настройки",23,UIFontWeightBold,cloud()),20,12,250,34);
    NSArray *names=@[@"Разрешение",@"Тени",@"Отражения"];
    NSArray *options=@[@[@"60 %",@"80 %",@"100 %"],@[@"Выкл.",@"1024",@"2048"],@[@"Небо",@"¼ кадра",@"½ кадра"]];
    int initial[]={resolution,engine->shadows,engine->mirrors};
    for(int i=0;i<3;i++){
        place(settings,label(names[i],15,UIFontWeightMedium,cloud()),20,55+i*43,133,35);
        UISegmentedControl *s=[[UISegmentedControl alloc] initWithItems:options[i]];
        s.selectedSegmentIndex=initial[i];s.tag=i;s.selectedSegmentTintColor=mint();
        [s setTitleTextAttributes:@{NSForegroundColorAttributeName:cloud()} forState:UIControlStateNormal];
        [s setTitleTextAttributes:@{NSForegroundColorAttributeName:ink()} forState:UIControlStateSelected];
        [s addTarget:self action:@selector(quality:) forControlEvents:UIControlEventValueChanged];
        place(settings,s,157,55+i*43,252,35);
    }
    place(settings,label(@"Чувствительность",14,UIFontWeightMedium,cloud()),20,184,137,38);
    UISlider *s=[UISlider new];s.minimumValue=.45;s.maximumValue=2;s.value=sensitivity;s.minimumTrackTintColor=mint();
    [s addTarget:self action:@selector(touchSpeed:) forControlEvents:UIControlEventValueChanged];
    place(settings,s,160,184,245,38);
    place(settings,label(@"Счётчик FPS",15,UIFontWeightMedium,cloud()),20,234,124,34);
    UISwitch *sw=[UISwitch new];sw.on=displayFPS;sw.onTintColor=mint();
    [sw addTarget:self action:@selector(fps:) forControlEvents:UIControlEventValueChanged];place(settings,sw,158,235,51,32);
    place(settings,[self button:@"Готово" symbol:@"checkmark" action:@selector(closeSettings) primary:YES],255,228,154,44);
    hiddenViews=[NSMutableArray array];[self setupVisuals];settings.hidden=YES;
}
-(void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];if(!canvas)return;
    CGRect b=self.view.bounds;canvas.frame=b;hud.frame=b;
    CGFloat scale=self.view.window.screen.scale;if(scale<=0)scale=UIScreen.mainScreen.scale;
    scale*=(.6+.2*resolution)*std::min(renderRatio,performanceMode==4?.78f:1.f);
    CGSize size=CGSizeMake(round(b.size.width*scale),round(b.size.height*scale));
    if(!CGSizeEqualToSize(canvas.drawableSize,size))canvas.drawableSize=size;
    CGRect s=UIEdgeInsetsInsetRect(b,self.view.safeAreaInsets);
    CGFloat x=s.origin.x+12,y=s.origin.y+10,r=CGRectGetMaxX(s)-12,bot=CGRectGetMaxY(s)-6;
    menu.frame=CGRectMake(x+8,CGRectGetMidY(s)-156,427,312);
    stopFollow.frame=CGRectMake(CGRectGetMidX(s)-115,y+60,230,44);
    financeShade.frame=b;
    CGFloat fit=MIN(.82+.32*preferences[6],MIN((s.size.width-8)/640.,(s.size.height-6)/324.));
    financePanel.bounds=CGRectMake(0,0,640,324);financePanel.center=CGPointMake(CGRectGetMidX(s),CGRectGetMidY(s));
    financePanel.alpha=.62+.38*preferences[7];lifePanel.alpha=.62+.38*preferences[8];
    financePanel.transform=CGAffineTransformMakeScale(fit,fit);
    financeButton.frame=CGRectMake(x,y+60,202,53);
    cityMenu.frame=CGRectMake(x+207,y+60,114,49);
    surveyBar.frame=CGRectMake(CGRectGetMidX(s)-310,bot-61,620,60);
    noticeText.frame=CGRectMake(x,y+117,MIN(343.,r-x-335),36);
    layerText.frame=CGRectMake(x,y+156,290,40);
    payerButton.frame=CGRectMake(CGRectGetMidX(s)-270,bot-110,210,43);
    settings.frame=CGRectMake(CGRectGetMidX(s)-215,CGRectGetMidY(s)-144,430,288);
    CGFloat paneHeight=MIN(350.,s.size.height-10);
    visuals.frame=CGRectMake(CGRectGetMidX(s)-215,CGRectGetMidY(s)-paneHeight*.5,430,paneHeight);
    timePanel.frame=CGRectMake(x,y,310,54);tools.frame=CGRectMake(r-201,bot-54,201,54);
    fpsText.frame=CGRectMake(r-103,y,103,32);distanceText.frame=CGRectMake(x,bot-34,152,34);
    [self layoutRoadControls:s];[self layoutZones:s];[self layoutExtras:s];
    propertyPanel.frame=CGRectMake(r-278,y+57,278,244);
    CGFloat lifeScale=MIN(1.,MAX(.5,(r-x-400)/304.));
    lifeBar.bounds=CGRectMake(0,0,304,54);lifeBar.center=CGPointMake(x+316+152*lifeScale,y+27);
    lifeBar.transform=CGAffineTransformMakeScale(lifeScale,lifeScale);
    lifePanel.frame=CGRectMake(r-334,y+57,334,MIN(276.,bot-y-116));
    lifeScroll.frame=CGRectMake(0,44,334,lifePanel.bounds.size.height-47);
    guide.frame=CGRectMake(CGRectGetMidX(s)-169,CGRectGetMidY(s)-83,338,166);
}
-(void)syncPanels {
    BOOL hide=inMenu||!settings.hidden;
    hud.hidden=hide;tools.hidden=hide;timePanel.hidden=hide;menu.hidden=!inMenu||!settings.hidden;
    zoneEntry.hidden=roadEntry.hidden=tools.hidden=distanceText.hidden=hide||editingRoads||zoningUI;
    roadPanel.hidden=hide||!editingRoads;
    swapEditor.hidden=plainButton.hidden=hide||(!editingRoads&&!zoningUI);
    zonePanel.hidden=hide||!zoningUI;zonePalette.hidden=YES;
    [self dismissProperty];inspectTap.enabled=!hide&&!zoningUI&&!editingRoads;
    [self updateZoneUI];
    [self closePopups];
    guide.hidden=YES;fpsText.hidden=!displayFPS;canvas.userInteractionEnabled=!hide;
    [self syncExtra];[self closeLife];
    lifeBar.hidden=hide||editingRoads||zoningUI||engine->gallery||engine->placement.active||engine->trafficMap||engine->networks.tool>=0;
    cityMenu.hidden=financeButton.hidden=lifeBar.hidden||cityTool;
    surveyBar.hidden=!cityTool||hide;
    if(cityTool){inspectTap.enabled=YES;tools.hidden=roadEntry.hidden=zoneEntry.hidden=servicesEntry.hidden=utilityEntry.hidden=buildEntry.hidden=flowEntry.hidden=distanceText.hidden=YES;}
    layerText.hidden=lifeBar.hidden||(!engine->economy.layer&&!engine->industry.layer&&!engine->networks.layer&&!engine->response.layer&&!engine->growth.layer);
    payerButton.hidden=hide||!engine->placement.active;
    noticeText.hidden=YES;[self hidePins];
    [self refreshCensus];[self updateCash];
    canvas.preferredFramesPerSecond=hide?30:frameLimit;
    measureStart=0;frames=0;
}
-(void)showMenu{inMenu=YES;[self syncPanels];}
-(void)start{
    auto &e=engine->economy;
    if(!e.begun){
        e.begin(ca::money::Difficulty(difficulty.selectedSegmentIndex));
        if(startFunds&&!e.unlimited())e.cash=e.initial=startFunds;
        startFunds=0;engine->growth.attach(engine->civicWorld());
        e.attach(engine->population,engine->district);difficulty.enabled=NO;
        auto &world=*engine;
        world.industry.attach(world.surface,world.population,world.district);
        if(world.editor.graph.edges.empty()){
            int extent=world.surface.region.extent;
            for(int port=0;port<world.surface.region.connections;port++){
            ca::V start{-2047,0,300},finish{-610,0,300};
            if(world.surface.region.kind){
                float best=-1e6f;
                for(int axis=0;axis<2;axis++)for(int sign:{-1,1})for(int i=-extent+200;i<=extent-200;i+=48){
                    if(world.surface.region.connections>1&&port!=axis*2+(sign>0))continue;
                    auto point=[&](int n){float a=sign*(extent-1.f-n*8);return axis?ca::V{float(i),0,a}:ca::V{a,0,float(i)};};
                    float score=0,prior=0;
                    for(int n=0;n<=extent/24;n++){
                        auto p=point(n);float h=world.surface.ground(p.x,p.z);
                        if(h<1)score-=1000;
                        if(n)score-=fabsf(h-prior);prior=h;
                    }
                    if(score>best){start=point(0);finish=point(extent/24);best=score;}
                }
            }
            world.editor.graph.add(0,ca::road::route(world.surface,{start,finish},ca::road::Line));
            world.editor.graph.edges.back().services=world.editor.services;
            if(!port){world.target.x=finish.x;world.target.z=finish.z;world.target.distance=370;}
            }
            world.rebuildStreets();
        }
    }
    if(!projectID){projectID=NSUUID.UUID.UUIDString;projectName=@"Речная долина";}
    lastAutosave=CACurrentMediaTime();inMenu=NO;[self syncPanels];
}
-(void)openSettings{settings.hidden=NO;[self syncPanels];}
-(void)closeSettings{visuals.hidden=YES;settings.hidden=YES;[self syncPanels];}
-(void)endFollow{
    engine->response.follow=0;followCar=followTruck=followUnit=0;following=NO;orbitMovie=NO;stopFollow.hidden=YES;
}
-(void)reset{[self endFollow];engine->target=ca::Orbit{};}
-(void)help{[self closeLife];[self dismissProperty];guide.hidden=!guide.hidden;}
-(void)pause{
    engine->clock.running=!engine->clock.running;
    UIButtonConfiguration *c=pauseButton.configuration;
    c.image=[UIImage systemImageNamed:engine->clock.running?@"pause.fill":@"play.fill"];pauseButton.configuration=c;
    pauseButton.accessibilityLabel=engine->clock.running?@"Пауза времени":@"Продолжить время";
}
-(void)setCityHour:(double)hour{
    auto &p=engine->population;
    int minute=std::clamp(int(hour*60),0,1439);
    p.setTime(minute);
    engine->backlog=0;
    engine->clock.hour=p.solarHour();
    engine->climate.now=engine->climate.forecast(p.minute);
    engine->growth.temperature=int(roundf(engine->climate.now.temp));
    engine->climate.last=-1;
}
-(void)nextTime{[self setCityHour:fmod(floor(engine->clock.hour/6+1)*6,24.)];}
-(void)changeHour:(UISlider*)s{[self setCityHour:s.value];}
-(void)quality:(UISegmentedControl*)s{
    int value=int(s.selectedSegmentIndex);
    if(s.tag==0){resolution=value;engine->trafficSim.settings.factor=1;[self.view setNeedsLayout];}
    if(s.tag==1)engine->shadows=value;
    if(s.tag==2)engine->mirrors=value;
    [NSUserDefaults.standardUserDefaults setInteger:value forKey:(@[@"scale",@"shadows",@"mirror"])[s.tag]];
}
-(void)touchSpeed:(UISlider*)s{sensitivity=s.value;[NSUserDefaults.standardUserDefaults setFloat:s.value forKey:@"touch"];}
-(void)fps:(UISwitch*)s{displayFPS=s.on;[NSUserDefaults.standardUserDefaults setBool:s.on forKey:@"fps"];}
-(BOOL)gestureRecognizer:(UIGestureRecognizer*)a shouldRecognizeSimultaneouslyWithGestureRecognizer:(UIGestureRecognizer*)b{
    if(a==extraTap||b==extraTap||a==inspectTap||b==inspectTap)return NO;
    if(a==zoneTap||b==zoneTap||a==zoneStroke||b==zoneStroke)return NO;
    if(a==controlDrag||b==controlDrag)return NO;
    if(a==roadTap||b==roadTap||a==trace||b==trace)return NO;
    return a.view==canvas&&b.view==canvas;
}
-(void)move:(UIPanGestureRecognizer*)g{
    [self endFollow];CGPoint p=[g translationInView:canvas];[g setTranslation:CGPointZero inView:canvas];
    if(engine->gallery){engine->galleryYaw-=p.x*.013f;return;}
    if(g.numberOfTouches==1)engine->target.pan(p.x*sensitivity*(.3+1.4*preferences[9]),p.y*sensitivity*(.3+1.4*preferences[9]),canvas.bounds.size.height);
}
-(void)tilt:(UIPanGestureRecognizer*)g{
    if(engine->gallery)return;
    [self endFollow];CGPoint p=[g translationInView:canvas];[g setTranslation:CGPointZero inView:canvas];
    if(g.numberOfTouches==2){engine->target.pitch+=p.y*.004*sensitivity*(.3+1.4*preferences[11]);engine->target.limit();}
}
-(void)zoom:(UIPinchGestureRecognizer*)g{
    if(engine->gallery){engine->galleryScale=std::clamp(engine->galleryScale/float(g.scale),.42f,2.5f);g.scale=1;return;}
    engine->target.distance/=powf(fmaxf(.1f,g.scale),sensitivity*(.3+1.4*preferences[10]));engine->target.limit();g.scale=1;
}
-(void)turn:(UIRotationGestureRecognizer*)g{
    if(engine->gallery){engine->galleryYaw+=g.rotation;g.rotation=0;return;}
    [self endFollow];engine->target.yaw+=g.rotation*sensitivity*(.3+1.4*preferences[11]);g.rotation=0;}
-(void)doubleTap:(UITapGestureRecognizer*)g{
    if(photoMode){
        for(UIView *v in hiddenViews)v.hidden=NO;
        [hiddenViews removeAllObjects];photoMode=NO;measureStart=0;frames=0;return;
    }
    if(engine->gallery){engine->galleryScale=1;return;}
    CGPoint p=[g locationInView:canvas];CGSize b=canvas.bounds.size;
    [self endFollow];engine->target.pan(b.width/2-p.x,b.height/2-p.y,b.height);
    engine->target.distance*=.62f;engine->target.limit();
}
-(void)mtkView:(MTKView*)v drawableSizeWillChange:(CGSize)size{}
-(void)drawInMTKView:(MTKView*)view {
    double now=CACurrentMediaTime(),dt=last?std::min(now-last,.1):0;last=now;
    if(orbitMovie&&!inMenu&&settings.hidden)engine->target.yaw+=.087f*dt;
    if(followCar){
        auto *v=engine->civicWorld().agent(followCar);
        if(v&&v->step!=ca::traffic::Done){engine->target.x=v->p.x;engine->target.z=v->p.z;}
        else followCar=0;
    }else if(followUnit){
        bool found=false;
        for(auto &v:engine->trafficSim.agents)if(v.unit==followUnit){
            engine->target.x=v.p.x;engine->target.z=v.p.z;engine->target.limit();found=true;break;
        }
        if(!found)followUnit=0;
    }else if(followTruck){
        bool found=false;
        for(auto &v:engine->trafficSim.agents)if(v.freight==followTruck){
            engine->target.x=v.p.x;engine->target.z=v.p.z;engine->target.limit();found=true;break;
        }
        if(!found)followTruck=0;
    }else if(following&&engine->population.alive(personKey)){
        auto q=engine->population.location(personKey,engine->trafficSim);
        engine->target.x=q.x;engine->target.z=q.z;engine->target.limit();
    }
    if(!inMenu&&!projectShelf){

        if(saveMinutes>0&&!writingCity&&!engine->gallery&&now-lastAutosave>=60*saveMinutes)[self saveCity];
    }
    bool running=engine->clock.running;
    if(self.presentedViewController||projectShelf||regionPanel||cityTool==15||engine->grading||inMenu||!financePanel.hidden||!settings.hidden||hourSlider.tracking||engine->gallery||!flowSettings.hidden)engine->clock.running=false;
    if(UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)engine->clock.running=false;
    [self trackTime:now];
    if(now>nextTone){nextTone=now+.2;[self ambientAudio];}
    bool drew=engine->render(view,dt);engine->clock.running=running;
    if(!engine->snapshot&&!view.framebufferOnly)view.framebufferOnly=YES;
    [self updatePins];
    stopFollow.hidden=photoMode||inMenu||!financePanel.hidden||!settings.hidden||projectShelf||!(followCar||followUnit||followTruck||following||engine->response.follow);
    [self crashMarkers];
    if(!drew||hud.hidden)return;
    if(inspected)[self refreshProperty];
    if(!measureStart)measureStart=now;
    else frames++;
    if(now-measureStart>=.5){
        float fps=float(frames/(now-measureStart));
        if(financePanel.hidden&&!inMenu){deviceFPS=fps;actualRate=engine->simulated/(now-measureStart);}
        task_vm_info_data_t vm{};mach_msg_type_number_t countVM=TASK_VM_INFO_COUNT;
        if(task_info(mach_task_self(),TASK_VM_INFO,(task_info_t)&vm,&countVM)==KERN_SUCCESS)footprint=vm.phys_footprint;
        if(engine->missingBatch()>=0)[self recordEvent:[NSString stringWithFormat:@"Не создана модель или буфер квартала %d",engine->takeMissingBatch()]];
        engine->trafficSim.settings.measure(fps);
        if(adaptiveScale&&fps>1){
            float targetRates[]={20,20,26,48,19};
            float floors[]={.9f,.8f,.68f,.6f,.54f};
            if(fps<std::min(targetRates[performanceMode],.91f*frameLimit))slowSamples=std::max(0,slowSamples)+1;
            else if(fps>frameLimit*.92f)slowSamples=std::min(0,slowSamples)-1;
            else slowSamples=0;
            if(slowSamples>=3||slowSamples<=-8){
                float next=std::clamp(renderRatio+(slowSamples>0?-.08f:.04f),floors[performanceMode],performanceMode==4?.78f:1.f);
                if(next!=renderRatio){renderRatio=next;[self.view setNeedsLayout];}
                slowSamples=0;
            }
        }
        if(engine->trafficMap)[self updateFlow];
        [self refreshCensus];[self updateCash];
        auto &network=engine->networks;
        if(network.inspected&&network.layer==2+network.inspectedChannel*2)
            layerText.text=CAString(network.diagnosis.c_str());
        if(engine->clock.running&&!inMenu&&financePanel.hidden){
            double actual=engine->simulated/(now-measureStart);
            int wanted=engine->population.speed;
            UIButtonConfiguration *speed=speedButton.configuration;
            speedButton.accessibilityValue=[NSString stringWithFormat:@"Фактически ×%.1f",actual];
            speed.title=[NSString stringWithFormat:@"×%d",wanted];
            speedButton.configuration=speed;
        }
        fpsText.text=[NSString stringWithFormat:@"%.0f FPS ×%.1f",frames/(now-measureStart),engine->simulated/(now-measureStart)];engine->simulated=0;
        measureStart=now;frames=0;
    }
    int minute=engine->population.hour();
    if(timeText.tag!=minute+1){
        timeText.tag=minute+1;
        timeText.text=[NSString stringWithFormat:@"%02d:%02d",minute/60,minute%60];
        if(!hourSlider.tracking)hourSlider.value=engine->clock.hour;
        auto &sky=engine->climate.now;
        UIButtonConfiguration *wc=weatherButton.configuration;
        wc.title=[NSString stringWithFormat:@"%d°",int(roundf(sky.temp))];
        wc.image=[UIImage systemImageNamed:sky.rain>0?(sky.snow()?@"snowflake":@"cloud.rain.fill"):sky.cloud>.6?@"cloud.fill":@"sun.max.fill"];
        wc.imagePadding=2;wc.contentInsets=NSDirectionalEdgeInsetsMake(2,2,2,2);weatherButton.configuration=wc;
        UIButtonConfiguration *c=sunButton.configuration;
        c.image=[UIImage systemImageNamed:minute>=360&&minute<1080?@"sun.max.fill":@"moon.stars.fill"];sunButton.configuration=c;
    }

    int dist=int(engine->camera.distance);
    if(distanceText.tag!=dist){
        distanceText.tag=dist;distanceText.text=[NSString stringWithFormat:@"Дистанция  %d м",dist];
    }
}
#include "Projects.inc"
#include "Regions.inc"
#include "Relief.inc"
#include "Expansion.inc"
#include "Services.inc"
#include "Utilities.inc"
#include "Finance.inc"
#include "Trajectory.inc"
#include "RoadControls.inc"
#include "ZoningControls.inc"
#include "Census.inc"
#include "Property.inc"
#include "Flow.inc"
#include "Shelf.inc"
#include "Catalogue.inc"
@end

@interface App : UIResponder<UIApplicationDelegate>
@property(nonatomic,strong) UIWindow *window;
@end
@implementation App
-(BOOL)application:(UIApplication*)application didFinishLaunchingWithOptions:(NSDictionary*)options {
    self.window=[[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds];
    self.window.rootViewController=[Atlas new];[self.window makeKeyAndVisible];return YES;
}
@end
int main(int argc,char **argv){
    @autoreleasepool{return UIApplicationMain(argc,argv,nil,NSStringFromClass([App class]));}
}
