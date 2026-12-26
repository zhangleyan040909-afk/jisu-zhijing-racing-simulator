#include "Drive.h"
#include "Showcar.h"
#include "EngineSound.h"
#include "Scenery.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <set>
#include <fstream>
#include <sstream>
#ifdef _WIN32
extern "C" __declspec(dllimport) int __stdcall ImmDisableIME(unsigned long);
#endif

namespace hud {
constexpr Color ink{11,21,32,255}, mist{105,121,133,255}, paper{239,244,244,255},
    hot{224,53,34,255}, ice{64,238,227,255}, panel{9,18,29,222}, dim{164,186,202,255};
constexpr Color accents[]={{252,110,37,255},{38,208,187,255},{224,38,50,255}};
constexpr const char* cars[]={"靛蓝  /  均衡","铂银  /  低阻","赤红  /  高下压力"};
constexpr const char* modes[]={"整圈计时","后直道练习","进站换胎"};
constexpr const char* tyre[]={"软胎","中性胎","硬胎"};
constexpr const char* calls[]={"无线电测试，收到请回答。","确认，本圈进站。","确认，留在赛道上。","注意维修区限速。","可以走了！","个人最佳，干得漂亮。","本圈无效，下一圈再来。","前轮抱死，松一点刹车。","停车到位，保持制动。"};
Font cjk{},bold{},mono{};
Font typeface(const char* file, bool chinese, int size){
    std::vector<int> glyphs;
    for(int i=32;i<127;i++)if(i!='|')glyphs.push_back(i);
    if(chinese) {
        int n=0; char* chars=LoadFileText(TextFormat("%s/glyphs.txt",GetApplicationDirectory()));
        if(chars){
            int* cp=LoadCodepoints(chars,&n);
            std::set<int> seen;
            for(int i=0;i<n;i++)if(cp[i]>=127&&seen.insert(cp[i]).second)glyphs.push_back(cp[i]);
            UnloadCodepoints(cp); UnloadFileText(chars);
        }
    }
    int count=0;unsigned char* raw=LoadFileData(file,&count);
    if(!raw)return GetFontDefault();
    // stb_truetype expects its sfnt directory at byte zero. In a TrueType
    // collection the first face's table offsets are already file-relative.
    if (count>=16 && !std::memcmp(raw,"ttcf",4)) {
        unsigned offset=0;
        for(int j=12;j<16;j++)offset=(offset<<8)|raw[j];
        if(offset+12ull<=static_cast<unsigned>(count)){
            unsigned bytes=12+16*((unsigned(raw[offset+4])<<8)|raw[offset+5]);
            if(offset+bytes<=static_cast<unsigned>(count))std::memmove(raw,raw+offset,bytes);
        }
    }
    Font f=LoadFontFromMemory(".ttf",raw,count,size,glyphs.data(),(int)glyphs.size());
    UnloadFileData(raw);
    if(!IsFontValid(f))return GetFontDefault();
    GenTextureMipmaps(&f.texture);
    SetTextureFilter(f.texture,TEXTURE_FILTER_TRILINEAR);
    return f;
}
void text(const char* t,float x,float y,float sz,Color color,Font f,float space=0,bool right=false){
    if(right)x-=MeasureTextEx(f,t,sz,space).x;
    DrawTextEx(f,t,{x,y},sz,space,color);
}
void zh(const char* t,float x,float y,float sz,Color c=ink){text(t,x,y,sz,c,cjk);}
void num(const char* t,float x,float y,float sz,Color c=ink,bool right=false){text(t,x,y,sz,c,mono,0,right);}
void label(const char* t,float x,float y,float sz,Color c=ink,float gap=1){text(t,x,y,sz,c,bold,gap);}
std::string timeStr(double t) {
    if(t<=0)return "--:--.---";
    int m=(int)std::lround(t*1000);
    char b[40];std::snprintf(b,sizeof b,"%02d:%02d.%03d",m/60000,(m/1000)%60,m%1000);return b;
}
void box(float x,float y,float w,float h,Color c){DrawRectangleRec({x,y,w,h},c);}
void slash(float x,float y,float width,float height,float tilt,Color c) {
    DrawTriangle({x+tilt,y},{x,y+height},{x+width,y+height},c);
    DrawTriangle({x+tilt,y},{x+width,y+height},{x+width+tilt,y},c);
}
void sign(int x,int y,Color a) {
    for(int i=0;i<3;i++)slash(x+12*i,y,9,24,9,i==2?hot:a);
}
void map(const shsim::Drive& d,float x,float y,float w,Color stroke,Color marker) {
    // Use the actual simulation coordinates and keep the start straight horizontal.
    static std::vector<Vector2> pts;
    static float minX=1e5f,minY=1e5f,span=0;
    if(pts.empty()) {
        float maxX=-1e5f,maxY=-1e5f;
        for(int i=0;i<=360;++i) {
            const auto p=d.track.at(i*5451./360.);
            Vector2 v{(float)-p.x,(float)-p.y};
            pts.push_back(v); minX=std::min(minX,v.x);minY=std::min(minY,v.y);
            maxX=std::max(maxX,v.x);maxY=std::max(maxY,v.y);
        }
        span=std::max(maxX-minX,maxY-minY);
    }
    auto pt=[&](Vector2 v){return Vector2{x+(v.x-minX)*w/span,y+(v.y-minY)*w/span};};
    for(unsigned i=1;i<pts.size();i++)DrawLineEx(pt(pts[i-1]),pt(pts[i]),3.4f,stroke);
    for(double s:{0.,1430.,2999.}){
        auto k=d.track.at(s);Vector2 p=pt({float(-k.x),float(-k.y)});
        box(p.x-3,p.y-3,6,6,marker);
    }
    auto p=pt({float(-d.car.x),float(-d.car.y)});
    DrawCircleV(p,8,ink); DrawCircleV(p,5,marker);
}
}

