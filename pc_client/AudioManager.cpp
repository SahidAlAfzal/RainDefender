#include "AudioManager.h"
#include <algorithm>

void AudioManager::load(const QDir &root,const QJsonObject &manifest){
    auto paths=[&](QString group,auto add){
        auto entries=manifest[group].toObject();
        for(auto it=entries.begin();it!=entries.end();++it){
            auto path=root.filePath(it.value().toString());
            if(QFileInfo(path).isFile())add(it.key(),QUrl::fromLocalFile(path));
        }
    };
    paths("music",[&](QString id,QUrl url){tracks.insert(id,url);});
    paths("sfx",[&](QString id,QUrl url){
        for(int i=0;i<4;++i){
            auto *voice=new QSoundEffect(this);voice->setVolume(.65);voice->setSource(url);
            pools[id].append(voice);
        }
    });
    output.setVolume(0);music.setAudioOutput(&output);music.setLoops(QMediaPlayer::Infinite);
    connect(&fade,&QTimer::timeout,this,[this]{
        if(current!=target){
            output.setVolume(std::max(0.f,output.volume()-.045f));
            if(output.volume()>0)return;
            music.stop();current=target;
            if(tracks.contains(current)){music.setSource(tracks[current]);music.play();}
        }
        if(current.isEmpty()){fade.stop();return;}
        output.setVolume(std::min(.35f,output.volume()+.045f));
        if(output.volume()>=.349f)fade.stop();
    });
}
void AudioManager::select(QString track,bool on){
    if(enabled && !on)for(const auto &pool:pools)for(auto *voice:pool)voice->stop();
    enabled=on;if(!on)track.clear();
    if(target==track)return;
    target=track;fade.start(20);
}
void AudioManager::play(const QString &id){
    if(!enabled)return;
    for(auto *voice:pools.value(id))if(voice->isLoaded()&&!voice->isPlaying()){voice->play();return;}
}
