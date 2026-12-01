#ifndef AUDIOMASTER_H
#define AUDIOMASTER_H

#include "../../common_src/messages.h"
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QSoundEffect>
#include "../common_src/paths.h"

enum SoundEffectId {
    SOUND_ARROW_FRONT,
    SOUND_ARROW_BACK,
    SOUND_CLICKED,
    SOUND_ERROR,
    SOUND_INFO,
    SOUND_INTO_GAME,
    SOUND_COUNT
};

const std::string PATH = DATA_DIR + "/menu/audio/";

class AudioMaster {
    private:
        QMediaPlayer music_player;
        QAudioOutput output;
        std::vector<QSoundEffect*> sound_effects;

        void set_sound_effects();

        void set_effect(SoundEffectId id, const std::string& path);
    public:
        AudioMaster();

        void play_music();
        void play_effect(SoundEffectId effect);

        virtual ~AudioMaster();
};

#endif