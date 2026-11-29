#include "sound_board.h"
#include "game_state.h"
#include "log_display.h"
#include "room_manager.h"
#include "story_card.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/audio_stream.hpp>
#include <godot_cpp/classes/audio_stream_mp3.hpp>
#include <godot_cpp/classes/audio_stream_ogg_vorbis.hpp>
#include <godot_cpp/classes/audio_stream_wav.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static const double MUSIC_FADE_IN = 3.0;   // seconds
static const double MUSIC_FADE_OUT = 1.0;
static const float SILENT_DB = -40.0f;

// Finds a sound by name, whichever kind of file it is.
static Ref<AudioStream> load_sound(const String &base) {
    static const char *const KINDS[] = { ".ogg", ".mp3", ".wav" };
    ResourceLoader *loader = ResourceLoader::get_singleton();
    for (const char *kind : KINDS) {
        const String path = base + String(kind);
        Ref<AudioStream> stream;
        // Normal case: the editor has imported the file and it loads as a
        // resource. If it has not been imported yet, read the file directly,
        // so the sound still plays the first time the project is run.
        if (loader->exists(path)) {
            stream = loader->load(path);
        } else if (FileAccess::file_exists(path)) {
            if (path.ends_with(".ogg")) stream = AudioStreamOggVorbis::load_from_file(path);
            else if (path.ends_with(".mp3")) stream = AudioStreamMP3::load_from_file(path);
            else stream = AudioStreamWAV::load_from_file(path);
        }
        if (stream.is_valid()) return stream;
    }
    return Ref<AudioStream>();
}

void SoundBoard::_bind_methods() {
    ClassDB::bind_method(D_METHOD("play", "sound_name"), &SoundBoard::play);
    ClassDB::bind_method(D_METHOD("_start"), &SoundBoard::_start);
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &SoundBoard::_on_timeline_changed);
    ClassDB::bind_method(D_METHOD("_on_shift_refused"), &SoundBoard::_on_shift_refused);
    ClassDB::bind_method(D_METHOD("_on_title_shifted"), &SoundBoard::_on_title_shifted);
    ClassDB::bind_method(D_METHOD("_on_page_turned", "back"), &SoundBoard::_on_page_turned);
    ClassDB::bind_method(D_METHOD("_on_crate_pushed"), &SoundBoard::_on_crate_pushed);
    ClassDB::bind_method(D_METHOD("_on_story_page_shown", "title", "wave"), &SoundBoard::_on_story_page_shown);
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
    ClassDB::bind_method(D_METHOD("set_music_db", "db"), &SoundBoard::set_music_db);
    ClassDB::bind_method(D_METHOD("get_music_db"), &SoundBoard::get_music_db);
    ClassDB::bind_method(D_METHOD("set_music_flag", "flag"), &SoundBoard::set_music_flag);
    ClassDB::bind_method(D_METHOD("get_music_flag"), &SoundBoard::get_music_flag);
    ClassDB::bind_method(D_METHOD("set_signal_db", "db"), &SoundBoard::set_signal_db);
    ClassDB::bind_method(D_METHOD("get_signal_db"), &SoundBoard::get_signal_db);

    ADD_PROPERTY(PropertyInfo(Variant::STRING, "sound_dir", PROPERTY_HINT_DIR), "set_sound_dir", "get_sound_dir");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "effects_db"), "set_effects_db", "get_effects_db");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "ambience_db"), "set_ambience_db", "get_ambience_db");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "music_db"), "set_music_db", "get_music_db");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "music_flag"), "set_music_flag", "get_music_flag");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "signal_db"), "set_signal_db", "get_signal_db");
}

AudioStreamPlayer *SoundBoard::_add_player(const String &sound_name, float volume_db) {
    Ref<AudioStream> stream = load_sound(sound_dir + String("/") + sound_name);
    if (stream.is_null()) return nullptr;

    AudioStreamPlayer *player = memnew(AudioStreamPlayer);
    player->set_name(sound_name);
    player->set_stream(stream);
    player->set_volume_db(volume_db);
    add_child(player);
    players[sound_name] = player;
    return player;
}

AudioStreamPlayer *SoundBoard::_add_loop(const String &sound_name, float volume_db) {
    AudioStreamPlayer *player = _add_player(sound_name, volume_db);
    if (!player) return nullptr;

    // The sound itself is set to loop, so there is no gap when it starts again.
    Ref<AudioStream> stream = player->get_stream();
    if (AudioStreamWAV *wav = Object::cast_to<AudioStreamWAV>(stream.ptr())) {
        wav->set_loop_begin(0);
        wav->set_loop_end((int32_t)Math::round(wav->get_length() * wav->get_mix_rate()));
        wav->set_loop_mode(AudioStreamWAV::LOOP_FORWARD);
    } else if (AudioStreamOggVorbis *ogg = Object::cast_to<AudioStreamOggVorbis>(stream.ptr())) {
        ogg->set_loop(true);
    } else if (AudioStreamMP3 *mp3 = Object::cast_to<AudioStreamMP3>(stream.ptr())) {
        mp3->set_loop(true);
    }
    return player;
}

