#include "Campaign.h"
#include <cstdlib>
#include <iostream>

void check(bool condition,const char *message) {
    if (!condition) {std::cerr<<message<<'\n'; std::exit(1);}
}
int main() {
    Campaign run;
    run.start(false);
    for (int chapter=0;chapter<4;++chapter) {
        check(run.screen==Screen::StoryCard && run.chapter==chapter,"Missing story card");
        run.advance();
        check(run.screen==Screen::Playing,"Chapter did not start");
        if(chapter==3){run.tick(.01,100,99,2740);check(run.playing(),"Gate opened early");
            run.tick(.01,100,100,2740);check(run.screen==Screen::StageClear,"Siege reward");run.advance();break;}
        const int quota=run.stage().quota;
        for (int bank=0;bank<quota;++bank) {
            check(run.intensity(bank)==(100*bank>=75*quota?2:100*bank>=35*quota?1:0),"Phase threshold");
            run.tick(.01,100,bank,1200);
            check(run.playing(),"Early exit");
        }
        run.tick(.01,100,quota,1040);
        if (chapter==0) {
            check(run.playing(),"Must board boat"); run.tick(.01,100,quota,2240);
        }
        if (chapter==1) {
            check(run.playing(),"Ore quota must wait for takeoff");
            run.finishFlight();
        }
        if (chapter==2) {
            run.tick(94,100,0,2300); check(run.playing(),"Pass opened early");
            run.tick(1,100,0,1200); check(run.playing() && run.storm==0,"Storm must clear before exit");
            run.tick(.01,100,0,Pass::exit);check(run.screen==Screen::StageClear,"Pass reward");run.advance();continue;
        }
        check(run.screen==Screen::StageClear,"Expected stage clear"); run.advance();
    }
    check(run.screen==Screen::Victory,"Missing victory");
    run.start(true);
    for (int n=1;n<=4;++n) {
        run.tick(45,100,100,1200);
        check(run.chapter==n%3 && run.screen==Screen::Endless,"Endless season rollover");
    }
    run.tick(.01,0,100,1200); check(run.screen==Screen::GameOver,"Missing defeat");
    run.start(false); run.advance(); run.tick(.01,0,12,1200);
    check(run.screen==Screen::GameOver,"Defeat takes precedence over exit");
}
