#ifndef AUDIOMASTER_H
#define AUDIOMASTER_H

#include "../../common_src/messages.h"
#include <QMediaPlayer>
#include <QAudioOutput>
#include "../common_src/paths.h"

const std::string PATH = DATA_DIR + "/menu/audio/";

class AudioMaster {
    private:
        QMediaPlayer music_player;
        QAudioOutput output;

    public:
        AudioMaster();

        void play_music();

        ~AudioMaster();
};

#endif