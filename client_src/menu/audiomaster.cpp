#include "audiomaster.h"

AudioMaster::AudioMaster() : sound_effects(SOUND_COUNT, nullptr) {
    music_player.setAudioOutput(&output);
    QString path = QString::fromStdString(PATH + "main_loop.ogg");
    music_player.setSource(QUrl::fromLocalFile(path));
    output.setVolume(0.1f);
    music_player.setLoops(QMediaPlayer::Infinite);
    set_sound_effects();
}

void AudioMaster::set_sound_effects(){
    set_effect(SOUND_ARROW_FRONT, PATH + "arrow_front.wav");
    set_effect(SOUND_ARROW_BACK, PATH + "arrow_back.wav");
    set_effect(SOUND_CLICKED, PATH + "clicked.wav");
    set_effect(SOUND_ERROR, PATH + "error.wav");
    set_effect(SOUND_INFO, PATH + "info.wav");
    set_effect(SOUND_INTO_GAME, PATH + "into_game.wav");
}

void AudioMaster::set_effect(SoundEffectId index, const std::string& path){
    QSoundEffect* effect = new QSoundEffect();
    effect->setSource(QUrl::fromLocalFile(QString::fromStdString(path)));
    effect->setVolume(0.3f);
    sound_effects.at(static_cast<size_t>(index)) = effect;
}

void AudioMaster::play_effect(SoundEffectId effect_id){
    QSoundEffect* effect = sound_effects.at(static_cast<size_t>(effect_id));
    if(effect != nullptr) {
        if (effect->isPlaying()) {
            effect->stop();
        }
        effect->play();
    }
}

void AudioMaster::play_music(){
    music_player.play();
}

AudioMaster::~AudioMaster() {
    for(QSoundEffect*& effect : sound_effects){
        delete effect;
    }
}