struct Game {
    shsim::Drive d;
    int car=0,mode=0,cam=0,call=0,screen=0;
    float angle=.84f,zoom=9.75f,talk=0,cool=0;
    double gasTap=0,brakeTap=0;
    bool mute=false,capture=false,exit=false;
    double best[3]{};
    std::string records;
    Vector2 mouse{};
    bool over(float x,float y,float w,float h)const{return CheckCollisionPointRec(mouse,{x,y,w,h});}
    bool click(float x,float y,float w,float h)const{return over(x,y,w,h)&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT);}
    void say(int cue) {
        call=cue;talk=2.6f; soundfx::radio(cue);
    }
    void init(){
        records=std::string(GetApplicationDirectory())+"best.txt";
        std::ifstream f(records);
        for(auto& t:best)if(!(f>>t)||!std::isfinite(t)||t<0||t>86400)t=0;
    }
    void start() {
        d.reset(mode,car);d.run.bestLap=best[car];
        screen=1;cool=0;cam=0;gasTap=brakeTap=0;
        soundfx::setMuted(mute||capture);
        say(0);
    }
    void update(float dt) {
        using namespace hud;
        // Consume key-down events even if a quick tap was released in the same frame.
        bool presses[512]{};
        while(int k=GetKeyPressed()) if(k>0&&k<512)presses[k]=true;
        auto key=[&](int k){return presses[k]||IsKeyPressed(k);};
        auto pad=[](int b){return IsGamepadAvailable(0)&&IsGamepadButtonPressed(0,b);};
        bool back=key(KEY_ESCAPE)||pad(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);
        bool accept=key(KEY_ENTER)||pad(GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
        if(key(KEY_F11))ToggleBorderlessWindowed();
        if(key(KEY_V)){mute=!mute;soundfx::setMuted(mute||screen!=1||capture);}
        if(screen==0){
            if(back){exit=true;return;}
            if(key(KEY_RIGHT)||key(KEY_D)||pad(GAMEPAD_BUTTON_LEFT_FACE_RIGHT))car=(car+1)%3;
            if(key(KEY_LEFT)||key(KEY_A)||pad(GAMEPAD_BUTTON_LEFT_FACE_LEFT))car=(car+2)%3;
            if(key(KEY_DOWN)||pad(GAMEPAD_BUTTON_LEFT_FACE_DOWN))mode=(mode+1)%3;
            if(key(KEY_UP)||pad(GAMEPAD_BUTTON_LEFT_FACE_UP))mode=(mode+2)%3;
            for(int i=0;i<3;++i){
                if(click(54,286+i*75,337,64))car=i;
                if(key(KEY_ONE+i)||click(57+i*218,684,208,70))mode=i;
            }
            if(mouse.x>410&&mouse.y<634&&IsMouseButtonDown(MOUSE_BUTTON_LEFT))
                angle-=GetMouseDelta().x*.0075f;
            zoom=std::clamp(zoom-GetMouseWheelMove()*.45f,8.6f,12.0f);
            if(accept||click(1038,678,345,78))start();
            return;
        }
        if(screen==2){
            if(back||accept||click(534,395,370,58)){screen=1;soundfx::setMuted(mute||capture);}
            if(key(KEY_G)||pad(GAMEPAD_BUTTON_RIGHT_FACE_UP)||click(534,471,370,58)){screen=0;}
            if(key(KEY_R)||click(534,547,370,58))start();
            return;
        }
        if(back||(!capture&&!IsWindowFocused())){screen=2;soundfx::setMuted(true);return;}
        if(key(KEY_C)||pad(GAMEPAD_BUTTON_RIGHT_FACE_UP))cam=(cam+1)%3;
        if(key(KEY_R)||pad(GAMEPAD_BUTTON_MIDDLE_RIGHT))d.recover();
        if(key(KEY_L)||pad(GAMEPAD_BUTTON_RIGHT_TRIGGER_1))d.limiter=!d.limiter;
        if(key(KEY_M)||pad(GAMEPAD_BUTTON_RIGHT_FACE_LEFT))d.run.cycleTyre();
        if((key(KEY_P)||pad(GAMEPAD_BUTTON_LEFT_TRIGGER_1))&&!d.run.servicing()){
            d.run.requestPit();say(d.run.requested?1:2);
        }
        if(key(KEY_T))say(0);
        shsim::DriverInput in;
        gasTap-=dt;brakeTap-=dt;
        if(key(KEY_W)||key(KEY_UP)){gasTap=.10;brakeTap=0;}
        if(key(KEY_S)||key(KEY_DOWN)){brakeTap=.08;gasTap=0;}
        in.throttle=IsKeyDown(KEY_W)||IsKeyDown(KEY_UP)||gasTap>0;
        in.brake=IsKeyDown(KEY_S)||IsKeyDown(KEY_DOWN)||brakeTap>0;
        in.steer=(IsKeyDown(KEY_D)||IsKeyDown(KEY_RIGHT))-(IsKeyDown(KEY_A)||IsKeyDown(KEY_LEFT));
        if(IsGamepadAvailable(0)){
            const auto axis=[](int n){return double(GetGamepadAxisMovement(0,n));};
            double raw=axis(GAMEPAD_AXIS_LEFT_X);
            if(std::abs(raw)>.10)in.steer=std::copysign(std::pow((std::abs(raw)-.10)/.90,1.35),raw);
            in.throttle=std::max(in.throttle,(axis(GAMEPAD_AXIS_RIGHT_TRIGGER)+1)*.5);
            in.brake=std::max(in.brake,(axis(GAMEPAD_AXIS_LEFT_TRIGGER)+1)*.5);
        }
        auto prev=d.run;
        talk-=dt;cool-=dt;
        d.advance(dt,in);
        if(d.run.stops!=prev.stops)say(4);
        else if(!prev.servicing()&&d.run.servicing())say(8);
        else if(!prev.speeding&&d.run.speeding)say(3);
        else if(prev.bestLap!=d.run.bestLap){
            best[car]=d.run.bestLap;
            if(!capture){std::ofstream out(records);for(auto t:best)out<<t<<' ';}
            say(5);
        }else if(prev.valid&&!d.run.valid&&!d.run.inPit())say(6);
        else if(cool<=0&&talk<=0&&d.car.speed>15&&d.car.wheels[0].brakeLock>.75){
            say(7);cool=15;
        }
    }
    void showroom3D(){
        using namespace hud;
        float sn=std::sin(angle),cs=std::cos(angle);
        Vector3 target{-1.04f*sn,.19f,1.04f*cs};
        Camera3D camera{{target.x+zoom*cs,2.91f,target.z+zoom*sn},target,{0,1,0},27,CAMERA_PERSPECTIVE};
        BeginMode3D(camera);
        rlDisableBackfaceCulling();
        // Turntable rings and a contact shadow, in metres.
        DrawCylinder({0,-.021f,0},3.73f,3.73f,.015f,120,{188,199,207,255});
        DrawCylinder({0,-.014f,0},3.70f,3.70f,.012f,120,{226,233,236,255});
        for(int i=0;i<120;++i){
            float a=i*PI/60.f, r=i%10==0?3.57f:3.64f;
            DrawLine3D({r*std::cos(a),-.001f,r*std::sin(a)},
              {3.69f*std::cos(a),-.001f,3.69f*std::sin(a)},i%10==0?hot:mist);
        }
        garage::drawCar(car,0,0,false);
        rlEnableBackfaceCulling();EndMode3D();
    }
    void garageScreen(){
        using namespace hud;
        sign(56,40,ink);label("PROJECT   SHANGHAI",117,31,34,ink,2.5f);
        num("01   /   GARAGE",1380,37,24,mist,true);
        box(55,92,1328,1,{152,169,178,170});
        zh("上海国际赛车场",53,123,50);
        num("5.451 KM   /   16 TURNS   /   DRY",57,194,21,mist);
        label("CHASSIS    /    SETUP",56,249,18,mist,2);
        for(int i=0;i<3;i++){
            int y=286+i*75;
            bool on=car==i;
            box(54,y,337,64,on?ink:over(54,y,337,64)?WHITE:Color{255,255,255,165});
            box(54,y,6,64,accents[i]);num(TextFormat("0%d",i+1),77,y+15,29,on?WHITE:ink);
            zh(cars[i],137,y+15,23,on?WHITE:ink);
            if(on)box(357,y+28,15,6,accents[i]);
        }
        num("PB",57,546,22,mist);num(timeStr(best[car]).c_str(),113,536,36);
        zh("拖动旋转  /  滚轮缩放",1175,122,18,mist);
        box(0,636,1440,174,ink);
        label("SESSION",56,648,19,dim,2);
        for(int i=0;i<3;i++){
            int x=57+i*218;
            box(x,684,208,70,i==mode?paper:over(x,684,208,70)?Color{58,74,91,255}:Color{32,47,61,255});
            num(TextFormat("%d",i+1),x+15,704,24,i==mode?hot:dim);
            zh(modes[i],x+52,702,24,i==mode?ink:WHITE);
        }
        zh(mode==2?"车位前 110 米 · 已开启限速":mode==1?"从 13 号弯开始 · 行进练习":"从计时线静止发车 · 中性胎",56,770,18,dim);
        box(1038,678,345,78,over(1038,678,345,78)?Color{250,78,50,255}:hot);
        zh("开始驾驶",1067,695,31,WHITE);num("ENTER   >",1353,708,21,WHITE,true);
        num("WASD   /   GAMEPAD      F11   FULL SCREEN",1382,772,16,dim,true);
    }
    void world(){
        const auto& v=d.car;
        float a=float(v.yaw),cs=std::cos(a),sn=std::sin(a);
        auto pos=[&](float ahead,float up){return Vector3{float(v.x)+cs*ahead,up,float(v.y)+sn*ahead};};
        const float rear[]={-7.25f,-.48f,-2.6f}, eye[]={2.78f,1.02f,1.57f},fov[]={52,68,59};
        Camera3D camera{pos(rear[cam],eye[cam]),pos(cam==0?6:18,cam==0?-.25f:.52f),{0,1,0},fov[cam],CAMERA_PERSPECTIVE};
        BeginMode3D(camera);
        scenery::draw(d.track,d.road.s);
        rlPushMatrix();rlTranslatef((float)v.x,0,(float)v.y);rlRotatef(-a*RAD2DEG,0,1,0);
        garage::drawCar(car,(float)v.steering,(float)d.spin,cam==1);
        rlPopMatrix();
        EndMode3D();
    }
    void overlay(){
        using namespace hud;
        const auto &r=d.run; const auto &v=d.car;
        box(30,26,268,96,panel);box(30,26,4,96,hot);
        label(TextFormat("LAP   %02d",r.lap),50,38,23,WHITE);
        zh(r.valid?"有效圈":r.outLap?"出站圈":mode!=0&&r.lap==1?"练习圈":"无效圈",206,38,19,r.valid?ice:ORANGE);
        num(r.lapTime?timeStr(r.lapTime).c_str():"00:00.000",46,63,46,WHITE);
        box(30,126,268,44,panel);num("BEST",47,136,22,dim);num(timeStr(r.bestLap).c_str(),280,134,24,WHITE,true);
        for(int i=0;i<3;i++){
            box(1182,26+43*i,228,40,panel);
            num(TextFormat("S%d",i+1),1201,33+i*43,23,i<r.completedSectors?ice:dim);
            num(timeStr(r.sector[i]).c_str(),1395,33+43*i,23,WHITE,true);
        }
        int next=0;while(next<16&&shsim::Circuit::TurnS[next]<d.road.s)next++;
        double away=shsim::Circuit::TurnS[next%16]-d.road.s+(next==16?5451.:0.);
        box(597,26,246,42,panel);
        num(TextFormat("T%02d    %04.0f m",next%16+1,away),624,33,26,WHITE);
        if(talk>0){
            box(30,175,405,48,panel);label("RADIO",45,187,22,ice);
            zh(calls[call],132,185,21,WHITE);
        }
        box(30,560,214,208,panel);
        map(d,52,581,169,WHITE,ice);
        box(544,638,352,129,panel);
        for(int i=0;i<18;i++){
            bool on=(v.rpm-4000)/8100.*18>i;
            box(558+18*i,652,15,6,on?(i<10?ice:i<15?ORANGE:RED):Color{68,80,92,255});
        }
        num(TextFormat("%d",v.gear),565,661,76,ice);
        num(TextFormat("%03d",(int)std::round(v.speed*3.6)),659,660,78,WHITE);
        num("KM/H",809,699,21,dim);
        box(560,745,154,8,{67,77,91,255});box(560,745,154*d.input.brake,8,RED);
        box(726,745,154,8,{67,77,91,255});box(726,745,154*d.input.throttle,8,ice);
        box(1136,624,274,143,panel);
        zh(tyre[r.compound],1156,636,24,WHITE);
        num(TextFormat("%02.0f C    %02.0f%%",r.temperature,r.wear*100),1390,639,23,WHITE,true);
        zh("下套",1156,681,19,dim);zh(tyre[r.selected],1228,678,23,WHITE);
        zh(r.requested?"已请求进站":"P  请求进站",1156,724,20,r.requested?ice:WHITE);
        num(d.limiter?"L  ON":"L OFF",1390,722,22,d.limiter?ice:dim,true);
        if(r.servicing()||r.inPit()||(r.missedBox&&d.road.s>=shsim::Session::boxS)){
            box(490,87,460,66,panel);
            if(r.servicing())zh(TextFormat("更换轮胎     %.1f s",r.serviceLeft),583,101,30,ice);
            else if(r.inPit()&&d.road.s<=230.){
                if(r.inLimitZone())
                    zh(TextFormat("限速 80     %.0f 米后向左并线",150.-d.road.s),543,102,24,r.speeding?ORANGE:WHITE);
                else zh(TextFormat("向左并线   剩余 %.0f 米   %s",230.-d.road.s,d.limiter?"L 解除限速":""),516,102,23,ice);
            }
            else if(r.missedBox)zh("错过换胎位   P 重新请求",547,102,27,ORANGE);
            else{
                double gap=shsim::Session::boxS-d.road.s;
                zh(r.speeding?"超速":r.inLimitZone()?"限速 80":"减速至 80",505,104,23,r.speeding?RED:ice);
                if(gap>=-4&&gap<=350&&r.requested)
                    zh(TextFormat("停车位  %+.1f m   偏移 %+.1f",gap,d.road.offset-14.),632,105,21,
                       gap<18.&&d.car.speed>15.?ORANGE:WHITE);
                else zh("保持右侧，沿维修区通道行驶",632,104,20,WHITE);
            }
        }else if(r.requested&&d.road.s>=4800&&d.road.s<5200){
            box(490,87,460,66,panel);
            zh(d.road.s<5050?"准备进站    T16 后靠右":"靠右进入维修区   L 开启限速",539,103,24,ice);
        }else if(d.limiter&&d.road.s<480){
            box(570,87,300,60,panel);
            zh("L  解除维修区限速",617,100,25,ice);
        }else if(!d.running){
            box(975,704,149,48,panel);zh("W / RT 起步",993,714,22,WHITE);
        }
        box(0,778,1440,32,panel);
        zh("W S  油门 / 制动      A D  转向      C  视角      R  回正      M  选胎      P  进站      L  限速      T  电台      V  静音      ESC  暂停",39,782,17,WHITE);
        num(mute?"MUTE":TextFormat("%d FPS",GetFPS()),1395,783,17,dim,true);
        if(screen==2){
            box(0,0,1440,810,{3,10,16,182});
            box(490,201,460,440,ink); box(490,201,460,4,hot);
            zh("驾驶暂停",536,241,47,WHITE);
            num("PROJECT SHANGHAI   /   PAUSE",539,317,20,dim);
            const char* names[]={"继续驾驶     ENTER","返回车库     G","重新开始     R"};
            for(int i=0;i<3;i++){
                int y=395+i*76;
                box(534,y,370,58,over(534,y,370,58)?hot:Color{42,57,74,255});
                zh(names[i],554,y+10,25,WHITE);
            }
        }
    }
};

