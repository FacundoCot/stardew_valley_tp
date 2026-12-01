#include "audiomaster.h"

AudioMaster::AudioMaster() {
    music_player.setAudioOutput(&output);
    QString path = QString::fromStdString(PATH + "main_loop.ogg");
    music_player.setSource(QUrl::fromLocalFile(path));
    output.setVolume(0.1f);
    music_player.setLoops(QMediaPlayer::Infinite);
}

void AudioMaster::play_music(){
    music_player.play();
}


AudioMaster::~AudioMaster() {
    music_player.stop();
    music_player.setAudioOutput(nullptr);
}

