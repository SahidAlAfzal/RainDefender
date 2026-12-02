#pragma once
#include <QJsonObject>
#include <QStringList>
#include <array>

// CMake can bake the deployment URL into the app. Settings may override it.
#ifndef RAIN_DEFAULT_SERVER_URL
#define RAIN_DEFAULT_SERVER_URL "http://localhost:8000"
#endif
inline constexpr char kDefaultServerUrl[] = RAIN_DEFAULT_SERVER_URL;

struct ChapterRecord {int stars=0,score=0; double seconds=0;};
struct Reward {int stars=0,timeBonus=0,hpBonus=0,dodges=0,coins=0;
    int score() const {return timeBonus+hpBonus+dodges;}
};
struct Profile {
    QString name="Traveler",url=QString::fromLatin1(kDefaultServerUrl);
    bool audio=true,unlockAll=true;
    int coins=0,endlessBest=0,legacyChapter=0;
    int difficulty=1;
    QString difficultyName() const{return QStringList{"Easy","Medium","Hard"}.at(difficulty);}
    QString equippedHat="None", equippedCompanion="None";
    QStringList owned, outfit;
    std::array<ChapterRecord,4> records{};
    Profile();
    static const QList<QStringList> &catalog();
    static int price(int category,int index);
    bool owns(int category,int index) const;
    bool buy(int category,int index);
    int stars() const;
    int points() const;
    bool unlocked(int chapter) const;
    Reward clear(int chapter,double seconds,int hp,int maxHp,int dodged);
    static QString path();
    bool save() const;
    void load();
};
