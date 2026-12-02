#pragma once
#include <QAudioOutput>
#include <QMediaPlayer>
#include <QSoundEffect>
#include <QJsonObject>
#include <QDir>
#include <QTimer>
#include <QMap>

class AudioManager : public QObject {
public:
    void load(const QDir &root,const QJsonObject &manifest);
    void select(QString track,bool enabled);
    void play(const QString &id);
private:
    QMap<QString,QUrl> tracks;
    QMap<QString,QList<QSoundEffect*>> pools;
    QAudioOutput output;
    QMediaPlayer music;
    QTimer fade;
    QString target,current;
    bool enabled=true;
};
