#pragma once
#include <QImage>
#include <QJsonObject>
#include <QDir>
#include <QVector>
#include <QMap>

struct Assets {
    using Grid = QVector<QVector<QImage>>;
    Assets();
    QDir rootDir;
    QJsonObject audio;
    QMap<QString,QImage> layers;
    Grid composite(const QStringList &outfit) const;
    void equip(const QStringList &outfit);
    QMap<QString, Grid> sheets;
    QVector<QImage> skies[3], clouds, potions, stormClouds, sawmill, birds, furnace, torch;
    QImage cargo[3], grass, bundle, pine, bench, balloon, angel, largeTent, sun;
    QVector<QVector<int>> feet;
    QVector<QImage> riverTrees, siegeTrees, cooking;
    QImage siegeGround, masonry, cottage, flowering, bonsai, wrench, barrel, crate, siegeTent;
    QImage winterTent, axe, tent, boat, hud, red, blue, yellow;
    QImage willow, birch, rocks, shrub, garden, passGround, largePine, snowRocks, fallenLog, firewood, forgeGround, timber, pickaxe, veins[4];
    int idle, run, jump;
};
