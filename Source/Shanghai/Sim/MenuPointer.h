#pragma once
#include <algorithm>
#include <array>

namespace shsim {
// Pixel coordinates in the same centred safe area used by the UE Canvas.
// State lives on the owning player, never globally on the viewport.
struct MenuPointer {
    enum Page { Hidden, Intro, Garage, Modes, Paused, Options, Strategy, Results, Confirm, Radio, LivePit, Photo, Playback };
    enum Action {
        None, Skip, DriveNow, ModesToggle, Return, Setup, Replay, Clay, Inspect, Quit, Prev, Next, Rotate, OrbitL, OrbitR,
        Submit, Discard, Defaults, Basic, Assist, Handling, SessionSetup, Hardware, Request, Limit, Continue, Yes, No, Answer, ReplayRace, ToGarage, Restart, PlayPause, Slow, Scrub,
        Car0=40, Mode0=50, Pause0=60, Tyre0=70, Row0=80, Less0=100, More0=120, Level0=140
    };
    struct Rect {
        float x=0,y=0,w=0,h=0;
        bool contains(float px,float py) const {return px>=x && py>=y && px<x+w && py<y+h;}
    };
    struct Point {
        float x=-1,y=-1;
        static Point logical(float px,float py,int width,int height){
            if(width<=0 || height<=0 || px<0 || py<0 || px>=width || py>=height)return {};
            const float scale=(std::min)(width/1280.f,height/720.f);
            return {640+(px-width*.5f)/scale,360+(py-height*.5f)/scale};
        }
    };
    static constexpr int basicCount=9,extraCount=7,tabCount=5;
    static constexpr int pauseCount=6;
    static constexpr int optionCount=basicCount+extraCount*(tabCount-1);
    // General, race, driving, session and hardware. Keep this order in the snapshot and the field
    // bindings. Centre camera offsets use position 2 (zero degrees / cm).
    static constexpr std::array<int,optionCount> defaults{
        1,0,1,94,1,1,10,9,10,   1,1,1,2,0,0,0,   1,0,0,1,2,2,1,   0,1,0,0,1,0,0,   0,0,1,1,4,0,0};
    static constexpr std::array<int,optionCount> upper{
        2,2,2,108,1,1,10,10,10, 4,2,1,5,5,4,1,   2,2,2,2,4,4,1,   1,1,1,3,1,2,4,   2,4,3,6,6,3,3};
    std::array<int,optionCount> backup{};
    std::array<int,tabCount> remembered{};
    int tab=0;
    bool pit=false,focused=true;
    int cursor=-1,question=None;
    int hover=None,pressed=None,event=None;
    Page page=Hidden;
    Rect region{};
    Point last{},probe{};
    bool review=false;
    static float rowY(int row,bool extraPage){
        return extraPage?176.f+row*60.f:176.f+row*48.8f+(row>=1?10.f:0.f)+(row>=6?10.f:0.f);
    }
    static Rect pauseRow(int i){return {46,240+63.f*i,373,62};}
    static Rect tyreRow(int i){return {52,279+42.f*i,266,42};}
    static Rect modeRow(int i){return {46,213+64.f*i,374,64};}
    static Rect carRow(int i){return {98+172.f*i,560,172,102};}
    static Rect tabRect(int index){return {46.f+104.f*index,100,97,54};}
    int rowCount() const {return tab?extraCount:basicCount;}
    int optionIndex(int row) const {return row+(tab?basicCount+extraCount*(tab-1):0);}
    void startTabs(){remembered={};tab=0;clear();}
    int showTab(int index,int row){
        remembered[tab]=std::clamp(row,0,rowCount()-1);
        tab=(index%tabCount+tabCount)%tabCount;
        clear(); // cancel a press made before the page changed
        return remembered[tab];
    }
    int adjusted(int row,int value,int delta,bool cycle) const {
        const int index=optionIndex(row);
        if(cycle && (tab || row<3 || row==4 || row==5))return (value+1)%(upper[index]+1);
        if(!delta)return value;
        if(upper[index]==1)return 1-value;
        return std::clamp(value+delta*(index==3?2:1),index==3?78:0,upper[index]);
    }
    static Rect back(){return {890,524,300,55};}
    static Rect accept(){return {651,395,180,49};}
    static Rect cancel(){return {449,395,180,49};}
    // The topmost page owns every hit. No click-through after a transition.
    int hit(Page view,Point p,Rect& bounds) const {
        int target=None; bounds={};
        auto test=[&](int action,Rect area){
            if(!target && area.contains(p.x,p.y)){target=action;bounds=area;}
        };
        switch(view){
        case Garage:
            for(int i=0;i<3;++i)test(Car0+i,carRow(i));
            test(Prev,{29,560,69,102});test(Next,{614,560,70,102});
            test(DriveNow,{903,574,325,73});
            test(ModesToggle,{38,421,279,128});
            test(ModesToggle,{170,666,142,51});
            test(Setup,{312,666,127,51});test(Clay,{439,666,124,51});
            test(Inspect,{749,666,246,51});test(Replay,{995,666,139,51});test(Quit,{1134,666,115,51});
            test(OrbitL,{1057,108,90,37});test(OrbitR,{1147,108,91,37});
            test(Rotate,{320,81,960,478});
            break;
        case Modes:
            for(int i=0;i<6;++i)test(Mode0+i,modeRow(i));
            test(Return,{946,665,143,53});test(DriveNow,{1090,665,173,53});break;
        case Paused:
            for(int i=0;i<pauseCount;++i)test(Pause0+i,pauseRow(i));
            test(Return,{255,665,160,53});test(Pause0+4,{1005,665,240,53});break;
        case Playback:
            test(Scrub,{98,586,1084,34});test(PlayPause,{102,624,226,52});test(Slow,{350,624,178,52});
            test(Next,{544,624,296,52});test(Return,{955,624,228,52});break;
        case Results:
            test(Pause0+5,{567,473,165,56});
            test(ReplayRace,{397,473,165,56});test(ToGarage,{740,473,148,56});break;
        case Strategy:
            test(Continue,back());
            [[fallthrough]];
        case LivePit:
            for(int i=0;i<5;++i)test(Tyre0+i,tyreRow(i));
            test(Request,{40,501,290,49});test(Limit,{51,606,268,73});break;
        case Options:
            for(int i=0;i<tabCount;++i)test(Basic+i,tabRect(i));
            test(Defaults,{249,665,150,53});test(Discard,{878,665,170,53});test(Submit,{1054,665,200,53});
            for(int i=0;i<rowCount();++i){
                const auto y=rowY(i,tab!=0);
                if(!tab && i>=6)test(Level0+i,{259,y,144,48});
                test(Less0+i,{403,y,44,48});test(More0+i,{507,y,51,48});
                test(Row0+i,{46,y,512,48});
            }
            break;
        case Confirm:test(Yes,accept());test(No,cancel());break;
        case Intro:test(Skip,{0,0,1280,720});break;
        case Radio:test(Answer,{520,48,240,170});break;
        default:break;
        }
        return target;
    }
    void clear(){hover=pressed=event=None;region={};page=Hidden;last={};}
    int update(Page view,Point p,bool down,bool up,bool held) {
        if(page!=view){clear();page=view;}
        hover=hit(page,p,region);
        if(down)pressed=hover;
        const int released=up && pressed==hover?pressed:None;
        if(up || (!down && !held))pressed=None;
        last=p;
        return released;
    }
};
} // namespace shsim
