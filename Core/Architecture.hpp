#pragma once
#include "Buildings.hpp"
namespace ca::city {
// All buildings share five unit meshes. Local Y starts at the foot of a part.
enum Shape {Block,Gable,Tube,Crown,Hip,ShapeCount};
enum Finish {Solid,Brick,Render,Timber,Curtain,Roof,Window,Sign,Concrete,Sheet,Leaf,Door,Shopfront,Fence,Parking,Panel,Lawn};
struct Part { F4 base,scale,tint,detail; };
static_assert(sizeof(Part)==64);
struct UnitVertex {V p,n;};
inline vector<UnitVertex> primitive(Shape shape){
    vector<UnitVertex> out;
    auto tri=[&](V a,V b,V c){
        V n=unit(cross(b-a,c-a));for(V v:{a,b,c})out.push_back({v,n});
    };
    auto quad=[&](V a,V b,V c,V d){tri(a,b,c);tri(a,c,d);};
    V a{-.5f,0,-.5f},b{.5f,0,-.5f},c{.5f,0,.5f},d{-.5f,0,.5f},up{0,1,0};
    if(shape==Block||shape==Gable||shape==Hip){
        quad(a,b,c,d);
        if(shape==Block){
            quad(a+up,d+up,c+up,b+up);
            for(auto pair:{make_pair(a,b),make_pair(b,c),make_pair(c,d),make_pair(d,a)})
                quad(pair.second,pair.first,pair.first+up,pair.second+up);
        }else{
            float ridge=shape==Hip?.22f:.5f;
            V left{-ridge,1,0},right{ridge,1,0};
            quad(b,a,left,right);quad(d,c,right,left);tri(c,b,right);tri(a,d,left);
        }
    }else{
        const int n=10;
        auto rim=[](int i){return V{.5f*cosf(2*pi*i/n),0,.5f*sinf(2*pi*i/n)};};
        for(int i=0;i<n;i++){
            V l=rim(i),r=rim(i+1);
            tri({0,0,0},l,r);
            if(shape==Tube){quad(r,l,l+up,r+up);tri(up,r+up,l+up);}
            else tri(r,l,up);
        }
    }
    return out;
}
struct Kit {
    array<vector<Part>,ShapeCount> parts;
    size_t count()const{size_t n=0;for(auto &v:parts)n+=v.size();return n;}
    void build(const Site &a,int lod){
        if(a.design.rotation){
            Site rotated=a;
            for(int i=0;i<a.design.rotation;i++){
                V old=rotated.back;rotated.back=rotated.across;rotated.across=old*(-1);
            }
            rotated.design.rotation=0;build(rotated,lod);return;
        }
        if(a.phase==Phase::Waiting)return;
        float width=a.width,depth=a.depth,w=a.span(),l=a.length();
        float front=a.setback(),z=front+l*.5f,h=a.height(),floor=a.story();
        int variant=a.style;
        float seed=float(scramble(uint32_t(a.key)^uint32_t(a.key>>24))%997);
        auto add=[&](float x,float y,float dz,float sx,float sy,float sz,V color,Finish mat=Solid,Shape shape=Block,int levels=0){
            if(min({sx,sy,sz})<.001f)return;
            parts[shape].push_back({vec(a.point(x,y,dz),a.across.x),{sx,sy,sz,a.across.z},vec(color,float(mat)),
                {float(levels),float(variant),seed,float(a.level)}});
        };
        V coal{.145f,.18f,.21f},gray{.48f,.51f,.53f},white{.89f,.856f,.77f},amber{.97f,.64f,.11f},
          glass{.19f,.39f,.49f},iron{.245f,.29f,.32f},wood{.42f,.28f,.15f};
        const V paint[]={{.66f,.315f,.22f},{.87f,.806f,.65f},{.56f,.678f,.70f},{.79f,.76f,.69f}};
        const V trims[]={{.17f,.52f,.57f},{.88f,.36f,.19f},{.92f,.68f,.16f},{.31f,.43f,.69f}};
        V tint=paint[variant]*(.87f+.03f*a.level+.12f*seed/997);
        V accent=trims[(int(a.kind)+variant)%4],edge=a.level>2?white:coal;
        if(a.design.tone>0)tint=paint[(a.design.tone-1)%4];
        float base=a.base-a.low+.42f;
        bool site=a.phase!=Phase::Ready;
        // Retaining slab down to the lowest sampled ground, with a finished cap.
        add(0,-base,0,width-.42f,base,depth-.42f,site?V{.48f,.355f,.215f}:a.home()?V{.285f,.49f,.206f}:gray,!site&&a.home()?Lawn:Concrete);
        if(site){
            float hh=a.frameHeight();
            if(lod==0){
                for(float side:{-1.f,1.f}){
                    add(side*(width*.5f-.29f),0,0,.1f,1.33f,depth-.52f,accent,Fence);
                    add(side*width*.32f,0,-depth*.5f+.26f,width*.28f,1.33f,.1f,accent,Fence);
                }
                add(0,0,depth*.5f-.26f,width-.55f,1.33f,.1f,accent,Fence);
                for(int i=0;i<3;i++)add(w*.28f,.19f*i,z,.75f,.16f,l*.53f,wood);
            }
            if(a.phase==Phase::SiteWork)return;
            add(0,0,z,w+.24f,.37f,l+.24f,gray,Concrete);
            if(a.phase==Phase::Base)return;
            if(a.phase==Phase::Frame&&lod<2){
                add(0,.36f,z,w*.26f,hh-.36f,l*.55f,gray,Concrete);
                for(float dx:{-.45f,.45f})for(float dz:{-.45f,.45f})
                    add(dx*w,.36f,z+dz*l,.33f,hh-.36f,.33f,iron);
                for(float y=floor;y<hh;y+=floor)add(0,y,z,w,.24f,l,white,Concrete);
            }else add(0,.37f,z,w,hh-.37f,l,tint,a.phase==Phase::Frame?Concrete:Panel,Block,a.floors());
            if(lod<2&&(a.floors()>=6||a.area()>=360)){
                float x=width*.5f-.58f,k=hh+4;
                add(x,0,z,.59f,k+.85f,.59f,amber,Fence);
                add(.12f*width,k,z,width*.72f,.44f,.54f,amber,Fence);
                add(x-.53f,k-.8f,z,.78f,.78f,.85f,white);
                add(-w*.18f,k-3,z,.045f,3,.045f,iron);
                add(-w*.18f,k-3.1f,z,.45f,.15f,.45f,amber);
            }
            return;
        }
#include "ExpansionModels.inc"
#include "CivicModels.inc"
#include "UtilityModels.inc"
#include "ExtractionModels.inc"
        if(a.design.parking){
            float y=a.design.parking==3?-3.92f:0;
            add(0,y,0,23.6f,.04f,23.6f,coal,Concrete);
            for(int i=0;i<=7;i++){
                float x=(i-3.5f)*2.95f;
                add(x,y+.04f,7,.1f,.015f,5.7f,white);
                if(a.design.parking!=1)add(x,y+.04f,7,.16f,2.9f,6.2f,gray,Sheet);
            }
            if(a.design.parking==2){
                add(0,0,10.2f,21,.1f+2.9f,.23f,iron,Sheet);
                add(0,2.95f,7,21.4f,.26f,6.95f,tint,Roof);
                add(0,2.62f,3.6f,21,.4f,.14f,accent);
            }
            if(a.design.parking==3){
                for(float side:{-1.f,1.f})add(side*3,0,-6.5f,.33f,3.5f,10,gray,Concrete);
                add(0,3.4f,-6.5f,6.55f,.35f,10.2f,iron,Roof);
                add(0,2.76f,-11.4f,6.2f,.65f,.12f,accent,Sign);
                for(int i=0;i<42;i++)add(0,-.1f-i*.095f,-10.4f+i*.25f,5.5f,.12f,.27f,gray,Concrete);
            }
            add(-4,0,-10,.18f,3,.18f,iron);
            add(-4,2.65f,-10,1.4f,1.4f,.1f,{.12f,.31f,.76f},Sign);
            add(-4.22f,2.85f,-10.08f,.14f,.94f,.11f,white);
            for(float h:{3.25f,3.67f})add(-3.99f,h,-10.08f,.58f,.13f,.11f,white);
            add(-3.73f,3.25f,-10.08f,.13f,.5f,.11f,white);
            return;
        }
        // Ground access is always on negative local Z. Preserve a margin on both sides.
        float plaza=depth*.5f+front;
        if(lod==0){
            // Boundary paths and an open approach leave rear parcels accessible.
            for(float sign:{-1.f,1.f})add(sign*(width*.5f-.55f),.001f,0,.64f,.026f,depth-.44f,gray,Concrete);
            add(0,.002f,-depth*.5f+.58f,width-1.74f,.028f,.67f,white,Concrete);
            if(a.home()){
                for(float dx:{-1.f,1.f})add(dx*(width*.5f-.92f),0,.25f,.095f,.92f,depth-2.7f,wood,Fence);
                add(0,0,depth*.5f-.92f,width-1.84f,.94f,.12f,wood,Fence);
                if(depth>8){
                    float r=min(1.26f,(depth*.5f-front-l)*.4f);
                    float tx=-width*.30f,tz=depth*.5f-r-.38f;
                    add(tx,0,tz,.19f,2.05f,.19f,wood,Solid,Tube);
                    add(tx,1.17f,tz,r*2,2.9f,r*2,{.13f,.43f,.195f},Leaf,Crown);
                    add(tx,2.35f,tz,r*1.48f,2.09f,r*1.48f,{.26f,.52f,.185f},Leaf,Crown);
                }
            }
            add(0,.005f,front-plaza*.5f,1.48f,.052f,plaza-.24f,white,Concrete);
            if(width>=16&&plaza>3.5f){
                float lotWidth=width*.37f;
                add(width*.264f,.008f,front-plaza*.5f,lotWidth,.04f,plaza-.5f,iron,Parking);
            }
        }
        if(a.design.arcade){
            // Projecting entrance arcade, sun shades and a service penthouse.
            V frame=variant%2?white:V{.61f,.36f,.18f};
            if(!a.design.tone)tint=tint*.58f+(variant%2?iron:white)*.42f;
            float top=min(h,floor*2);
            add(0,top-.24f,front-.36f,w+.42f,.26f,.89f,frame,Sheet);
            for(float sign:{-1.f,1.f}){
                add(w*.46f*sign,0,front-.64f,.25f,top,.26f,frame,Concrete);
                if(lod<2)add(w*.32f*sign,0,front-.65f,.14f,top,.14f,frame);
            }
            if(a.floors()>2){
                add(-w*.1f,h,z,w*.45f,2.1f,l*.4f,iron,Sheet);
                add(-w*.1f,h+2.1f,z,w*.48f,.19f,l*.44f,frame);
                if(!lod)for(int j=3;j<a.floors();j+=2)
                    add(0,floor*j,front-.21f,w*.54f,.17f,.52f,frame);
            }else if(!lod){
                for(int j=-3;j<=3;j++)add(w*.14f*j,top,front-.48f,.1f,.14f,.88f,iron);
            }
        }
        Finish wall=a.office()?Curtain:variant==0?Brick:variant==1?Render:variant==2?Timber:Panel;
        if(a.industrial())wall=variant==1?Brick:Sheet;
        if(a.level>=4&&!a.industrial())wall=a.home()?Render:Curtain;
        if(wall==Curtain)tint=glass*.72f+tint*.28f;
        if(a.kind==Economy)tint=tint*.73f;
        bool terrace=a.kind==Rowhouse,commercial=a.shop();
        int levels=a.floors();
        float plinth=commercial?floor:0;
        if(commercial){
            add(0,0,z,w,plinth,l,glass,Shopfront,Block,1);
            add(0,plinth-.47f,front-.12f,w+.21f,.46f,.29f,accent,Sign);
            if(lod==0){
                int bays=max(2,int(w/3));
                for(int i=0;i<=bays;i++)add(w*(float(i)/bays-.5f),0,front-.08f,.11f,plinth-.48f,.19f,edge);
                if(a.kind==Cafe||a.kind==Restaurant)
                    add(0,2.49f,front-.56f,w*.76f,.17f,.97f,accent,Fence);
            }
        }
        if(h>plinth){
            int upper=levels-int(commercial);
            if(terrace){
                int count=max(1,int(w/4.8f));float dx=w/count;
                for(int i=0;i<count;i++){
                    float xx=-w*.5f+dx*(i+.5f);
                    add(xx,0,z,dx-.045f,h,l,tint*(i%2?.84f:1.f),wall,Block,levels);
                    add(xx,h,z,dx,1.28f,l+.18f,coal,Roof,variant%2?Hip:Gable);
                    if(!lod)add(xx,0,front-.08f,1.f,2.3f,.18f,wood,Door);
                }
            }else if(upper>=5&&(variant==1||variant==3||a.kind==Campus)){
                int bottom=max(2,upper/3);
                float podium=bottom*floor,wt=w*(variant==1?.73f:.83f);
                add(0,plinth,z,w,podium,l,white,Render,Block,bottom);
                add(0,plinth+podium-.24f,z,w+.19f,.275f,l+.19f,edge);
                add((variant==1?-.085f:.065f)*w,plinth+podium,z,wt,h-podium-plinth,l*.81f,tint,wall,Block,upper-bottom);
            }else{
                add(0,plinth,z,w,h-plinth,l,tint,wall,Block,upper);
                if(variant==2&&lod<2)add(-.31f*w,plinth,front-.13f,w*.23f,h-plinth,.28f,accent,Panel,Block,upper);
            }
        }
        if(a.home()&&!terrace){
            V clay=variant==0?coal:variant==1?V{.51f,.186f,.11f}:variant==2?iron:V{.28f,.33f,.37f};
            if(variant==3)add(0,h,z,w+.57f,.48f,l+.5f,clay,Roof);
            else add(0,h,z,w+.52f,min(2.94f,l*.32f),l+.48f,clay,Roof,variant==1?Hip:Gable);
            if(lod==0){
                add(.26f*w,h,z-.18f*l,.54f,2.52f,.52f,tint,Brick);
                add(.26f*w,h+2.52f,z-.18f*l,.68f,.12f,.69f,iron);
                for(float end:{-1.f,1.f}){
                    add(0,h-.08f,z+end*(.5f*l+.21f),w+.52f,.15f,.14f,edge);
                }
                if(variant==3)for(float dx:{-.28f,0.f,.28f}){
                    add(dx*w,h+.57f,z+.14f*l,.246f*w,.12f,.43f*l,{.075f,.19f,.29f},Window);
                    add(dx*w,h+.69f,z+.14f*l,.033f,.02f,.43f*l,gray);
                }
                if(a.kind==Cottage)add(.27f*w,0,front-.27f,.32f*w,2.52f,.62f,wood,Timber,Block,1);
                if(a.kind==Family&&variant!=3){
                    add(-.26f*w,h+.12f,z-l*.29f,w*.24f,1.14f,l*.32f,tint,Render,Block,1);
                    add(-.26f*w,h+1.26f,z-l*.29f,w*.26f,.61f,l*.35f,clay,Roof,Gable);
                }
            }
        }else if(a.industrial()){
            int code=a.production.recipe;
            if(code>=0&&width>=16){
                int towers=1+(code/3)%3;
                V band=trims[(code/2)%4];
                for(int j=0;j<towers;j++){
                    float x=w*(.02f-.13f*j),radius=1.15f+.24f*(code%3);
                    float rise=2.2f+float((code+j)%6);
                    add(x,h+1,z-l*.29f,radius,rise,radius,code<4?amber:white,Sheet,code%3?Tube:Block);
                    add(x,h+rise+.4f,z-l*.29f,radius+.08f,.35f,radius+.08f,band,Solid,code%3?Tube:Block);
                }
                if(code==5||code==7||code==6){
                    for(float side:{-.09f,.09f})add(w*side,h,z, .31f,10,.31f,iron);
                    for(int r=0;r<6;r++)add(0,h+r*1.9f,z,w*.23f,.25f,.37f,amber);
                }
                if(code<4)for(int i=0;i<5;i++)add((i-2)*w*.17f,.04f,front-1.4f,w*.14f,.15f,1.16f,{.37f,.59f,.18f},Lawn);
                add(0,h*.74f,front-.09f,w,.6f,.14f,band,Sheet);
                add(-width*.2f,.036f,front-plaza*.5f,width*.48f,.04f,plaza-.3f,coal,Concrete);
                for(float t:{-.42f,-.01f})add(width*t,.08f,front-plaza*.5f,.13f,.02f,plaza-.46f,amber);
            }
            int bays=a.kind==Factory?3:a.kind==Hangar?1:2;
            for(int i=0;i<bays;i++)add((float(i+.5f)/bays-.5f)*w,h,z,w/bays,variant==2?.38f:1.42f,l+.12f,iron,Roof,variant==2?Block:Gable);
            if(lod<2){
                if(a.kind!=Warehouse&&a.kind!=Hangar){
                    for(int i=0;i<1+variant%2;i++){
                        float x=-w*.30f+i*.17f*w;
                        add(x,h,z+.23f*l,.89f,6,.89f,gray,Concrete,Tube);
                        add(x,h+5.36f,z+.23f*l,.92f,.4f,.92f,{.83f,.24f,.14f},Solid,Tube);
                    }
                }
                add(.28f*w,h,z,1.52f,2.15f,1.52f,white,Sheet,Tube);
                add(.28f*w,h+2.14f,z,1.63f,.13f,1.63f,iron,Solid,Tube);
                add(-w*.24f,0,front-.14f,min(w*.37f,3.2f),3.34f,.29f,gray,Sheet);
                add(-w*.24f,0,front-.55f,w*.42f,.35f,.8f,iron,Concrete);
            }
        }else if(!terrace){
            bool stepped=levels-int(commercial)>=5&&(variant==1||variant==3||a.kind==Campus);
            float top=stepped?w*(variant==1?.73f:.83f)+.22f:w+.22f;
            float mid=stepped?(variant==1?-.085f:.065f)*w:0;
            add(mid,h,z,top,.31f,stepped?l*.84f:l+.18f,edge,Roof);
            if(lod<2){
                add(mid,h+.31f,z,top*.38f,1.09f,l*.38f,gray,Sheet);
                if(!lod)add(mid,h+1.41f,z,min(1.3f,top*.3f),.082f,min(1.3f,l*.31f),iron,Solid,Tube);
                if(!lod){
                    for(float k:{-1.f,1.f}){
                        add(mid+k*(top*.5f-.12f),h+.31f,z,.16f,.36f,l*(stepped?.84f:1.f),edge);
                        add(mid,h+.31f,z+k*l*(stepped?.41f:.49f),top,.36f,.14f,edge);
                        add(mid+k*.31f*top,h+.32f,z,top*.155f,.73f,l*.34f,iron,Sheet);
                        for(int j:{-1,1})add(mid+k*.31f*top,h+1.05f,z+l*.077f*j,min(1.f,top*.14f),.09f,min(1.f,l*.14f),gray,Solid,Tube);
                    }
                }
                if(a.office()&&levels>=12)add(mid,h+1.38f,z,.13f,4.7f,.13f,white);
                if(a.kind==Campus||a.kind==GlassTower){
                    for(float sign:{-1.f,1.f})add(mid+top*.42f*sign,h+.31f,z,.17f,1.55f,l*.66f,accent);
                }
                if(a.office()&&!stepped)for(float dx:{-.47f,.47f})
                    add(w*dx,0,front-.08f,.27f,h,.24f,white);
                if(!a.office()&&levels>=3&&!stepped){
                    for(int j=1;j<levels;j+=lod?3:1){
                        float y=j*floor;
                        float x=(variant%2?.23f:-.23f)*w;
                        add(x,y,front-.32f,w*.39f,.16f,.73f,white);
                        if(!lod){
                            add(x,y+.16f,front-.65f,w*.39f,.78f,.072f,glass,Window);
                            add(x,y+.94f,front-.65f,w*.39f,.06f,.11f,iron);
                            for(float k:{-1.f,1.f})add(x+k*w*.19f,y+.16f,front-.38f,.065f,.8f,.63f,iron,Fence);
                        }
                    }
                }
            }
        }
        if(lod==0){
            if(!terrace&&!a.industrial()){
                float doorW=commercial?min(w*.74f,5.4f):2.45f;
                add(0,2.55f,front-.65f,doorW,.13f,1.38f,commercial?accent:iron,Sheet);
                add(0,2.47f,front-1.23f,doorW*.78f,.055f,.09f,white,Sign);
                for(float k:{-1.f,1.f}){
                    add(k*(doorW*.5f-.09f),.03f,front-1.13f,.09f,2.52f,.09f,iron);
                    if(commercial&&plaza>1.8f)add(k*doorW*.31f,.13f,front-1.4f,.55f,.77f,.55f,iron,Concrete,Tube);
                }
            }
            // Attach the gutters to the uninterrupted lower facade.
            float lower=(levels-int(commercial)>=5&&(variant==1||variant==3||a.kind==Campus))?
                floor*(int(commercial)+max(2,(levels-int(commercial))/3)):h;
            if(!a.industrial())for(float sign:{-1.f,1.f}){
                add(sign*(w*.5f-.13f),.12f,front-.089f,.117f,lower-.12f,.117f,iron,Solid,Tube);
                add(sign*(w*.5f-.13f),lower-.21f,front-.091f,.164f,.15f,.18f,edge);
            }
            if(!a.home()&&!a.industrial()&&levels>=2){
                add(w*.5f+.23f,floor+.28f,z,.52f,.62f,1.02f,gray,Sheet);
                add(w*.5f+.496f,floor+.36f,z,.041f,.46f,.72f,iron,Fence);
            }
            if(!terrace){
                add(-.742f,0,front-.136f,.116f,2.42f,.27f,edge);
                add(.742f,0,front-.136f,.116f,2.42f,.27f,edge);
                add(0,.021f,front-.49f,1.81f,.082f,.75f,gray,Concrete);
            }
            if(a.home()&&depth>8){
                for(int n=-1;n<=1;n++)add(-.25f*w+n*.69f,0,depth*.5f-1.5f,.77f,.74f,.76f,{.15f,.36f,.14f},Leaf,Tube);
            }
        }
        if(lod<2&&!terrace){
            add(0,.03f,front-.087f,1.31f,2.36f,.19f,coal,Door);
            add(0,2.43f,front-.46f,2.24f,.17f,.86f,a.level>=3?accent:edge);
            if(!lod)add(0,2.37f,front-.34f,.68f,.06f,.11f,white,Sign);
        }
        if(a.level>1&&lod<2){
            add(w*.47f,0,front-.15f,.17f,min(h,3.f),.25f,accent);
            if(a.level>=3)add(0,.11f,front-.47f,2.55f,.105f,.88f,gray,Concrete);
            if(a.level==5&&!a.home()&&!a.industrial()){
                float top=h+(a.home()?3.02f:a.industrial()?2.22f:1.45f);
                for(float dx:{-.19f,.19f})add(dx*w,h,z,.11f,top-h,.11f,iron);
                add(0,top,z,w*.47f,.18f,l*.32f,glass,Window);
            }
        }
    }
};
}
