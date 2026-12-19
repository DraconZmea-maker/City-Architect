        if(a.design.plant>=0){
            int t=a.design.plant;
            V steel{.34f,.45f,.52f},aqua{.12f,.53f,.72f},navy{.09f,.19f,.32f};
            V stripe=utility::group(t)==0?amber:utility::group(t)==1?aqua:V{.98f,.38f,.17f};
            float k=width/24;
            auto tank=[&](float x,float z,float r,float top,V color){
                add(x*k,0,z*k,r*k,top,r*k,steel,Sheet,Tube);
                add(x*k,top,z*k,(r-.4f)*k,.19f,(r-.4f)*k,color,Solid,Tube);
                if(!lod)add(x*k,top*.7f,z*k,(r+.15f)*k,.35f,(r+.15f)*k,stripe,Solid,Tube);
            };
            add(0,.01f,-8.4f*k,23*k,.05f,6.2f*k,coal,Concrete);
            add(6*k,.07f,-8.4f*k,9*k,.02f,5.1f*k,gray,Parking);
            add(-6*k,.07f,-8.4f*k,8*k,.02f,4.7f*k,iron,Sheet);
            if(t==utility::Wind){
                add(0,0,1.5f,1.12f,19,1.12f,white,Sheet,Tube);
                add(0,18,1.5f,2,2,3.8f,white);
            }else if(t==utility::Solar){
                for(int i=-2;i<=2;i++)for(int j=0;j<4;j++){
                    add(i*4.25f,0,-3+j*4, .24f,1.5f,.3f,iron);
                    add(i*4.25f,1.45f,-3+j*4,4,.2f,3.4f,navy,Window);
                    if(!lod)for(int x=-1;x<=1;x++)add(i*4.25f+x,1.65f,-3+j*4,.04f,.04f,3.38f,gray);
                }
            }else if(t==utility::Tower){
                tank(0,2,3,12,gray);add(0,11,2,9,5,9,aqua,Sheet,Tube);add(0,16,2,9,.5f,9,white,Solid,Tube);
            }else if(t==utility::Transformer||t==utility::Distribution){
                for(int i=-1;i<=1;i++)for(int j=0;j<=(t==utility::Transformer);j++){
                    float x=i*6*k,z=(-1+j*8)*k;
                    add(x,0,z,4*k,3,4*k,steel,Sheet);
                    for(int h=-1;h<=1;h++)add(x+h*k,3,z,.52f,2,.52f,coal,Fence,Tube);
                    add(x,5,z,4*k,.22f,.28f,amber);
                }
            }else if(t<utility::Transformer){
                add(-4,0,3,11,7,13,steel,Panel,Block,2);
                add(-4,7,3,11.4f,.55f,13.4f,coal,Roof);
                add(-4,5.8f,3,11.1f,.56f,13.1f,stripe);
                if(t==utility::Nuclear) tank(5.8f,3,9,15,white);
                else if(t==utility::Hydro){
                    for(int i=0;i<3;i++)tank(5,6*i-3,5,4,aqua);
                }else{
                    for(int i=0;i<1+t%3;i++){
                        float x=3.6f+i*3;
                        add(x,0,7,1.7f,17+t%4,1.7f,gray,Concrete,Tube);
                        for(int j=0;j<3;j++)add(x,11+j*2,7,1.8f,1,1.8f,stripe,Solid,Tube);
                    }
                    tank(6,-.5f,7,4+t%4,white);
                }
            }else{
                int count=t==utility::Deep?3:t==utility::Large||t==utility::Filter||t==utility::WaterWorks?2:1;
                float r=count==1?10:count==2?7:5;
                for(int i=0;i<count;i++)tank(4,3+(i-(count-1)*.5f)*(r+.3f),r,t==utility::Tank?8:2+t%3,t>=utility::Lift?V{.32f,.48f,.4f}:aqua);
                add(-6*k,0,3*k,7*k,3+t%4,12*k,white,Panel,Block,1);
                add(-6*k,3+t%4,3*k,7.3f*k,.4f,12.3f*k,stripe,Roof);
                if(lod<2)for(int i=0;i<1+t%4;i++)add(-3*k,.6f,(-2+i*2)*k,6*k,.45f,.55f,steel,Sheet);
            }
            if(lod<2){
                add(-10.8f*k,0,2*k,.25f,1.55f,18*k,iron,Fence);
                add(0,0,11.25f*k,22*k,1.55f,.25f,iron,Fence);
                add(8*k,0,-3*k,3*k,2.4f,2.8f*k,white,Panel,Block,1);
                add(8*k,2.4f,-3*k,3.2f*k,.25f,3*k,stripe);
            }
            return;
        }
