#include "Campaign.h"
#include <cmath>
#include "Harvest.h"

int Campaign::intensity(int deposits) const {
    if (!endless && chapter==2) return storm<30?2:storm<65?1:0;
    double fraction=endless?std::fmod(time,45.)/45.:double(deposits)/stage().quota;
    return fraction>=.75?2:fraction>=.35?1:0;
}
void Campaign::start(bool loop) {
    *this=Campaign{}; endless=loop; screen=loop?Screen::Endless:Screen::StoryCard;
}
void Campaign::advance() {
    if (screen==Screen::StoryCard) screen=Screen::Playing;
    else if (screen==Screen::StageClear) {
        if(chapter==3){screen=Screen::Victory;return;}
        ++chapter; storm=Pass::duration; screen=Screen::StoryCard;
    }
}
void Campaign::finishFlight() {
    if (screen==Screen::Playing && chapter==1) screen=Screen::StageClear;
}
void Campaign::tick(double dt,int hp,int deposits,double x) {
    if (!playing()) return;
    time+=dt;
    if (hp<=0) {screen=Screen::GameOver; return;}
    if (endless) {chapter=int(time/45)%3; return;}
    if (chapter==2) {
        storm=std::max(0.,storm-dt);
        if (storm==0 && x>=Pass::exit) screen=Screen::StageClear;
        return;
    }
    if (chapter==3 && deposits>=100 && x>=2740) screen=Screen::StageClear;
    if (chapter==0 && deposits>=stage().quota && x>=Harvest::boarding)
        screen=Screen::StageClear;
}
