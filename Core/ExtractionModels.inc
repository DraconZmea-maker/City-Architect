        // Specialised production is keyed by recipe, including auto-grown districts.
        int resource=a.design.recipe>=0?a.design.recipe:a.production.recipe;
        if(a.industrial()&&resource==11){
            add(0,.01f,0,width-.3f,.08f,depth-.3f,gray,Concrete);
            add(-.18f*width,.1f,2,.52f*width,4,.54f*depth,wood,Timber);
            add(-.18f*width,4.1f,2,.56f*width,2,.59f*depth,iron,Roof,Gable);
            add(-.18f*width,.12f,2-.27f*depth,4,3,.18f,coal,Door);
            add(-.32f*width,4,4,1.8f,6,1.8f,white,Sheet,Tube);
            for(int j=0;j<4;j++)for(int k=0;k<4-j;k++)
                add(width*.28f,.1f+j*.52f,1+k*.8f+j*.4f,width*.31f,.52f,.76f,wood,Timber);
            for(int j=0;j<5;j++)add(width*.29f,.1f,-4-j*.57f,width*.33f,.46f,.48f,amber,Timber);
            return;
        }
        if(a.industrial()&&resource>=0&&resource<=10){
            float X=width/24,Z=depth/24,S=min(X,Z);
            auto put=[&](float x,float y,float dz,float sx,float sy,float sz,V c,Finish m=Solid,Shape shape=Block){
                add(x*X,y*S,dz*Z,sx*X,sy*S,sz*Z,c,m,shape);
            };
            V grass{.32f,.48f,.16f},ochre{.81f,.57f,.23f},red{.66f,.19f,.11f};
            V soil=resource==10?V{.72f,.33f,.21f}:resource==9?V{.91f,.74f,.46f}:resource==8?gray:resource==7?V{.43f,.21f,.14f}:coal;
            put(0,.01f,0,23.5f,.07f,23.5f,resource<5?grass:iron,resource<5?Lawn:Concrete);
            put(-8,.09f,-5,5,2.7f,3.8f,resource<4?red:white,Render);
            put(-8,2.79f,-5,5.3f,1.3f,4.2f,coal,Roof,Gable);
            put(-8,1,-6.95f,3.1f,1.2f,.11f,glass,Window);
            put(0,.09f,-9,21,.03f,4,gray,Concrete);
            if(a.bays())add(width*.264f,.13f,front-(depth*.5f+front)*.5f,width*.37f,.03f,4.95f,gray,Parking);
            if(resource>=7){
                // Concentric benches leave the centre open, with an access ramp to the south.
                for(int i=0;i<4;i++){
                    float r=7.6f-i*1.35f,wallHeight=3.1f-i*.71f;
                    V rock=soil*(1.f-i*.125f);
                    for(float sign:{-1.f,1.f}){
                        put(-2+r*sign,.1f,3,1.43f,wallHeight,2*r+1.4f,rock,Concrete);
                        put(-2+sign*(r*.5f+.63f),.1f,3-r,r-1.3f,wallHeight,1.38f,rock,Concrete);
                    }
                    put(-2,.1f,3+r,2*r-1.35f,wallHeight,1.38f,rock,Concrete);
                }
                put(-2,.085f,3,6,.12f,6,soil*.56f);
                put(8,.1f,7,4,4,4,iron,Sheet);
                put(8,4.1f,7,4.25f,1.2f,4.25f,amber,Sheet,Hip);
                put(8,2.6f,1,1.9f,.38f,9,coal);
                put(8,.14f,-4,4,2.6f,4,soil,Solid,Crown);
                if(!lod){
                    for(int i=0;i<8;i++)put(8,3,-3+i,1.64f,.18f,.15f,gray);
                    for(float sign:{-1.f,1.f})put(8+sign*.82f,.1f,1,.14f,2.56f,.2f,amber);
                    put(-3,.22f,3,2.9f,.62f,2,coal);
                    put(-3,.84f,3,2.3f,1.1f,1.72f,amber);
                    put(-3.45f,1.94f,3,1.2f,1,1.3f,glass,Window);
                    for(int j=0;j<5;j++)put(-2+j*.59f,1.55f+j*.52f,3,.8f,.81f,.47f,amber);
                    put(.62f,2.5f,3,.34f,1.63f,.44f,iron);
                    put(.55f,2,3,.92f,.63f,1.11f,coal);
                }
            }else if(resource==6||resource==5){
                bool oil=resource==5;
                for(int i=0;i<4;i++)for(float dir:{-1.f,1.f})
                    put(-5+dir*(2.45f-.42f*i),.1f+i*3,3,.61f,3,3.4f,iron,Sheet);
                for(int i=1;i<=4;i++)put(-5,i*3,3,6-i*.65f,.26f,4,oil?red:amber);
                put(-5,12.28f,3,3.7f,1.45f,3,oil?white:iron,Sheet);
                for(int i=-1;i<=1;i++){
                    put(6,.12f,3+i*5,4.95f,oil?4:3,4.9f,oil?white:coal,Sheet,oil?Tube:Crown);
                    if(oil)put(6,4.12f,3+i*5,4.96f,.32f,4.96f,red,Solid,Tube);
                }
                if(!oil)put(-5,13.8f,3,2.1f,1.5f,2.1f,coal,Sheet,Tube);
            }else if(resource==4){
                for(int j=0;j<3;j++)for(int i=0;i<5;i++){
                    put(-6+j*5.7f,.1f+i*.53f,6,4.7f-i*.5f,.5f,8,wood*(1+i*.09f),Timber);
                }
                for(int i=0;i<5;i++){
                    put(8,.12f,i*3-3,.35f,4,.35f,wood);
                    put(8,2,i*3-3,3.3f,5+(i%3),3.3f,grass*.66f,Leaf,Crown);
                }
            }else{
                bool pen=resource==0||resource==3;
                put(-7,.11f,4,7,3.7f,10,red,Timber);put(-7,3.81f,4,7.3f,2.1f,10.32f,iron,Roof,Gable);
                put(-7,.12f,-1.08f,3.7f,2.94f,.18f,white,Door);
                for(int i=0;i<(resource==1?3:1);i++){
                    put(i*3,.11f,-4,2.9f,5.6f,2.9f,white,Sheet,Tube);
                    put(i*3,5.71f,-4,3.1f,1.62f,3.1f,iron,Roof,Crown);
                }
                if(pen){
                    for(float j:{-1.f,1.f}){
                        put(4+6*j,.09f,5,.13f,1.27f,11,wood,Fence);
                        put(4,.09f,5+5.5f*j,12,1.27f,.13f,wood,Fence);
                    }
                    if(!lod)for(int j=0;j<5;j++){
                        float px=j*2,pz=3+(j%2)*4;
                        put(px,.62f,pz,1,1,1.9f,resource?wood:white);
                        put(px,1.07f,pz+1,.72f,.74f,.77f,coal);
                        for(float side:{-1.f,1.f})put(px,.14f,pz+side*.65f,.56f,.54f,.22f,coal);
                    }
                }else if(resource==1){
                    for(int j=0;j<12;j++)put(j-1,.09f,5,.78f,.48f,11,ochre*(.88f+.1f*(j%3)),Lawn);
                }else for(int j=0;j<3;j++){
                    put(j*4,.09f,5,3.7f,2,10,glass,Window);put(j*4,2.09f,5,3.7f,1.4f,10,white,Window,Gable);
                }
            }
            return;
        }
