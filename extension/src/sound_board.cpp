#include "sound_board.h"
#include "game_state.h"
#include "log_display.h"
#include "room_manager.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/audio_stream.hpp>
#include <godot_cpp/classes/audio_stream_wav.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void SoundBoard::_bind_methods() {
    ClassDB::bind_method(D_METHOD("play", "sound_name"), &SoundBoard::play);
    ClassDB::bind_method(D_METHOD("_start"), &SoundBoard::_start);
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &SoundBoard::_on_timeline_changed);
    ClassDB::bind_method(D_METHOD("_on_shift_refused"), &SoundBoard::_on_shift_refused);
    ClassDB::bind_method(D_METHOD("_on_log_opened"), &SoundBoard::_on_log_opened);
    ClassDB::bind_method(D_METHOD("_on_flag_set", "flag"), &SoundBoard::_on_flag_set);
    ClassDB::bind_method(D_METHOD("_on_value_changed", "key"), &SoundBoard::_on_value_changed);
    ClassDB::bind_method(D_METHOD("_on_room_changed", "room_name"), &SoundBoard::_on_room_changed);

    ClassDB::bind_method(D_METHOD("set_sound_dir", "dir"), &SoundBoard::set_sound_dir);
    ClassDB::bind_method(D_METHOD("get_sound_dir"), &SoundBoard::get_sound_dir);
    ClassDB::bind_method(D_METHOD("set_effects_db", "db"), &SoundBoard::set_effects_db);
    ClassDB::bind_method(D_METHOD("get_effects_db"), &SoundBoard::get_effects_db);
    ClassDB::bind_method(D_METHOD("set_ambience_db", "db"), &SoundBoard::set_ambience_db);
    ClassDB::bind_method(D_METHOD("get_ambience_db"), &SoundBoard::get_ambience_db);

    ADD_PROPERTY(PropertyInfo(Variant::STRING, "sound_dir", PROPERTY_HINT_DIR), "set_sound_dir", "get_sound_dir");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "effects_db"), "set_effects_db", "get_effects_db");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "ambience_db"), "set_ambience_db", "get_ambience_db");
}

AudioStreamPlayer *SoundBoard::_add_player(const String &sound_name, float volume_db) {
    const String path = sound_dir + String("/") + sound_name + String(".wav");
    // Normal case: the editor has imported the file and it loads as a resource.
    // If it has not been imported yet, read the .wav directly instead, so the
    // sound still plays the first time the project is run.
    Ref<AudioStream> stream;
    ResourceLoader *loader = ResourceLoader::get_singleton();
    if (loader->exists(path)) {
        stream = loader->load(path);
    } else if (FileAccess::file_exists(path)) {
        stream = AudioStreamWAV::load_from_file(path);
    }
    if (stream.is_null()) return nullptr;

    AudioStreamPlayer *player = memnew(AudioStreamPlayer);
    player->set_name(sound_name);
    player->set_stream(stream);
    player->set_volume_db(volume_db);
    add_child(player);
    players[sound_name] = player;
    return player;
}

void SoundBoard::_ready() {
    static const char *const EFFECTS[] = { "shift", "open", "solve", "deny", "pickup", "door" };
    for (const char *name : EFFECTS) {
        _add_player(name, effects_db);
    }

    // The room hum is a short file played end to end, forever.
    if (AudioStreamPlayer *hum = _add_player("hum", ambience_db)) {
        hum->connect("finished", Callable(hum, "play"));
        hum->play();
    }

    Engine *engine = Engine::get_singleton();
    if (engine->has_singleton("TimelineController")) {
        TimelineController *tc = TimelineController::get_singleton();
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        tc->connect("shift_refused", Callable(this, "_on_shift_refused"));
    }
    if (LogDisplay *log = LogDisplay::get_singleton()) {
        log->connect("log_opened", Callable(this, "_on_log_opened"));
    }
    if (GameState *gs = GameState::get_singleton()) {
        gs->connect("flag_set", Callable(this, "_on_flag_set"));
        gs->connect("value_changed", Callable(this, "_on_value_changed"));
    }
    if (RoomManager *rm = RoomManager::get_singleton()) {
        rm->connect("room_changed", Callable(this, "_on_room_changed"));
    }

    // Other nodes announce their starting state while the scene loads (the
    // first room, default values). Stay silent until that has settled.
    call_deferred("_start");
}

void SoundBoard::_start() {
    started = true;
}

void SoundBoard::play(const String &sound_name) {
    if (!started || !players.has(sound_name)) return;
    AudioStreamPlayer *player = Object::cast_to<AudioStreamPlayer>(players[sound_name]);
    if (player) player->play();
}

void SoundBoard::_on_timeline_changed(int timeline) { play("shift"); }
void SoundBoard::_on_shift_refused() { play("deny"); }
void SoundBoard::_on_log_opened() { play("open"); }
void SoundBoard::_on_flag_set(const StringName &flag) { play("solve"); }
void SoundBoard::_on_room_changed(const String &room_name) { play("door"); }

void SoundBoard::_on_value_changed(const StringName &key) {
    // Picking an item up or putting it down both change this one value.
    if (key == StringName("carried_item")) play("pickup");
}

void SoundBoard::set_sound_dir(const String &p_dir) { sound_dir = p_dir; }
String SoundBoard::get_sound_dir() const { return sound_dir; }
void SoundBoard::set_effects_db(float p_db) { effects_db = p_db; }
float SoundBoard::get_effects_db() const { return effects_db; }
void SoundBoard::set_ambience_db(float p_db) { ambience_db = p_db; }
float SoundBoard::get_ambience_db() const { return ambience_db; }