int main(int argc,char** argv){
    using namespace hud;
#ifdef _WIN32
    // This thread has no text fields. Keep IME composition away from driving keys.
    ImmDisableIME(0);
#endif
    Game game;
    game.capture=argc>1&&std::strcmp(argv[1],"--smoke")==0;
    SetConfigFlags(FLAG_MSAA_4X_HINT|FLAG_WINDOW_RESIZABLE|(game.capture?FLAG_WINDOW_HIDDEN:0));
    InitWindow(1440,810,"PROJECT SHANGHAI   /   Engineering Preview");
    if(!IsWindowReady())return 2;
    SetWindowMinSize(960,540);SetExitKey(KEY_NULL);
    rlSetClipPlanes(.065,1800);
    SetTargetFPS(game.capture?0:90);
    cjk=typeface("C:/Windows/Fonts/msyhbd.ttc",true,64);
    bold=typeface("C:/Windows/Fonts/segoeuib.ttf",false,64);
    mono=typeface("C:/Windows/Fonts/consolab.ttf",false,84);
    game.init();
    if(!game.capture){soundfx::start();soundfx::setMuted(true);}
    for(int n=0;!WindowShouldClose()&&!game.exit;n++){
        int w=GetScreenWidth(),h=GetScreenHeight();
        float scale=std::min(w/1440.f,h/810.f);
        if(scale<=0)continue;
        float left=(w-1440*scale)/2,top=(h-810*scale)/2;
        Camera2D ui{{left,top},{0,0},0,scale};
        game.mouse={(GetMouseX()-left)/scale,(GetMouseY()-top)/scale};
        if(game.capture){
            if(n==2)game.start();
            if(n==3)game.cam=1;
            if(n==4){game.mode=2;game.start();}
            if(n==5){game.mode=1;game.start();}
            if(n==6)game.screen=2;
            if(n==7){game.mode=2;game.start();game.d.place(170,14);game.d.running=true;}
            if(n>7)break;
        }
        game.update(game.capture?1.f/60:std::min(GetFrameTime(),.124f));
        const auto& v=game.d.car;
        soundfx::update(v.rpm,v.speed,game.d.input.throttle,v.slip,v.gear);
        BeginDrawing();
        ClearBackground(paper);
        if(game.screen==0){
            DrawRectangleGradientV(0,0,w,h,{235,241,243,255},{190,203,213,255});
            game.showroom3D();BeginMode2D(ui);game.garageScreen();EndMode2D();
        }else{
            DrawRectangleGradientV(0,0,w,h/2,{88,162,220,255},{234,237,226,255});
            game.world();BeginMode2D(ui);game.overlay();EndMode2D();
        }
        if(game.capture&&n){
            Image frame=LoadImageFromScreen();
            ExportImage(frame,TextFormat("smoke-%d.png",n));UnloadImage(frame);
        }
        EndDrawing();
    }
    soundfx::stop();scenery::shutdown();
    UnloadFont(cjk);UnloadFont(bold);UnloadFont(mono); CloseWindow();return 0;
}
