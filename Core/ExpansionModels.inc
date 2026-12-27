        if(a.design.project>=0){
            int t=a.design.project;auto &spec=metro::list[t];int g=spec.group;
            V band=V{.12f+.17f*(g%4),.37f+.15f*(g%3),.73f-.13f*(g%5)};
            if(t==metro::Park||t==metro::Square||t==metro::Court||t==metro::Stadium){
                add(0,.01f,0,width-.5f,.14f,depth-.5f,{.23f,.58f,.26f},Lawn);
                for(float s:{-1.f,1.f}){
                    add(s*width*.35f,.2f,0,.5f,.22f,depth*.8f,white);
                    if(g==metro::Sport)add(s*width*.41f,.15f,0,width*.12f,t==metro::Court?1:4,depth*.65f,band);
                    else for(float i:{-1.f,0.f,1.f})add(s*width*.32f,1,i*depth*.31f,2.4f,3,2.4f,{.14f,.47f,.23f},Leaf,Crown);
                }
                return;
            }
            if(g>=metro::Winter){
                float w=width*.84f,d=depth*.82f;
                add(0,.01f,0,w,.14f,d,gray,Concrete);
                V safety{1,.54f,.07f},blue{.11f,.41f,.75f};
                if(g==metro::Winter){
                    int n=t-metro::SnowSmall;
                    if(n>=3){
                        for(float x:{-.45f,.45f})add(w*x,.1f,0,.4f,2,d,white,Concrete);
                        add(0,.14f,d*.46f,w,2,.4f,gray,Concrete);
                        for(int i=-1;i<=1;i++)add(w*.24f*i,.12f,0,w*.35f,2.4f-i*.3f,d*.48f,white,Concrete,Crown);
                        if(n==3)add(0,3.3f,0,w,1,d,safety,Sheet);
                    }else{
                        add(0,.13f,d*.1f,w,5,d*.62f,iron,Sheet);
                        add(0,5.15f,d*.1f,w,.5f,d*.65f,safety,Sheet);
                        for(int i=0;i<n+2;i++)add(w*((i+.5f)/(n+2)-.5f),.2f,-d*.22f,w*.72f/(n+2),4,.3f,white,Door);
                    }
                }else if(g==metro::Monitoring){
                    int n=t-metro::WeatherStation;
                    add(-.21f*w,.2f,0,w*.45f,3.3f,d*.5f,white,Sheet);
                    add(w*.25f,0,0,.46f,8+n*3,.46f,iron);
                    for(int i=0;i<=n;++i)add(w*.25f,7+3*i,0,4,.28f,.47f,blue);
                    add(w*.25f,8+n*3,0,n==0?4:1.6f,n==0?3:1.5f,1.9f,white,Concrete,Crown);
                }else if(g==metro::Defense){
                    bool safe=t>=metro::Relief;float h=safe?2.6f:5+2*(t-metro::CivilOffice);
                    add(0,.14f,0,w,h,d*.77f,safe?gray:white,Concrete);
                    add(0,h,0,w*.98f,.7f,d*.78f,safe?V{.28f,.47f,.28f}:blue,Sheet);
                    add(0,.2f,-d*.4f,3,2.4f,.55f,iron,Door);
                    for(float x:{-.32f,.32f}){
                        if(safe)add(x*w,h,0,1.3f,2,1.3f,iron,Sheet,Tube);
                        else for(float i=2;i<h;i+=2.6f)add(x*w,i,-d*.39f,w*.27f,1,.27f,blue);
                    }
                    add(0,2.6f,-d*.4f,3,.4f,.6f,safety);
                }else{
                    add(0,.16f,0,w*.85f,.25f,d*.72f,blue);
                    if(t==metro::StormPump)add(w*.19f,.35f,0,w*.38f,4,d*.54f,white,Sheet);
                    if(t==metro::Inlet)for(int j=-4;j<=4;j++)add(w*.1f*j,.45f,0,.38f,.12f,d*.78f,iron);
                    for(float x:{-.44f,.44f})add(x*w,0,0,.5f,t==metro::Basin?2.f:.6f,d*.82f,white,Concrete);
                }
                return;
            }
            if(g==metro::Heat){
                int n=t-metro::HeatSmall;float scale=width/24.f;
                V pipe{.98f,.38f,.085f};
                add(0,.01f,0,width-.4f,.1f,depth-.4f,gray,Concrete);
                add(0,.11f,0,width*.76f,4+(n%3),depth*.4f,white,Brick);
                add(0,4.11f+n%3,0,width*.79f,.43f,depth*.44f,pipe,Sheet);
                add(0,.1f,-depth*.2f-.13f,1.43f,2.4f,.2f,iron,Door);
                if(n<6&&n!=2)for(int j=0;j<(n==5?3:1);j++){
                    float x=scale*(6-j*5),h=10+n*1.6f;
                    add(x,.12f,depth*.31f,1.44f,h,1.44f,iron,Sheet,Tube);
                    for(int i=1;i<=3;i++)add(x,h-i*1.36f,depth*.31f,1.49f,.65f,1.49f,pipe,Sheet,Tube);
                }
                for(int i=0;i<2+n%3;i++){
                    float x=scale*(-8+i*3);add(x,.15f,depth*.32f,1.3f,4,1.3f,pipe,Sheet,Tube);
                    add(x,3.8f,depth*.24f,1.1f,1.1f,depth*.21f,pipe,Sheet);
                }
                return;
            }
            if(!metro::generationOf(t)&&(!spec.jobs||t==metro::TramStop)){
                add(0,0,0,.19f,3,.19f,iron);add(0,2.2f,0,1.4f,1,.28f,band,Sign);
                if(t==metro::Shelter||t==metro::TramStop||t==metro::Locker){
                    add(0,0,1.6f,5,2.6f,.15f,glass,Window);add(0,2.6f,.7f,5.4f,.25f,2.4f,band);
                    add(0,.48f,1,4,.21f,.54f,wood);
                    if(!lod)for(float k:{-1.f,1.f}){
                        add(2.4f*k,.04f,.7f,.09f,2.56f,1.78f,glass,Window);
                        add(2.43f*k,0,-.2f,.12f,2.7f,.12f,iron);
                        add(1.45f*k,0,1,.13f,.5f,.45f,iron);
                    }
                    add(0,2.47f,-.19f,4.67f,.09f,.12f,white,Sign);
                }
                return;
            }
            float wide=width*.81f,deep=depth*.58f,y=4+float(t%3)*1.3f+(g==metro::School?4:0);
            bool garage=metro::depot(t)||g==metro::Auto;
            add(0,0,depth*.1f,wide,y,deep,tint,g==metro::School?Brick:Render);
            add(0,y,depth*.1f,wide+.5f,.38f,deep+.6f,coal,Roof);
            add(0,y-.92f,-depth*.194f,wide+.09f,.76f,.23f,band,Sign);
            if(!lod)for(int j=0;j<4;j++){
                float xx=wide*(j-1.5f)*.225f;
                add(xx,.1f,-depth*.2f,wide*.192f,y-1.35f,.18f,garage?iron:glass,garage?Sheet:Window,Block,1+(g==metro::School));
            }
            add(0,.06f,-depth*.2f-.04f,1.52f,2.4f,.19f,glass,Door);
            if(g==metro::Radio||t==metro::Tower){
                float height=g==metro::Radio&&metro::radius(t)?3.f+metro::radius(t)*.036f:8+t%4*5;
                add(0,y,0,.76f,height,.76f,iron,Sheet,Tube);
                int radio=metro::generationOf(t);
                for(int j=0;j<(radio?radio-2:3);j++){
                    add(0,y+height-j*1.8f,0,3+j*.4f,.37f,3+j*.4f,white,Solid,Tube);
                    for(float sign:{-1.f,1.f})add(1.48f*sign,y+height-j*1.8f-.42f,0,.4f,1.46f,.58f,band,Sheet);
                }
                if(radio&&lod<2){
                    V mark=radio==3?V{.97f,.53f,.12f}:radio==4?V{.06f,.64f,.92f}:V{.22f,.78f,.52f};
                    for(float k:{-1.f,1.f}){
                        add(k*.62f,y+.25f,0,.13f,height,.13f,white);
                        add(0,y+height-1,k*1.26f,.66f,1.85f,.34f,mark,Panel);
                        if(!lod)add(k*wide*.29f,y+.38f,1,wide*.17f,1.45f,1.6f,white,Sheet);
                    }
                    if(!lod)for(float h=1;h<height;h+=2.3f)add(0,y+h,0,1.43f,.15f,.22f,mark);
                }
                if(t==metro::Relay)add(0,y+height-2,-.54f,3.3f,3.3f,.6f,white,Solid,Crown);
                add(0,y+height+.6f,0,.37f,.87f,.37f,{1,.16f,.12f},Sign);
            }else if(g==metro::Compute){
                for(int j=-2;j<3;j++){
                    float x=j*wide*.16f;
                    add(x,y+.4f,0,wide*.14f,2,wide*.14f,iron,Sheet,Tube);
                    if(!lod){
                        add(x,y+2.42f,0,wide*.123f,.1f,wide*.123f,coal,Solid,Tube);
                        add(x,y+2.53f,0,wide*.045f,.06f,wide*.045f,gray,Solid,Tube);
                        add(x,.4f,depth*.4f,wide*.133f,y-.9f,.62f,iron,Fence);
                    }
                }
            }else if(g==metro::Sea){
                add(4,y,-1,.8f,10,.8f,amber);add(4,y+10,-5,.9f,.8f,14,amber);add(4,y+5,-11,.14f,5,.14f,iron);
            }else if(g==metro::Air||g==metro::Rail||g==metro::Metro){
                add(0,y+.34f,1,wide*.79f,3.8f,deep*.78f,glass,Curtain,Gable);
            }else if(g==metro::School){
                add(-wide*.3f,y+.32f,1,4,2.6f,4,white,Render);
                add(-wide*.3f,y+2.9f,1,5,2,5,band,Roof,Hip);
            }
            return;
        }
