#pragma once
#include "HudRenderer.h"
#include "ForgeStage.h"
#include "FrozenPass.h"
#include "SiegeStage.h"
#include <QWidget>
#include <QElapsedTimer>
#include <QTimer>
#include <QSet>
#include "Profile.h"
#include "NetworkService.h"
#include <QLineEdit>
#include <QPlainTextEdit>
#include <functional>
#include "AudioManager.h"
class GameWidget : public QWidget {
public:
    GameWidget();
protected:
    void paintEvent(QPaintEvent *) override;
    void keyPressEvent(QKeyEvent *) override;
    void keyReleaseEvent(QKeyEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void focusOutEvent(QFocusEvent *) override;
private:
    int dialogue=-1;
    double reveal=0, travel=-1, petX=0, effectStart=-10;
    QString effect;
    void advanceIntro(bool skip);
    void paintIntro(QPainter &p) const;
    void paintPet(QPainter &p,QString id,double x,double y,bool moving,int facing) const;
    void drawTravel(QPainter &p) const;
    void nextCard();
    Assets assets;
    Player player;
    RainSystem rain;
    ItemSystem items;
    HudRenderer hud;
    QSet<int> held;
    QTimer timer;
    QElapsedTimer clock;
    double elapsed=0;
    qint64 lastTick=0, nextFrame=0;
    Campaign campaign;
    Profile profile;
    Assets::Grid previewGrid;
    NetworkService network;
    Reward reward;
    int endlessScore=0,endlessCoins=0,stageDodges=0;
    double stageStart=0;
    struct Button {QRect rect;QString label;std::function<void()> action;bool enabled;double glow=0;};
    QVector<Button> buttons;
    int focusButton=0,pressedButton=-1,category=0,choice=0;
    bool runningPreview=false,chatTab=false,confirmReset=false;
    QString notice;
    QLineEdit *nameField=nullptr,*urlField=nullptr,*chatField=nullptr;
    QPlainTextEdit *feed=nullptr;
    int rankPage=0;
    QVector<RankEntry> ranks;
    void setupMenu();
    void rebuildMenu();
    void layoutFields();
    void configureNetwork();
    void saveProfile();
    void home();
    void launch(int chapter);
    void activate(int index);
    int buttonAt(QPointF pos) const;
    void mouseMoveEvent(QMouseEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    bool menuKey(int key);
    double warm=0, flash=0, popupTime=0, screenTime=0, popupX=0;
    bool hauling() const {return campaign.chapter==0 && !campaign.endless;}
    bool forgeChapter() const {return campaign.chapter==1 && !campaign.endless;}
    AudioManager audio;
    double workAt=0;
    SiegeStage siege;
    bool siegeUse=false,mouseShield=false;
    bool siegeChapter() const {return campaign.chapter==3 && !campaign.endless;}
    FrozenPass pass;
    bool passUse=false;
    bool passChapter() const {return campaign.chapter==2 && !campaign.endless;}
    ForgeStage forge;
    bool forgeUse=false;
    bool loading=false;
    double loadTime=0,camera=0;
    QString popup;
    void resetStage();
    void simulate(double dt);
    void drawScreen(QPainter &p) const;
    int direction() const;
    void frame();
    void arena(QPainter &p) const;
};
