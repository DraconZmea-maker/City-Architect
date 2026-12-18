#pragma once
// Each icon is a miniature lane diagram generated from the same cross section as the road.
static UIImage *streetIcon(int kind){
    const auto k=ca::road::types[kind];
    UIGraphicsImageRenderer *renderer=[[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(42,38)];
    UIImage *image=[renderer imageWithActions:^(UIGraphicsImageRendererContext *context){
        CGContextRef c=context.CGContext;
        auto fill=[&](CGFloat x,CGFloat y,CGFloat w,CGFloat h,UIColor *color){
            CGContextSetFillColorWithColor(c,color.CGColor);
            CGContextFillRect(c,CGRectMake(x,y,w,h));
        };
        [[UIBezierPath bezierPathWithRoundedRect:CGRectMake(0,0,42,38) cornerRadius:8] addClip];
        fill(0,0,42,38,[UIColor colorWithRed:.17 green:.36 blue:.31 alpha:1]);
        CGFloat width=MIN(40.,14+k.width*.85),left=(42-width)/2;
        UIColor *white=[UIColor colorWithWhite:.95 alpha:1];
        UIColor *gold=[UIColor colorWithRed:1 green:.76 blue:.28 alpha:1];
        fill(left,0,width,38,[UIColor colorWithWhite:k.express?.46:.76 alpha:1]);
        if(kind==ca::road::walk){
            fill(left+2,0,width-4,38,[UIColor colorWithRed:.79 green:.68 blue:.53 alpha:1]);
            UIImage *ped=[UIImage systemImageNamed:@"figure.walk"];
            [[ped imageWithTintColor:ink() renderingMode:UIImageRenderingModeAlwaysOriginal] drawInRect:CGRectMake(12,8,18,22)];
        }else if(kind==ca::road::dirt){
            fill(left,0,width,38,[UIColor colorWithRed:.66 green:.45 blue:.27 alpha:1]);
            for(int j=0;j<4;j++)fill(left+2+5*j,0,2,38,[UIColor colorWithWhite:0 alpha:.23]);
        }else{
            CGFloat edge=left+3,roadWidth=width-6;
            fill(edge,0,roadWidth,38,[UIColor colorWithWhite:k.express?.14:.25 alpha:1]);
            for(int j=1;j<k.lanes;j++){
                CGFloat x=edge+roadWidth*j/k.lanes;
                if(j*2==k.lanes&&!k.oneWay)fill(x-.8,0,1.6,38,gold);
                else for(int y=0;y<38;y+=8)fill(x-.5,y,1,4,white);
            }
            if(k.express)for(CGFloat x:{edge,edge+roadWidth-1})fill(x,0,1,38,white);
            if(k.oneWay)for(int i=0;i<2;i++){
                auto arrow=[[UIImage systemImageNamed:@"arrow.up"] imageWithTintColor:white renderingMode:UIImageRenderingModeAlwaysOriginal];
                [arrow drawInRect:CGRectMake(edge+i*roadWidth/2,10,roadWidth/2,18)];
            }
        }
    }];
    return [image imageWithRenderingMode:UIImageRenderingModeAlwaysOriginal];
}

static UIImage *trajectoryIcon(int tag){
    UIGraphicsImageRenderer *renderer=[[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(46,30)];
    UIImage *image=[renderer imageWithActions:^(UIGraphicsImageRendererContext *context){
        CGContextRef c=context.CGContext;
        CGContextSetStrokeColorWithColor(c,mint().CGColor);
        CGContextSetFillColorWithColor(c,cloud().CGColor);
        CGContextSetLineCap(c,kCGLineCapRound);CGContextSetLineJoin(c,kCGLineJoinRound);
        CGContextSetLineWidth(c,2.5);
        auto start=[&](int x,int y){CGContextMoveToPoint(c,x,y);};
        auto line=[&](int x,int y){CGContextAddLineToPoint(c,x,y);};
        auto dot=[&](int x,int y){CGContextFillEllipseInRect(c,CGRectMake(x-2.5,y-2.5,5,5));};
        if(tag==0||tag==7){
            start(5,23);line(39,6);if(tag==7){start(9,28);line(43,11);}
            dot(5,23);dot(39,6);
        }else if(tag==1){
            start(4,24);CGContextAddQuadCurveToPoint(c,6,4,40,5);dot(4,24);dot(40,5);dot(8,6);
        }else if(tag==2){
            start(4,24);line(18,24);line(18,6);line(41,6);dot(18,24);dot(18,6);
        }else if(tag==3||tag==6){
            start(4,23);CGContextAddCurveToPoint(c,12,-22,30,51,42,6);
            if(tag==6){dot(4,23);dot(16,8);dot(30,21);dot(42,6);}
        }else if(tag==4){
            start(5,9);line(39,9);line(33,3);start(39,21);line(5,21);line(11,27);
        }else if(tag==8){
            CGContextStrokeEllipseInRect(c,CGRectMake(12,4,22,22));
            start(2,15);line(12,15);start(34,15);line(44,15);start(23,0);line(23,4);start(23,26);line(23,30);
        }else{
            start(2,15);line(44,15);start(23,2);line(23,28);
            if(tag==9)for(int i:{10,24})for(int j:{2,16})CGContextStrokeEllipseInRect(c,CGRectMake(i,j,12,12));
            if(tag==10){start(5,15);line(23,3);line(41,15);line(23,27);line(5,15);}
            if(tag==11){CGContextStrokeEllipseInRect(c,CGRectMake(7,15,16,13));start(23,26);line(40,15);}
        }
        CGContextStrokePath(c);
    }];
    return [image imageWithRenderingMode:UIImageRenderingModeAlwaysOriginal];
}
