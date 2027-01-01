#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
constexpr int N=12; constexpr float B=40, W=N*B;
struct Box{float x,z,w,d,h;int t;};
struct Car{Vector2 p;float h,v,hp=100,fuel=100;int ix,iz,dx,dz;Color c;bool cop,driven,parked;};
struct Ped{Vector2 p;int bx,bz,k;float h,ph,dead,flee;Color c;};
struct In{float fwd=0,side=0,turn=0;bool use=false,fire=false,save=false,load=false,buy=false,reload=false,sprint=false,aim=false,heal=false,armorBuy=false,repair=false,refuel=false,brake=false;int gun=-1;};
struct Gun{const char*name;float delay,range,spread;int hits,mag;float reload;};
const Gun GUNS[3]={{"PISTOL",.35f,35,2,1,12,1.0f},{"SMG",.09f,30,2.5f,1,30,1.35f},{"SHOTGUN",.8f,18,14,3,6,1.6f}};
struct Job{float x,z;const char*brief;int pay;};
const Job STORY[5]={{240,280,"Mara: New in town? Meet me at the marker.",300},{80,80,"Mara: Grab the package in the old quarter.",500},{400,120,"Rook: Deliver it east. You need wheels.",800},{440,440,"Rook: The Kingpin knows. Reach the docks.",1200},{220,180,"Mara: Come home to the safehouse.",2000}};

