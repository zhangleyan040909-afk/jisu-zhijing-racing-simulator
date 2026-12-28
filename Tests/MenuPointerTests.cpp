#include "MenuPointer.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>

using UI=shsim::MenuPointer;
int main(){
    UI state;
    constexpr int sizes[][2]={{1280,720},{1920,1080},{3840,2160},{2560,1080},{1024,768},{1536,864},{1600,900}};
    for(auto& size:sizes){
        const float k=(std::min)(size[0]/1280.f,size[1]/720.f);
        auto aim=[&](float x,float y){
            const auto p=UI::Point::logical((x-640)*k+.5f*size[0],(y-360)*k+.5f*size[1],size[0],size[1]);
            assert(std::abs(x-p.x)<.001 && std::abs(y-p.y)<.001);
            return p;
        };
        auto click=[&](UI::Page page,float x,float y,int expected){
            assert(state.update(page,aim(x,y),true,false,true)==UI::None);
            assert(state.pressed==expected);
            assert(state.update(page,aim(x,y),false,true,false)==expected);
            assert(state.pressed==UI::None);
            assert(state.update(page,aim(x,y),false,true,false)==UI::None);
        };
        click(UI::Garage,721,602,UI::None);
        click(UI::Garage,743,406,UI::Rotate);
        click(UI::Garage,1151,616,UI::DriveNow);
        click(UI::Garage,84,485,UI::ModesToggle);
        click(UI::Garage,360,690,UI::Setup);
        click(UI::Garage,1170,681,UI::Quit);
        for(int i=0;i<3;++i)click(UI::Garage,168+172.f*i,605,UI::Car0+i);
        for(int i=0;i<6;++i)click(UI::Modes,122,243+64.f*i,UI::Mode0+i);
        for(int i=0;i<5;++i){
            click(UI::Paused,124,266+63.f*i,UI::Pause0+i);
            click(UI::Strategy,92,294+42.f*i,UI::Tyre0+i);
            click(UI::LivePit,92,294+42.f*i,UI::Tyre0+i);
        }
        click(UI::Strategy,63,528,UI::Request);
        click(UI::Strategy,148,639,UI::Limit);
        click(UI::Strategy,999,551,UI::Continue);
        click(UI::Results,427,501,UI::ReplayRace);
        click(UI::Results,815,501,UI::ToGarage);
        click(UI::Confirm,495,408,UI::No);
        click(UI::Confirm,745,408,UI::Yes);
        click(UI::Options,148,126,UI::Basic);
        click(UI::Options,390,126,UI::Assist);
        click(UI::Options,895,688,UI::Discard);
        click(UI::Options,1150,690,UI::Submit);
        for(bool extra:{false,true}){
            state.extra=extra;
            for(int i=0;i<(extra?UI::extraCount:9);++i){
                const float y=UI::rowY(i,extra)+24;
                click(UI::Options,416,y,UI::Less0+i);
                click(UI::Options,116,y,UI::Row0+i);
                click(UI::Options,528,y,UI::More0+i);
                if(!extra && i>=6)click(UI::Options,322,y,UI::Level0+i);
            }
        }
        state.update(UI::Intro,aim(1070,615),true,false,true);
        assert(state.update(UI::Garage,aim(1070,615),false,true,false)==UI::None);
        state.update(UI::Garage,aim(1070,615),true,false,true);
        assert(state.update(UI::Garage,aim(841,525),false,true,false)==UI::None);
        state.update(UI::Garage,aim(1070,615),true,false,true);
        state.clear();
        assert(state.update(UI::Garage,aim(1070,615),false,true,false)==UI::None);
        assert(state.update(UI::Garage,aim(1112,606),true,true,false)==UI::DriveNow);
    }
    UI::Rect rect;
    assert(state.hit(UI::Garage,UI::Point::logical(0,864,2560,1080),rect)==UI::None);
    assert(state.hit(UI::Garage,UI::Point::logical(-1,-1,0,0),rect)==UI::None);
    puts("PASS menu pointer: seven viewport sizes, modes, settings, held clicks, confirmation, strategy and results");
}