void SoundBoard::_ready() {
    static const char *const EFFECTS[] = { "shift", "open", "solve", "deny", "pickup", "door", "page", "push" };
    for (const char *name : EFFECTS) {
        _add_player(name, effects_db);
    }

    _add_player("radio", signal_db);

    if (AudioStreamPlayer *hum = _add_loop("hum", ambience_db)) hum->play();
    _add_loop("music", music_db);

    Engine *engine = Engine::get_singleton();
    if (engine->has_singleton("TimelineController")) {
        TimelineController *tc = TimelineController::get_singleton();
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        tc->connect("shift_refused", Callable(this, "_on_shift_refused"));
    }
    if (LogDisplay *log = LogDisplay::get_singleton()) {
        log->connect("log_opened", Callable(this, "_on_log_opened"));
        log->connect("page_turned", Callable(this, "_on_page_turned"));
        log->connect("story_page_shown", Callable(this, "_on_story_page_shown"));
    }
    if (StoryCard *card = StoryCard::get_singleton()) {
        card->connect("story_page_shown", Callable(this, "_on_story_page_shown"));
        card->connect("title_shifted", Callable(this, "_on_title_shifted"));
        card->connect("page_turned", Callable(this, "_on_page_turned"));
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

void SoundBoard::_play_at(const String &sound_name, float pitch) {
    if (!players.has(sound_name)) return;
    AudioStreamPlayer *player = Object::cast_to<AudioStreamPlayer>(players[sound_name]);
    if (player) player->set_pitch_scale(pitch);
    play(sound_name);
}

// The music is kept for the end of the story. It fades in when its flag is
// set, and out again if the game is taken back to before that (the test menu).
void SoundBoard::_update_music() {
    GameState *gs = GameState::get_singleton();
    if (!gs || !players.has("music")) return;
    const bool wanted = gs->has_flag(music_flag);
    if (wanted == music_on) return;
    music_on = wanted;

    AudioStreamPlayer *music = Object::cast_to<AudioStreamPlayer>(players["music"]);
    if (!music) return;
    if (music_fade.is_valid()) music_fade->kill();
    music_fade = create_tween();
    if (music_on) {
        music->set_volume_db(SILENT_DB);
        music->play();
        // Quick at first: the quietest part of a fade cannot be heard.
        music_fade->set_trans(Tween::TRANS_QUAD);
        music_fade->set_ease(Tween::EASE_OUT);
        music_fade->tween_property(music, NodePath("volume_db"), music_db, MUSIC_FADE_IN);
    } else {
        music_fade->tween_property(music, NodePath("volume_db"), SILENT_DB, MUSIC_FADE_OUT);
        music_fade->tween_callback(Callable(music, "stop"));
    }
}

void SoundBoard::_on_timeline_changed(int timeline) { play("shift"); }
void SoundBoard::_on_shift_refused() { play("deny"); }
void SoundBoard::_on_story_page_shown(const String &title, float wave) {
    // A voice message that is breaking up is heard as it appears.
    if (wave > 0.0f) play("radio");
}
void SoundBoard::_on_title_shifted() { play("shift"); }
void SoundBoard::_on_log_opened() { play("open"); }
void SoundBoard::_on_page_turned(bool back) { _play_at("page", back ? 0.8f : 1.0f); }
void SoundBoard::_on_crate_pushed() {
    // Never quite the same twice.
    _play_at("push", (float)UtilityFunctions::randf_range(0.9, 1.1));
}

void SoundBoard::_on_flag_set(const StringName &flag) {
    play("solve");
    _update_music();
}

void SoundBoard::_on_room_changed(const String &room_name) {
    play("door");
    _update_music();

    const TypedArray<Node> rooms = get_tree()->get_nodes_in_group("crate_rooms");
    const Callable pushed(this, "_on_crate_pushed");
    for (int i = 0; i < rooms.size(); i++) {
        Node *room = Object::cast_to<Node>(rooms[i]);
        if (room && !room->is_connected("crate_pushed", pushed)) room->connect("crate_pushed", pushed);
    }
}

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
void SoundBoard::set_music_db(float p_db) { music_db = p_db; }
float SoundBoard::get_music_db() const { return music_db; }
void SoundBoard::set_music_flag(const StringName &p_flag) { music_flag = p_flag; }
StringName SoundBoard::get_music_flag() const { return music_flag; }
void SoundBoard::set_signal_db(float p_db) { signal_db = p_db; }
float SoundBoard::get_signal_db() const { return signal_db; }
