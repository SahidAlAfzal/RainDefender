#pragma once
#include <array>
#include "PassTerrain.h"
#include <algorithm>

enum class Screen { Menu, ChapterSelect, StoryCard, Playing, StageClear, Victory, GameOver, Endless, Wardrobe, Settings, Community };
struct Chapter {
    const char *title, *item, *destination;
    int quota;
    std::array<const char*,3> story;
};
inline constexpr Chapter chapters[] = {
    {"The Black Harvest","Wheat","Boat",12,{"Black rain has found the last field.","Save twelve sheaves for the crossing.","When the boat shines, climb aboard."}},
    {"The Flooded Forge","Ore","Workbench",12,{"Floodwater climbs the forge steps.","Mine twelve ores beyond the flooded crossing.","Forge them at camp and board the balloon."}},
    {"The Frozen Pass","Firewood","Fortress",0,{"The mountain gale forced your hot air balloon down on the frozen ridge just below the Sanctuary Fortress.","Keep the camp bonfire stoked with firewood from the hills and protect your body warmth until the blizzard breaks.","Once the snowfall stops, follow the eastern pass toward the Fortress gates."}},
    {"The Tufaani Siege","Wrench","Drawbridge",100,{"A violent black cyclone engulfs the Sanctuary Fortress, and the flooded moat cuts off the high gates.","Through the storm, the watchtower archers mistake you for a raider. Use your Battle Shield from camp to endure arrows, rain, and lightning.","Salvage wrenches at camp and lower the rusted drawbridge to enter the Fortress and escape the catastrophe."}}
};
struct Campaign {
    Screen screen=Screen::Menu;
    bool endless=false;
    int chapter=0, banked=0, dodged=0;
    double time=0, storm=Pass::duration;
    bool playing() const {return screen==Screen::Playing || screen==Screen::Endless;}
    const Chapter &stage() const {
        static constexpr Chapter winterEndless{"Winter","Relic","Angel statue",18,{}};
        return endless && chapter==2?winterEndless:chapters[chapter];
    }
    int intensity(int deposits) const;
    void start(bool loop);
    void advance();
    void finishFlight();
    void tick(double dt,int hp,int deposits,double x);
};