std::vector<Box> boxes; std::vector<Car> cars; std::vector<Ped> peds; std::vector<Vector3> trees;
Texture2D tex[2][4]; float lt=1;
float rnd(float a,float b){return a+(b-a)*GetRandomValue(0,10000)/10000.f;}
Sound Synth(float f,float dur,float noise){
    int n=(int)(22050*dur);static std::vector<short> d;d.assign(n,0);
    for(int i=0;i<n;i++){float t=i/22050.f,env=1-(float)i/n;d[i]=(short)(9000*env*((1-noise)*sinf(2*PI*f*t)+noise*rnd(-1,1)));}
    Wave w={(unsigned)n,22050,16,1,d.data()};return LoadSoundFromWave(w);
}
Color Shade(Color c){return {(unsigned char)(c.r*lt),(unsigned char)(c.g*lt),(unsigned char)(c.b*lt),c.a};}
void Cube(float x,float y,float z,float w,float h,float d,Color c){DrawCube({x,y,z},w,h,d,Shade(c));}
float Turn(float a,float t,float k){return a+atan2f(sinf(t-a),cosf(t-a))*k;}
Vector2 Fwd(float h){return {sinf(h),cosf(h)};}
bool Hit(Vector2 p,float r){
    if(p.x<-6||p.y<-6||p.x>W+6||p.y>W+6)return true;
    for(auto&b:boxes) if(fabsf(p.x-b.x)<b.w/2+r&&fabsf(p.y-b.z)<b.d/2+r)return true;
    return false;
}
Vector2 Node(const Car&c){return {c.ix*B-c.dz*2.5f,c.iz*B+c.dx*2.5f};}
void NextNode(Car&c,const Vector2*chase){
    const int D[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
    int best=-1; float score=1e9f;
    for(int i=0;i<4;i++){
        int x=c.ix+D[i][0],z=c.iz+D[i][1];
        if(x<0||z<0||x>N||z>N||(D[i][0]==-c.dx&&D[i][1]==-c.dz))continue;
        float s=chase?Vector2Distance({x*B,z*B},*chase):rnd(0,100)-(D[i][0]==c.dx&&D[i][1]==c.dz?50:0);
        if(s<score){score=s;best=i;}
    }
    if(best<0){c.dx=-c.dx;c.dz=-c.dz;}else{c.dx=D[best][0];c.dz=D[best][1];}
    c.ix+=c.dx;c.iz+=c.dz;
}
Car Traffic(int x,int z,bool cop){
    Car c{}; c.ix=x;c.iz=z;c.dx=x<N?1:-1;c.cop=cop;
    Color pal[5]={RED,BLUE,GOLD,PURPLE,LIGHTGRAY}; c.c=cop?RAYWHITE:pal[GetRandomValue(0,4)];
    c.hp=100;c.fuel=100;c.p=Node(c);NextNode(c,nullptr);c.h=atan2f((float)c.dx,(float)c.dz);return c;
}
void Build(){
    for(int n=0;n<2;n++)for(int s=0;s<4;s++){
        Color wall[4]={{150,80,65,255},{175,170,155,255},{70,95,125,255},{190,150,95,255}};
        Image im=GenImageColor(64,64,n?ColorBrightness(wall[s],-0.6f):wall[s]);
        for(int y=0;y<4;y++)for(int x=0;x<4;x++)
            ImageDrawRectangle(&im,x*16+3,y*16+3,10,10,n&&GetRandomValue(0,2)==0?Color{255,225,120,255}:(n?Color{20,25,40,255}:Color{130,190,220,255}));
        tex[n][s]=LoadTextureFromImage(im);SetTextureWrap(tex[n][s],TEXTURE_WRAP_REPEAT);UnloadImage(im);
    }
    for(int i=0;i<N;i++)for(int j=0;j<N;j++){
        float cx=i*B+20,cz=j*B+20;
        if((i*7+j*3)%6==0){for(int t=0;t<8;t++)trees.push_back({cx+rnd(-11,11),0,cz+rnd(-11,11)});}
        else if(i==5&&j==4){
            boxes.push_back({220,173,14,.6f,5,1});boxes.push_back({213,180,.6f,14,5,1});boxes.push_back({227,180,.6f,14,5,1});
            boxes.push_back({215.5f,187,5,.6f,5,1});boxes.push_back({224.5f,187,5,.6f,5,1});
        }
        else for(int a=-1;a<=1;a+=2)for(int b=-1;b<=1;b+=2){
            float downtown=1-Vector2Distance({cx,cz},{W/2,W/2})/W;
            boxes.push_back({cx+a*6.f,cz+b*6.f,rnd(8,11),rnd(8,11),rnd(6,14)+downtown*downtown*rnd(0,45),GetRandomValue(0,3)});
        }
        for(int k=0;k<3;k++){
            Ped p{};p.bx=i;p.bz=j;p.k=GetRandomValue(0,3);
            float x0=i*B+6.2f,x1=x0+27.6f,z0=j*B+6.2f,z1=z0+27.6f;
            if(p.k==0)p.p={rnd(x0,x1),z0};
            else if(p.k==1)p.p={x1,rnd(z0,z1)};
            else if(p.k==2)p.p={rnd(x0,x1),z1};
            else p.p={x0,rnd(z0,z1)};
            p.c={(unsigned char)GetRandomValue(50,240),(unsigned char)GetRandomValue(50,240),(unsigned char)GetRandomValue(50,240),255};
            peds.push_back(p);
        }
    }
    for(int i=0;i<70;i++)cars.push_back(Traffic(GetRandomValue(0,N),GetRandomValue(0,N),false));
}
void Wall(float ax,float az,float bx,float bz,float h){
    float u=Vector2Distance({ax,az},{bx,bz})/8,v=h/8;
    rlTexCoord2f(0,v);rlVertex3f(ax,0,az);rlTexCoord2f(u,v);rlVertex3f(bx,0,bz);
    rlTexCoord2f(u,0);rlVertex3f(bx,h,bz);rlTexCoord2f(0,0);rlVertex3f(ax,h,az);
}
void Building(const Box&b,bool night){
    float x0=b.x-b.w/2,x1=b.x+b.w/2,z0=b.z-b.d/2,z1=b.z+b.d/2;
    Color c=night?WHITE:Shade(WHITE);
    rlSetTexture(tex[night][b.t].id);rlBegin(RL_QUADS);rlColor4ub(c.r,c.g,c.b,255);
    Wall(x0,z1,x1,z1,b.h);Wall(x1,z1,x1,z0,b.h);Wall(x1,z0,x0,z0,b.h);Wall(x0,z0,x0,z1,b.h);
    rlEnd();rlSetTexture(0);
    Cube(b.x,b.h+.2f,b.z,b.w+.4f,.4f,b.d+.4f,DARKGRAY);
}
void Limb(float x,float y,float a,float w,float len,Color c){
    rlPushMatrix();rlTranslatef(x,y,0);rlRotatef(a,1,0,0);Cube(0,-len/2,0,w,len,w,c);rlPopMatrix();
}
void Person(Vector2 p,float h,float ph,Color shirt,bool dead){
    rlPushMatrix();rlTranslatef(p.x,0,p.y);rlRotatef(h*RAD2DEG,0,1,0);
    if(dead){rlTranslatef(0,.3f,0);rlRotatef(-90,1,0,0);}
    float s=sinf(ph)*35;
    for(int i=-1;i<=1;i+=2){Limb(i*.18f,.9f,s*i,.25f,.9f,DARKBLUE);Limb(i*.47f,1.65f,-s*i,.2f,.75f,shirt);}
    Cube(0,1.28f,0,.7f,.8f,.35f,shirt);Cube(0,1.93f,0,.42f,.42f,.42f,BEIGE);Cube(0,2.17f,-.03f,.46f,.14f,.48f,DARKBROWN);
    rlPopMatrix();
}
void DrawCar(const Car&c,bool siren){
    rlPushMatrix();rlTranslatef(c.p.x,0,c.p.y);rlRotatef(c.h*RAD2DEG,0,1,0);
    Color body=c.hp<100?ColorBrightness(c.c,-.45f*(1.0f-c.hp/100.0f)):c.c;
    Cube(0,.8f,0,2,.7f,4.2f,body);Cube(0,1.45f,-.3f,1.8f,.65f,2.1f,SKYBLUE);Cube(0,1.83f,-.3f,1.85f,.12f,2,c.cop?BLACK:body);
    if(c.hp<65&&((int)(GetTime()*8)%2==0))DrawSphere({0,2.15f,-1.25f},.25f+(65-c.hp)*.006f,Fade(GRAY,.45f));
    for(int a=-1;a<=1;a+=2){
        for(int b=-1;b<=1;b+=2)DrawCylinderEx({a*.85f,.45f,b*1.35f},{a*1.15f,.45f,b*1.35f},.45f,.45f,10,Shade({30,30,30,255}));
        DrawCube({a*.65f,.85f,2.12f},.4f,.25f,.05f,YELLOW);DrawCube({a*.65f,.85f,-2.12f},.4f,.25f,.05f,MAROON);
    }
    if(c.cop)DrawCube({0,2.02f,-.3f},1.2f,.25f,.4f,siren&&((int)(GetTime()*6)&1)?RED:BLUE);
    rlPopMatrix();
}
int main(int argc,char**argv){
    bool test=argc>1&&std::string(argv[1])=="--test";
    SetConfigFlags(FLAG_MSAA_4X_HINT|FLAG_WINDOW_RESIZABLE);
    InitWindow(1280,720,"Neon City");InitAudioDevice();SetTargetFPS(test?0:60);SetRandomSeed(7);Build();
    Vector2 pos={200,210},goal={STORY[0].x,STORY[0].z};
    float yaw=0,camYaw=0,camPitchOffset=0,ph=0,health=100,maxHealth=100,armor=25,stamina=100,calm=0,day=60,msg=0,arrest=0,reloadTimer=0;int wanted=0,cash=0,ride=-1,frame=0,gun=0,job=0,ammo[3]={12,30,6},reserve[3]={60,150,24},level=1,xp=0,xpNext=100,reloadingGun=0;float cool=0;bool inShop=false,gunSw=false,saved=false,loaded=false,bought=false,jobDone=false,fired=false,cursorCaptured=true,showMap=true,showFps=true;float mouseSensitivity=.0028f;
    Sound sBang=Synth(90,.18f,.9f),sCash=Synth(880,.25f,0),sEng=Synth(70,.5f,.25f),sSiren=Synth(700,.4f,0);
    const char*text="";
    Car own{};own.p={202.5f,213};own.c=ORANGE;own.hp=100;own.fuel=100;own.parked=true;cars.push_back(own);
    camYaw=yaw;if(!test)DisableCursor();
    bool entered=false,exited=false,crime=false,chased=false,solid=false,invalidSaveRejected=false,policeRecovered=false,copAvoidedTraffic=false;int recoveryCop=-1,trafficTestCop=-1;Vector2 recoveryStart{},trafficCopStart{};float moved=0,driven=0;Vector2 first=cars[0].p;
    while(!WindowShouldClose()&&!(test&&frame>=1000)){
        float dt=test?1.f/60:fminf(GetFrameTime(),.05f);frame++;day+=dt;msg-=dt;
        In in;
        if(test){
            if(frame<25)in.fwd=1;
            if(frame==30||frame==360)in.use=true;
            if(frame>30&&frame<300)in.fwd=1;
            if(frame>300&&frame<355)in.fwd=-1;
            if(frame==400){Ped&p=peds[0];p.p=Vector2Add(pos,Vector2Scale(Fwd(yaw),8));p.dead=0;in.fire=true;}
            if(frame==410)in.save=true;
            if(frame==411)cash=-77;
            if(frame==412)in.load=true;
            if(frame==413){FILE*bad=fopen("save.txt","w");if(bad){fprintf(bad,"NEON2 broken save data");fclose(bad);}cash=1234;}
            if(frame==414)in.load=true;
            if(frame==420)in.gun=2;
            // Exercise police obstacle recovery in a deterministic, isolated street.
            if(frame==700){
                for(auto&c:cars)if(c.cop)c.parked=true;
                boxes.push_back({20,20,6,12,10,0});
                Car testCop{};testCop.p={10,20};testCop.h=PI/2;testCop.cop=true;
                testCop.hp=100;testCop.fuel=100;testCop.ix=0;testCop.iz=1;testCop.dx=1;testCop.dz=0;
                cars.push_back(testCop);recoveryCop=(int)cars.size()-1;recoveryStart=testCop.p;
                pos={30,20};wanted=1;calm=0;
            }
            if(frame==760&&recoveryCop>=0)
                policeRecovered=Vector2Distance(cars[recoveryCop].p,recoveryStart)>.5f;
            if(frame==761){
                wanted=0;if(recoveryCop>=0)cars[recoveryCop].parked=true;
                if(!boxes.empty())boxes.pop_back();
            }
            // Keep a parked traffic vehicle directly in front of a pursuing cop.
            if(frame==800){
                for(auto&c:cars)c.parked=true;
                Car blocker{};blocker.p={13,40};blocker.h=PI/2;blocker.parked=true;cars.push_back(blocker);
                Car testCop{};testCop.p={10,40};testCop.h=PI/2;testCop.cop=true;
                testCop.hp=100;testCop.fuel=100;testCop.ix=0;testCop.iz=1;testCop.dx=1;testCop.dz=0;
                cars.push_back(testCop);trafficTestCop=(int)cars.size()-1;trafficCopStart=testCop.p;
                pos={30,40};wanted=1;calm=0;
            }
            if(frame==830&&trafficTestCop>=0)
                copAvoidedTraffic=Vector2Distance(cars[trafficTestCop].p,trafficCopStart)<.1f;
            if(frame==831){wanted=0;if(trafficTestCop>=0)cars[trafficTestCop].parked=true;}
            if(frame==905){wanted=0;if(ride>=0){cars[ride].driven=false;ride=-1;}pos={220,192};yaw=PI;camYaw=PI;cash=500;}
            if(frame>905&&frame<960)in.fwd=1;
            if(frame==961)in.buy=true;
            if(frame==965)pos=goal;
        }else{
            in.fwd=(float)IsKeyDown(KEY_W)-IsKeyDown(KEY_S);in.side=(float)IsKeyDown(KEY_D)-IsKeyDown(KEY_A);
            in.turn=(float)IsKeyDown(KEY_RIGHT)-IsKeyDown(KEY_LEFT);in.use=IsKeyPressed(KEY_E);in.fire=IsMouseButtonDown(MOUSE_BUTTON_LEFT)||IsKeyDown(KEY_SPACE);in.brake=IsKeyDown(KEY_SPACE);in.aim=IsMouseButtonDown(MOUSE_BUTTON_RIGHT);in.sprint=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);in.reload=IsKeyPressed(KEY_R);in.save=IsKeyPressed(KEY_F5);in.load=IsKeyPressed(KEY_F9);in.buy=IsKeyPressed(KEY_B);in.heal=IsKeyPressed(KEY_H);in.armorBuy=IsKeyPressed(KEY_J);in.repair=IsKeyPressed(KEY_K);in.refuel=IsKeyPressed(KEY_U);
            in.gun=IsKeyPressed(KEY_ONE)?0:IsKeyPressed(KEY_TWO)?1:IsKeyPressed(KEY_THREE)?2:-1;
            if(IsKeyPressed(KEY_ESCAPE)){cursorCaptured=!cursorCaptured;if(cursorCaptured)DisableCursor();else EnableCursor();}
            if(IsKeyPressed(KEY_M))showMap=!showMap;
            if(IsKeyPressed(KEY_F3))showFps=!showFps;
            if(IsKeyPressed(KEY_LEFT_BRACKET))mouseSensitivity=Clamp(mouseSensitivity*.8f,.0007f,.01f);
            if(IsKeyPressed(KEY_RIGHT_BRACKET))mouseSensitivity=Clamp(mouseSensitivity*1.25f,.0007f,.01f);
            if(cursorCaptured){Vector2 md=GetMouseDelta();camYaw+=md.x*mouseSensitivity;camPitchOffset=Clamp(camPitchOffset-md.y*mouseSensitivity,-.65f,.65f);}
        }
        auto Crime=[&](){if(wanted<6)wanted++;calm=0;crime=true;};
        if(in.use){
            if(ride>=0){
                Car&c=cars[ride];Vector2 f=Fwd(c.h),out={c.p.x+f.y*2.5f,c.p.y-f.x*2.5f};
                if(Hit(out,.5f))out={c.p.x-f.y*2.5f,c.p.y+f.x*2.5f};
                if(!Hit(out,.5f)){pos=out;c.driven=false;c.parked=true;c.v=0;ride=-1;exited=true;camYaw=c.h;}
            }else for(int i=0;i<(int)cars.size();i++)if(Vector2Distance(pos,cars[i].p)<4.5f){
                if(!cars[i].parked)Crime();
                ride=i;cars[i].driven=true;cars[i].parked=false;yaw=cars[i].h;camYaw=cars[i].h;entered=true;break;
            }
        }
        if(in.gun>=0){gun=in.gun;gunSw=gunSw||gun==2;}
        cool-=dt;inShop=fabsf(pos.x-220)<6&&pos.y>174&&pos.y<186;
        if(reloadTimer>0){reloadTimer-=dt;if(reloadTimer<=0){int need=GUNS[reloadingGun].mag-ammo[reloadingGun];int take=(int)fminf((float)need,(float)reserve[reloadingGun]);ammo[reloadingGun]+=take;reserve[reloadingGun]-=take;reloadTimer=0;text="RELOADED";msg=1.2f;}}
        if(in.reload&&reloadTimer<=0&&ammo[gun]<GUNS[gun].mag&&reserve[gun]>0){reloadingGun=gun;reloadTimer=GUNS[reloadingGun].reload;text="RELOADING";msg=1.0f;}
        if(in.buy&&inShop&&cash>=200){cash-=200;reserve[0]+=36;reserve[1]+=90;reserve[2]+=18;PlaySound(sCash);bought=true;text="AMMO RESTOCKED";msg=1.6f;}
        if(in.heal&&inShop&&cash>=150&&health<maxHealth){cash-=150;health=maxHealth;PlaySound(sCash);text="MEDKIT USED";msg=1.6f;}
        if(in.armorBuy&&inShop&&cash>=250&&armor<100){cash-=250;armor=100;PlaySound(sCash);text="ARMOR RESTORED";msg=1.6f;}
        if(in.repair&&inShop&&ride>=0&&cash>=250&&cars[ride].hp<100){cash-=250;cars[ride].hp=100;PlaySound(sCash);text="VEHICLE REPAIRED";msg=1.6f;}
        if(in.refuel&&inShop&&ride>=0&&cash>=150&&cars[ride].fuel<100){cash-=150;cars[ride].fuel=100;PlaySound(sCash);text="VEHICLE REFUELED";msg=1.6f;}
        stamina=Clamp(stamina+(in.sprint&&ride<0&&in.fwd>0&&stamina>0?-24.0f:15.0f)*dt,0,100);
        if(in.save){FILE*o=fopen("save.txt","w");if(o){fprintf(o,"NEON2 %d %d %d %d %d %d %f %f %d %d %d %d %d %f %f %f %f",cash,job,ammo[0],ammo[1],ammo[2],gun,pos.x,pos.y,reserve[0],reserve[1],reserve[2],level,xp,maxHealth,health,armor,stamina);fclose(o);saved=true;text="GAME SAVED";msg=2;}}
        if(in.load){
            FILE*o=fopen("save.txt","r");
            char signature[16]={};
            int nextCash=0,nextJob=0,nextAmmo[3]={},nextGun=0;
            int nextReserve[3]={},nextLevel=1,nextXp=0;
            float nextX=0,nextY=0,nextMaxHealth=100,nextHealth=100,nextArmor=25,nextStamina=100;
            bool parsed=false;
            if(o&&fscanf(o,"%15s",signature)==1){
                if(std::string(signature)=="NEON2"){
                    parsed=fscanf(o,"%d %d %d %d %d %d %f %f %d %d %d %d %d %f %f %f %f",
                        &nextCash,&nextJob,&nextAmmo[0],&nextAmmo[1],&nextAmmo[2],&nextGun,
                        &nextX,&nextY,&nextReserve[0],&nextReserve[1],&nextReserve[2],
                        &nextLevel,&nextXp,&nextMaxHealth,&nextHealth,&nextArmor,&nextStamina)==17;
                }else{
                    rewind(o);
                    parsed=fscanf(o,"%d %d %d %d %d %d %f %f",
                        &nextCash,&nextJob,&nextAmmo[0],&nextAmmo[1],&nextAmmo[2],
                        &nextGun,&nextX,&nextY)==8;
                }
            }
            if(o)fclose(o);

            // Validate the complete snapshot before changing live gameplay state.
            // A truncated or edited save must never leave partially loaded values.
            bool valid=parsed&&nextCash>=0&&nextJob>=0&&nextJob<=5&&nextGun>=0&&nextGun<3&&
                nextAmmo[0]>=0&&nextAmmo[0]<=GUNS[0].mag&&
                nextAmmo[1]>=0&&nextAmmo[1]<=GUNS[1].mag&&
                nextAmmo[2]>=0&&nextAmmo[2]<=GUNS[2].mag&&
                nextX>=0&&nextY>=0&&nextX<=W&&nextY<=W&&
                isfinite(nextX)&&isfinite(nextY);
            if(valid&&std::string(signature)=="NEON2"){
                long long nextXpLimit=100LL+static_cast<long long>(nextLevel)*50LL;
                valid=nextReserve[0]>=0&&nextReserve[0]<=100000&&
                    nextReserve[1]>=0&&nextReserve[1]<=100000&&
                    nextReserve[2]>=0&&nextReserve[2]<=100000&&
                    nextLevel>=1&&nextLevel<=10000&&nextXp>=0&&nextXp<nextXpLimit&&
                    isfinite(nextMaxHealth)&&isfinite(nextHealth)&&
                    isfinite(nextArmor)&&isfinite(nextStamina)&&
                    nextMaxHealth>=1&&nextMaxHealth<=100000&&
                    nextHealth>0&&nextHealth<=nextMaxHealth&&
                    nextArmor>=0&&nextArmor<=100&&
                    nextStamina>=0&&nextStamina<=100;
            }
            if(valid&&!Hit({nextX,nextY},.5f)){
                cash=nextCash;job=nextJob;gun=nextGun;
                ammo[0]=nextAmmo[0];ammo[1]=nextAmmo[1];ammo[2]=nextAmmo[2];
                if(std::string(signature)=="NEON2"){
                    reserve[0]=nextReserve[0];reserve[1]=nextReserve[1];reserve[2]=nextReserve[2];
                    level=nextLevel;xp=nextXp;xpNext=100+level*50;
                    maxHealth=nextMaxHealth;health=nextHealth;armor=nextArmor;stamina=nextStamina;
                }
                if(ride>=0){cars[ride].driven=false;cars[ride].parked=true;ride=-1;}
                pos={nextX,nextY};
                if(job<5)goal={STORY[job].x,STORY[job].z};
                loaded=true;text="GAME LOADED";msg=2;
            }else{
                loaded=false;text="SAVE INVALID";msg=2;
            }
        }
        if(test&&frame==414)invalidSaveRejected=(cash==1234&&!loaded);
        camYaw+=in.turn*2.2f*dt;
        if(ride>=0){
            Car&c=cars[ride];
            if(c.hp<=0){c.v=0;text="VEHICLE WRECKED";msg=.4f;}
            else if(in.brake){c.v*=fmaxf(0,1-11.0f*dt);}
            else if(fabsf(in.fwd)>.01f&&c.fuel<=0){c.v*=fmaxf(0,1-3*dt);text="OUT OF FUEL";msg=.4f;}
            else{float topSpeed=30.0f*(.25f+.75f*c.hp/100.0f);c.v=Clamp(c.v+in.fwd*18*dt,-topSpeed*.34f,topSpeed);if(in.fwd==0)c.v*=1-dt;}
            if(fabsf(c.v)>.1f)c.fuel=fmaxf(0,c.fuel-fabsf(c.v)*dt*.025f);
            c.h-=in.side*1.8f*dt*Clamp(c.v/10,-1,1);
            Vector2 n=Vector2Add(c.p,Vector2Scale(Fwd(c.h),c.v*dt));
            int collisionCar=-1;
            if(!Hit(n,1.4f))for(int j=0;j<(int)cars.size();j++){
                if(j==ride||cars[j].driven)continue;
                if(Vector2Distance(n,cars[j].p)<2.65f){collisionCar=j;break;}
            }
            if(Hit(n,1.4f)||collisionCar>=0){
                float impact=fmaxf(4.0f,fabsf(c.v)*.45f);c.hp=fmaxf(0,c.hp-impact);
                if(collisionCar>=0)cars[collisionCar].hp=fmaxf(0,cars[collisionCar].hp-impact*.55f);
                c.v*=-.18f;if(c.hp<=0){c.v=0;text="VEHICLE WRECKED";msg=2;}else{text="COLLISION";msg=.6f;}
            }else{driven+=Vector2Distance(c.p,n);c.p=n;}
            pos=c.p;yaw=Turn(yaw,c.h,4*dt);
        }else{
            Vector2 f=Fwd(camYaw),r={-f.y,f.x};
            Vector2 m=Vector2Add(Vector2Scale(f,in.fwd),Vector2Scale(r,in.side));
            if(Vector2Length(m)>0){
                float speed=(in.sprint&&in.fwd>0&&stamina>0)?13.5f:8.0f;
                m=Vector2Scale(Vector2Normalize(m),speed*dt);ph+=dt*11;yaw=atan2f(m.x,m.y);
                if(!Hit({pos.x+m.x,pos.y},.5f))pos.x+=m.x;
                if(!Hit({pos.x,pos.y+m.y},.5f))pos.y+=m.y;
            }else ph=0;
        }
        if(Hit(pos,.1f))solid=true;
        float camDistance=ride>=0?14.0f:(in.aim?5.5f:9.0f);
        float basePitch=-atan2f(2.5f,camDistance+12.0f);
        float cameraPitch=Clamp(basePitch+camPitchOffset,-.45f,.60f);
        Vector2 cameraForward=Fwd(camYaw);
        while(camDistance>2.6f&&Hit({pos.x-cameraForward.x*camDistance,pos.y-cameraForward.y*camDistance},.55f))camDistance-=.5f;
        float lookRange=camDistance+12.0f;
        Vector3 cameraTarget={pos.x+cameraForward.x*12.0f,4.0f+tanf(cameraPitch)*lookRange,pos.y+cameraForward.y*12.0f};
        Vector3 cameraPosition={pos.x-cameraForward.x*camDistance,4.0f,pos.y-cameraForward.y*camDistance};
        Camera3D cam={cameraPosition,cameraTarget,{0,1,0},in.aim?49.0f:66.0f,CAMERA_PERSPECTIVE};
        Ray aimRay=GetMouseRay({GetScreenWidth()/2.0f,GetScreenHeight()/2.0f},cam);
        Vector2 aimDir=Vector2Normalize({aimRay.direction.x,aimRay.direction.z});
        if(Vector2Length(aimDir)<.1f)aimDir=Fwd(camYaw);
        float nearestCover=GUNS[gun].range;
        for(const auto&b:boxes){
            if(Vector2Distance(pos,{b.x,b.z})>GUNS[gun].range+fmaxf(b.w,b.d))continue;
            BoundingBox wall={{b.x-b.w*.5f,0,b.z-b.d*.5f},{b.x+b.w*.5f,b.h,b.z+b.d*.5f}};
            RayCollision wallHit=GetRayCollisionBox(aimRay,wall);
            if(wallHit.hit&&wallHit.distance>0)nearestCover=fminf(nearestCover,wallHit.distance);
        }
        bool crosshairTarget=false;
        for(const auto&p:peds)if(p.dead<=0){
            BoundingBox body={{p.p.x-.42f,.15f,p.p.y-.36f},{p.p.x+.42f,2.25f,p.p.y+.36f}};
            RayCollision bodyHit=GetRayCollisionBox(aimRay,body);
            if(bodyHit.hit&&bodyHit.distance>0&&bodyHit.distance<nearestCover){crosshairTarget=true;break;}
        }
        bool shot=in.fire&&ride<0&&cool<=0&&ammo[gun]>0&&reloadTimer<=0;
        if(shot){cool=GUNS[gun].delay;ammo[gun]--;PlaySound(sBang);fired=true;yaw=atan2f(aimDir.x,aimDir.y);}
        if(ride>=0&&!IsSoundPlaying(sEng)){SetSoundPitch(sEng,.8f+fabsf(cars[ride].v)/20);PlaySound(sEng);}
        if(shot)for(auto&p:peds)if(Vector2Distance(p.p,pos)<30)p.flee=5;
        if(shot){int left=GUNS[gun].hits;float pad=gun==2?1.0f:.08f;
            for(auto&p:peds){
                if(left<=0)break;if(p.dead>0)continue;
                BoundingBox body={{p.p.x-.42f-pad,.12f-pad,p.p.y-.36f-pad},{p.p.x+.42f+pad,2.25f+pad,p.p.y+.36f+pad}};
                RayCollision hit=GetRayCollisionBox(aimRay,body);
                if(hit.hit&&hit.distance>0&&hit.distance<nearestCover&&hit.distance<GUNS[gun].range){
                    p.dead=8;cash+=20;text="HIT  +$20";msg=.7f;Crime();xp+=25;
                    while(xp>=xpNext){xp-=xpNext;level++;xpNext=100+level*50;maxHealth+=10;health=fminf(maxHealth,health+25);armor=fminf(100,armor+10);cash+=100;text="LEVEL UP! +$100";msg=2.2f;}
                    left--;
                }
            }
        }
        int cops=0;for(auto&c:cars)cops+=c.cop;
        if(wanted>0&&cops<wanted+1&&cops<7&&frame%60==0){
            int x=(int)Clamp(roundf(pos.x/B)-1,0,N),z=(int)Clamp(roundf(pos.y/B)-1,0,N);
            cars.push_back(Traffic(x,z,true));
        }
        bool near30=false,touching=false;
        for(int i=0;i<(int)cars.size();i++){
            Car&c=cars[i];if(c.driven||c.parked)continue;
            float d=Vector2Distance(c.p,pos);bool chase=c.cop&&wanted>0;
            if(chase&&d<30){near30=true;chased=true;if(!IsSoundPlaying(sSiren)){SetSoundPitch(sSiren,1+(frame/30%2)*.3f);PlaySound(sSiren);}}
            if(chase&&d>150){Car n=Traffic((int)Clamp(roundf(pos.x/B)+1,0,N),(int)Clamp(roundf(pos.y/B)+1,0,N),true);c=n;continue;}
            Vector2 target=Node(c);bool direct=chase&&d<22;
            if(direct)target=pos;
            if(!direct&&Vector2Distance(c.p,target)<2){NextNode(c,chase?&pos:nullptr);target=Node(c);}
            Vector2 to=Vector2Subtract(target,c.p);
            c.h=Turn(c.h,atan2f(to.x,to.y),Clamp(8*dt,0,1));
            bool stop=false;Vector2 ahead=Vector2Add(c.p,Vector2Scale(Fwd(c.h),4));
            if(!chase&&Vector2Distance(ahead,pos)<3)stop=true;
            // Pursuing police must still respect occupied road space. Without
            // this check they drive through traffic instead of queuing safely.
            for(int j=0;j<(int)cars.size();j++)
                if(j!=i&&Vector2Distance(ahead,cars[j].p)<2.5f&&cosf(c.h-cars[j].h)>.7f)stop=true;
            c.v=stop?0:(chase?19.f:10.f);
            float step=fminf(c.v*dt,Vector2Length(to));
            Vector2 n=Vector2Add(c.p,Vector2Scale(Fwd(c.h),step));
            // A direct pursuit line can run into a building. Rejoin the road
            // waypoint route instead of freezing the police car against cover.
            if(direct&&Hit(n,1)){
                direct=false;
                target=Node(c);
                to=Vector2Subtract(target,c.p);
                c.h=Turn(c.h,atan2f(to.x,to.y),Clamp(8*dt,0,1));
                step=fminf(10.f*dt,Vector2Length(to));
                n=Vector2Add(c.p,Vector2Scale(Fwd(c.h),step));
            }
            if(!Hit(n,1))c.p=n;
            if(chase&&Vector2Distance(c.p,pos)<3.5f){touching=true;if(ride>=0){float damage=6*dt;float blocked=fminf(armor,damage);armor-=blocked;health-=damage-blocked;}}
        }
        for(auto&p:peds){
            if(p.dead>0){p.dead-=dt;if(p.dead<=0)p.p={p.bx*B+6.2f,p.bz*B+6.2f};continue;}
            if(Vector2Distance(p.p,pos)>135.0f){p.flee=0;continue;}
            float x0=p.bx*B+6.2f,x1=x0+27.6f,z0=p.bz*B+6.2f,z1=z0+27.6f;
            Vector2 k[4]={{x0,z0},{x1,z0},{x1,z1},{x0,z1}};
            Vector2 to=Vector2Subtract(k[p.k],p.p);float sp=p.flee>0?6.f:1.8f;p.flee-=dt;
            if(Vector2Length(to)<.5f)p.k=(p.k+1)%4;
            else{p.p=Vector2Add(p.p,Vector2Scale(Vector2Normalize(to),sp*dt));p.h=atan2f(to.x,to.y);p.ph+=sp*dt*4;}
            if(ride>=0&&fabsf(cars[ride].v)>6&&Vector2Distance(p.p,pos)<2){p.dead=8;Crime();}
        }
        calm+=dt;if(wanted&&calm>20&&!near30){wanted=0;}
        arrest=(touching&&ride<0)?arrest+dt:0;
        if(health<=0||arrest>2){
            text=health<=0?"WASTED":"BUSTED";msg=3;cash/=2;health=maxHealth;armor=fmaxf(0,armor-25);wanted=0;arrest=0;
            if(ride>=0){cars[ride].driven=false;cars[ride].parked=true;ride=-1;}
            pos={200,210};
        }
        if(Vector2Distance(pos,goal)<4&&(job!=2||ride>=0)){
            int pay=job<5?STORY[job].pay:500;cash+=pay;text=TextFormat("MISSION PASSED +$%d",pay);msg=3;PlaySound(sCash);
            xp+=80+job*25;while(xp>=xpNext){xp-=xpNext;level++;xpNext=100+level*50;maxHealth+=10;health=fminf(maxHealth,health+25);armor=fminf(100,armor+10);cash+=100;text="LEVEL UP! +$100";msg=2.2f;}
            if(job==0)jobDone=true;job++;
            goal=job<5?Vector2{STORY[job].x,STORY[job].z}:Vector2{(float)GetRandomValue(0,N)*B,(float)GetRandomValue(0,N)*B};}

        float sun=sinf(day*2*PI/240);lt=Clamp(.65f+sun*.6f,.35f,1);bool night=sun<-.2f;
        Vector2 f=Fwd(camYaw);
        auto Seen=[&](float x,float z,float r){return Vector2Distance(pos,{x,z})<r;};
        BeginDrawing();ClearBackground(Shade(SKYBLUE));BeginMode3D(cam);
        Cube(W/2,-1.2f,W/2,W+400,1,W+400,{40,100,170,255});
        Cube(W/2,-.45f,W/2,W+14,.8f,W+14,{55,58,62,255});
        for(int i=0;i<N;i++)for(int j=0;j<N;j++)if(Seen(i*B+20,j*B+20,260))
            Cube(i*B+20,0,j*B+20,30,.14f,30,(i*7+j*3)%6==0?Color{65,140,60,255}:Color{150,150,145,255});
        for(int i=0;i<=N;i++)for(float s=3;s<W;s+=6){
            if(fmodf(s,B)<6||fmodf(s,B)>34)continue;
            if(Seen(i*B,s,120))Cube(i*B,0,s,.25f,.08f,2.5f,GOLD);
            if(Seen(s,i*B,120))Cube(s,0,i*B,2.5f,.08f,.25f,GOLD);
        }
        for(auto&b:boxes)if(Seen(b.x,b.z,260))Building(b,night);
        for(auto&t:trees)if(Seen(t.x,t.z,200)){
            Cube(t.x,1.3f,t.z,.6f,2.6f,.6f,BROWN);
            float sway=sinf(day*2+t.x)*.15f;
            Cube(t.x+sway,3.4f,t.z,2.8f,2,2.8f,DARKGREEN);Cube(t.x+sway*1.5f,4.9f,t.z,1.7f,1.2f,1.7f,GREEN);
        }
        for(auto&c:cars)if(Seen(c.p.x,c.p.y,180))DrawCar(c,wanted>0);
        for(auto&p:peds)if(Seen(p.p.x,p.p.y,110))Person(p.p,p.h,p.ph,p.c,p.dead>0);
        if(ride<0)Person(pos,yaw,ph,MAROON,false);
        if(shot||(test&&frame==400)){Vector3 end=Vector3Add(aimRay.position,Vector3Scale(aimRay.direction,GUNS[gun].range));DrawLine3D(aimRay.position,end,YELLOW);}
        Cube(220,.6f,174.5f,6,1.2f,1.2f,BROWN);Cube(216,.5f,177,1.5f,1,1.5f,DARKGREEN);Cube(224,.5f,177,1.5f,1,1.5f,DARKGREEN);Cube(220,.12f,180,10,.05f,8,MAROON);
        DrawCylinder({goal.x,0,goal.y},2,2,20,16,Fade(GOLD,.4f));
        EndMode3D();
        DrawText(TextFormat("$%d   HP %d/%d   ARMOR %d",cash,(int)health,(int)maxHealth,(int)armor),20,20,24,WHITE);
        DrawText(TextFormat("LVL %d   XP %d/%d   WANTED %.*s",level,xp,xpNext,wanted,"******"),20,50,20,GOLD);
        DrawRectangle(20,76,170,7,DARKGRAY);DrawRectangle(20,76,(int)(170*stamina/100.0f),7,GREEN);
        DrawText(TextFormat("%s  %d/%d  RESERVE %d  [1-3]  R reload",GUNS[gun].name,ammo[gun],GUNS[gun].mag,reserve[gun]),20,91,19,WHITE);
        if(reloadTimer>0)DrawText("RELOADING...",20,117,18,ORANGE);
        DrawText(job<5?STORY[job].brief:"Free roam: reach the beacon for cash",20,GetScreenHeight()-76,20,GOLD);
        if(inShop)DrawText("SAFEHOUSE  |  B ammo $200  H medkit $150  J armor $250  K repair $250  U fuel $150",GetScreenWidth()/2-430,GetScreenHeight()-112,18,GREEN);
        if(ride>=0)DrawText(TextFormat("CAR  CONDITION %d%%   FUEL %d%%",(int)cars[ride].hp,(int)cars[ride].fuel),20,127,18,ORANGE);
        DrawText("WASD move  Mouse look  LMB fire  RMB aim  Shift sprint  Space brake  E car  ESC cursor",20,GetScreenHeight()-35,16,WHITE);
        DrawText(TextFormat("MOUSE SENS %.4f  [ / ] adjust  M map  F3 FPS",mouseSensitivity),20,145,16,LIGHTGRAY);
        DrawText(TextFormat("OBJECTIVE DISTANCE  %.0f m",Vector2Distance(pos,goal)),20,168,17,GOLD);
        if(showFps)DrawFPS(GetScreenWidth()-92,GetScreenHeight()-30);
        int cx=GetScreenWidth()/2,cy=GetScreenHeight()/2;Color cross=reloadTimer>0?ORANGE:WHITE;
        if(crosshairTarget)cross=RED;
        DrawCircleLines(cx,cy,7,cross);DrawLine(cx-17,cy,cx-9,cy,cross);DrawLine(cx+9,cy,cx+17,cy,cross);DrawLine(cx,cy-17,cx,cy-9,cross);DrawLine(cx,cy+9,cx,cy+17,cross);DrawCircle(cx,cy,1,cross);
        if(showMap){
            int mx=GetScreenWidth()-180,my=20;float s=160/W;
            DrawRectangle(mx-8,my-8,176,176,Fade(BLACK,.6f));
            for(int i=0;i<=N;i++){
                int grid=static_cast<int>(lroundf(i*B*s));
                DrawLine(mx+grid,my,mx+grid,my+160,GRAY);
                DrawLine(mx,my+grid,mx+160,my+grid,GRAY);
            }
            auto Dot=[&](Vector2 p,Color c){
                DrawCircle(mx+static_cast<int>(lroundf(p.x*s)),my+static_cast<int>(lroundf(p.y*s)),4,c);
            };
            Dot(goal,GOLD);for(auto&c:cars)if(c.cop)Dot(c.p,BLUE);Dot(pos,RED);
        }
        if(msg>0)DrawText(text,GetScreenWidth()/2-MeasureText(text,50)/2,200,50,GOLD);
        EndDrawing();
        if(test&&(frame==200||frame==899||frame==960))TakeScreenshot(frame==200?"drive.png":frame==899?"chase.png":"shop.png");
    }
    moved=Vector2Distance(first,cars[0].p);
    CloseAudioDevice();CloseWindow();
    if(!test)return 0;
    bool ok[]={entered,driven>30,exited,crime,chased,moved>5,!solid,fired,saved&&cash>=0,invalidSaveRejected,gunSw,bought&&reserve[2]>=42,jobDone&&job==1,inShop||bought,policeRecovered,copAvoidedTraffic};
    const char*name[]={"enter car","drive","exit car","wanted on crime","police chase","traffic moves","no clipping","shooting uses ammo","save succeeds","reject corrupt save without changing state","weapon switch","enter shop and buy","story mission","shop reachable","police recovers around obstacle","police avoids stopped traffic"};
    int bad=0;for(int i=0;i<16;i++){printf("%s %s\n",ok[i]?"PASS":"FAIL",name[i]);bad+=!ok[i];}
    return bad;
}
