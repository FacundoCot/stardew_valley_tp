#include "audio_manager.h"
#include <iostream>

#include "../../common_src/custom_error.h"
#include "../../common_src/paths.h"


AudioManager::AudioManager() : mixer(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, MIX_DEFAULT_CHANNELS, 4096) {

    Mix_AllocateChannels(32);
    load_everything();
}


void AudioManager::load_sfx(const std::string& id, const std::string& path) {
    try {
        sfx.emplace(id, SDL2pp::Chunk(path));

    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
    }
}

void AudioManager::load_music(const std::string& id, const std::string& path) {
    try {
        music.emplace(id, SDL2pp::Music(path));
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
    }
}

void AudioManager::load_everything() {
    load_music("farm", DATA_DIR + "/audio/07. Spring (Wild Horseradish Jam).mp3");
    load_music("house", DATA_DIR + "/audio/07. Spring (Wild Horseradish Jam).mp3");
    load_music("village", DATA_DIR + "/audio/22. Fall (Raven's Descent).mp3");
    load_music("community_center", DATA_DIR + "/audio/31. A Golden Star Is Born.mp3");
    load_music("cave_level", DATA_DIR + "/audio/65. Mines (Danger!).mp3");
    load_music("end_screen", DATA_DIR + "/audio/39. A Stillness In The Rain (Abigail's Melody).mp3");

    load_sfx("portal", DATA_DIR + "/audio/portal.wav");
    load_sfx("step", DATA_DIR + "/audio/snowyStep.wav");
    load_sfx("buy-sell", DATA_DIR + "/audio/buy-sell.wav");
    load_sfx("death", DATA_DIR + "/audio/death.wav");
    load_sfx("place_element", DATA_DIR + "/audio/placeElement.wav");
    load_sfx("open_chest", DATA_DIR + "/audio/openChest.wav");
    load_sfx("plant", DATA_DIR + "/audio/seeds.wav");
    load_sfx("complete_bundle", DATA_DIR + "/audio/achievement.wav");
    load_sfx("open_chat", DATA_DIR + "/audio/open_chat.wav");
    load_sfx("water_plants", DATA_DIR + "/audio/water_plants.wav");
    load_sfx("change_slot", DATA_DIR + "/audio/change_slot.wav");
    load_sfx("pick_egg_milk", DATA_DIR + "/audio/pick_egg_milk.wav");
}

void AudioManager::play_sfx(const std::string& id) {
    auto sfx_to_play = sfx.find(id);
    if (sfx_to_play == sfx.end()) {
        throw AssetNotFound("error at AudioManager, cannot find sfx with id: " + id);
    }
    mixer.PlayChannel(-1, sfx_to_play->second, 0);
}

void AudioManager::play_music(ZoneId::Kind& id, int fade_ms) {
    auto it = audio_zone.find(id);
    if (it == audio_zone.end()) {
        return;
    }

    std::string music_name = it->second;

    if (current_music == music_name) {return;}

    auto music_to_play = music.find(music_name);

    if (music_to_play == music.end()) {
        throw AssetNotFound("error at AudioManager, cannot find music with id: " + music_name);
    }

    current_music = music_name;
    if (fade_ms > 0) {
        mixer.FadeInMusic(music_to_play->second, -1);
    } else {
        mixer.PlayMusic(music_to_play->second, -1);
    }
}

void AudioManager::play_end_screen_music(int fade_ms) {
    std::string music_name = "end_screen";

    if(current_music == music_name) {return;}

    auto music_to_play = music.find(music_name);
    if (music_to_play == music.end()) {
        throw AssetNotFound("error at AudioManager, cannot find music with name: " + music_name);
    }
    current_music = music_name;
    if (fade_ms > 0) {
        mixer.FadeInMusic(music_to_play->second, -1);
    } else {
        mixer.PlayMusic(music_to_play->second, -1);
    }
}

void AudioManager::stop_music() {
    mixer.HaltMusic();
    current_music.clear();
}

void AudioManager::set_volume_music(int& volume) {
    mixer.SetMusicVolume(volume);
}

void AudioManager::set_volume_sfx(int& volume) {
    mixer.SetVolume(-1, volume);
}

int AudioManager::get_music_volume() const {
    return mixer.GetMusicVolume();
}

int AudioManager::get_sfx_volume() {
    return mixer.SetVolume(-1, -1);
}

void AudioManager::modify_music_volume(const int& delta) {
    int current = get_music_volume();
    int next = std::clamp(current + delta, 0, MIX_MAX_VOLUME);
    mixer.SetMusicVolume(next);
}

void AudioManager::modify_sfx_volume(const int& delta) {
    int current = get_sfx_volume();
    int next = std::clamp(current + delta, 0, MIX_MAX_VOLUME);
    mixer.SetVolume(-1, next);
}
