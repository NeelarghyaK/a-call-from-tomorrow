#include "sound_board.h"
#include "game_state.h"
#include "log_display.h"
#include "room_manager.h"
#include "story_card.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/audio_stream.hpp>
#include <godot_cpp/classes/audio_stream_mp3.hpp>
#include <godot_cpp/classes/audio_stream_ogg_vorbis.hpp>
#include <godot_cpp/classes/audio_stream_randomizer.hpp>
#include <godot_cpp/classes/audio_stream_wav.hpp>
#include <godot_cpp/classes/config_file.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static const double MUSIC_FADE_IN = 3.0;   // seconds
static const double MUSIC_FADE_OUT = 1.0;
static const float SILENT_DB = -40.0f;

static const char *const CHOICES = "recordings";  // section of the choices file

// Every sound in the game, in the order the test menu lists them.
struct Sound {
    const char *name;      // also the name of its recording
    const char *original;  // the name of its original, or null if it has none
    const char *label;
};
static const Sound SOUNDS[] = {
    { "door", "door", "Going through a door" },
    { "push_metal", "push", "Pushing the steel crate" },
    { "push_wood", "push", "Pushing the wooden crate" },
    { "pickup", "pickup", "Taking or putting down an item" },
    { "page", "page", "Picking up or putting down a note" },
    { "deny", "deny", "Time shift blocked" },
    { "solve", "solve", "Something is solved" },
    { "hum", "hum", "Station hum (always on)" },
    { "step", nullptr, "Footsteps" },
    { "switch", nullptr, "Operations Hub switches" },
    { "keypad", "keypad", "Entering the code" },
    { "insert", nullptr, "Inserting an item" },
    { "unlock", nullptr, "A door unlocks" },
    { "tap", "page", "Text tap" },
    { "shift", "shift", "Time shift" },
    { "open", "open", "Text opens" },
    { "radio", "radio", "Voice message" },
    { "music", "music", "Ending music" },
};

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

// Finds a recording: one file, or several takes to choose from at random.
static Ref<AudioStream> load_recording(const String &base) {
    Ref<AudioStream> single = load_sound(base);
    if (single.is_valid()) return single;

    Ref<AudioStreamRandomizer> takes;
    for (int i = 1;; i++) {
        Ref<AudioStream> take = load_sound(base + String("_") + String::num_int64(i));
        if (take.is_null()) break;
        if (takes.is_null()) takes.instantiate();
        takes->add_stream(-1, take);
    }
    return takes;
}

// The sound itself is set to loop, so there is no gap when it starts again.
static void make_loop(const Ref<AudioStream> &stream) {
    if (AudioStreamWAV *wav = Object::cast_to<AudioStreamWAV>(stream.ptr())) {
        wav->set_loop_begin(0);
        wav->set_loop_end((int32_t)Math::round(wav->get_length() * wav->get_mix_rate()));
        wav->set_loop_mode(AudioStreamWAV::LOOP_FORWARD);
    } else if (AudioStreamOggVorbis *ogg = Object::cast_to<AudioStreamOggVorbis>(stream.ptr())) {
        ogg->set_loop(true);
    } else if (AudioStreamMP3 *mp3 = Object::cast_to<AudioStreamMP3>(stream.ptr())) {
        mp3->set_loop(true);
    }
}

void SoundBoard::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_sound_names"), &SoundBoard::get_sound_names);
    ClassDB::bind_method(D_METHOD("get_sound_label", "sound_name"), &SoundBoard::get_sound_label);
    ClassDB::bind_method(D_METHOD("get_volume", "sound_name"), &SoundBoard::get_volume);
    ClassDB::bind_method(D_METHOD("get_version", "sound_name", "recorded"), &SoundBoard::get_version);
    ClassDB::bind_method(D_METHOD("is_recorded", "sound_name"), &SoundBoard::is_recorded);
    ClassDB::bind_method(D_METHOD("use_recorded", "sound_name", "recorded"), &SoundBoard::use_recorded);
    ClassDB::bind_method(D_METHOD("save_choices"), &SoundBoard::save_choices);
    ClassDB::bind_method(D_METHOD("_on_stepped"), &SoundBoard::_on_stepped);
    ClassDB::bind_method(D_METHOD("_on_work_started", "kind"), &SoundBoard::_on_work_started);
    ClassDB::bind_method(D_METHOD("_on_door_unlocked"), &SoundBoard::_on_door_unlocked);
    ClassDB::bind_method(D_METHOD("set_recorded_dir", "dir"), &SoundBoard::set_recorded_dir);
    ClassDB::bind_method(D_METHOD("get_recorded_dir"), &SoundBoard::get_recorded_dir);
    ClassDB::bind_method(D_METHOD("set_choices_file", "path"), &SoundBoard::set_choices_file);
    ClassDB::bind_method(D_METHOD("get_choices_file"), &SoundBoard::get_choices_file);
    ClassDB::bind_method(D_METHOD("play", "sound_name"), &SoundBoard::play);
    ClassDB::bind_method(D_METHOD("_start"), &SoundBoard::_start);
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &SoundBoard::_on_timeline_changed);
    ClassDB::bind_method(D_METHOD("_on_shift_refused"), &SoundBoard::_on_shift_refused);
    ClassDB::bind_method(D_METHOD("_on_title_shifted"), &SoundBoard::_on_title_shifted);
    ClassDB::bind_method(D_METHOD("_on_page_turned", "back"), &SoundBoard::_on_page_turned);
    ClassDB::bind_method(D_METHOD("_on_note_moved", "picked_up"), &SoundBoard::_on_note_moved);
    ClassDB::bind_method(D_METHOD("_on_crate_pushed", "look"), &SoundBoard::_on_crate_pushed);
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
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "recorded_dir", PROPERTY_HINT_DIR), "set_recorded_dir", "get_recorded_dir");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "choices_file", PROPERTY_HINT_FILE, "*.cfg"),
        "set_choices_file", "get_choices_file");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "effects_db"), "set_effects_db", "get_effects_db");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "ambience_db"), "set_ambience_db", "get_ambience_db");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "music_db"), "set_music_db", "get_music_db");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "music_flag"), "set_music_flag", "get_music_flag");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "signal_db"), "set_signal_db", "get_signal_db");
}

void SoundBoard::_load_choices() {
    Ref<ConfigFile> file;
    file.instantiate();
    if (file->load(choices_file) != OK) return;  // no choices made yet
    for (const Sound &sound : SOUNDS) {
        recorded[String(sound.name)] = (bool)file->get_value(CHOICES, sound.name, false);
    }
}

bool SoundBoard::save_choices() {
    Ref<ConfigFile> file;
    file.instantiate();
    for (const Sound &sound : SOUNDS) {
        const String name = sound.name;
        if (recordings.has(name)) file->set_value(CHOICES, name, is_recorded(name));
    }
    return file->save(choices_file) == OK;
}

PackedStringArray SoundBoard::get_sound_names() const {
    PackedStringArray names;
    for (const Sound &sound : SOUNDS) names.push_back(sound.name);
    return names;
}

String SoundBoard::get_sound_label(const String &sound_name) const {
    for (const Sound &sound : SOUNDS) {
        if (sound_name == String(sound.name)) return sound.label;
    }
    return String();
}

float SoundBoard::get_volume(const String &sound_name) const {
    if (sound_name == String("hum")) return ambience_db;
    if (sound_name == String("music")) return music_db;
    if (sound_name == String("radio")) return signal_db;
    return effects_db;
}

Ref<AudioStream> SoundBoard::get_version(const String &sound_name, bool p_recorded) const {
    return (p_recorded ? recordings : originals).get(sound_name, Variant());
}

// False if the recording is missing, whatever was chosen.
bool SoundBoard::is_recorded(const String &sound_name) const {
    return recordings.has(sound_name) && (bool)recorded.get(sound_name, false);
}

void SoundBoard::use_recorded(const String &sound_name, bool p_recorded) {
    recorded[sound_name] = p_recorded;
    _update_stream(sound_name);
}

void SoundBoard::_add_player(const String &sound_name) {
    if (!originals.has(sound_name) && !recordings.has(sound_name)) return;
    AudioStreamPlayer *player = memnew(AudioStreamPlayer);
    player->set_name(sound_name);
    player->set_volume_db(get_volume(sound_name));
    add_child(player);
    players[sound_name] = player;
    _update_stream(sound_name);
}

// Gives a sound's player the chosen version. With none, it stays silent.
void SoundBoard::_update_stream(const String &sound_name) {
    if (!players.has(sound_name)) return;
    AudioStreamPlayer *player = Object::cast_to<AudioStreamPlayer>(players[sound_name]);
    Ref<AudioStream> stream = get_version(sound_name, is_recorded(sound_name));
    if (!player || player->get_stream() == stream) return;
    player->set_stream(stream);  // this also stops it
    if (sound_name == String("hum")) hum_due = true;
}

void SoundBoard::_process(double delta) {
    // The hum can be changed while the game is paused, and must wait until it
    // is not. This only runs then.
    if (!hum_due) return;
    hum_due = false;
    AudioStreamPlayer *hum = Object::cast_to<AudioStreamPlayer>(players["hum"]);
    if (hum && hum->get_stream().is_valid()) hum->play();
}

void SoundBoard::_ready() {
    _load_choices();
    for (const Sound &sound : SOUNDS) {
        const String name = sound.name;
        Ref<AudioStream> original;
        if (sound.original) original = load_sound(sound_dir + String("/") + String(sound.original));
        Ref<AudioStream> recording = load_recording(recorded_dir + String("/") + name);
        if (name == String("hum") || name == String("music")) {
            make_loop(original);
            make_loop(recording);
        }
        if (original.is_valid()) originals[name] = original;
        if (recording.is_valid()) recordings[name] = recording;
        _add_player(name);
    }

    Engine *engine = Engine::get_singleton();
    if (engine->has_singleton("TimelineController")) {
        TimelineController *tc = TimelineController::get_singleton();
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        tc->connect("shift_refused", Callable(this, "_on_shift_refused"));
    }
    if (LogDisplay *log = LogDisplay::get_singleton()) {
        log->connect("log_opened", Callable(this, "_on_log_opened"));
        log->connect("page_turned", Callable(this, "_on_page_turned"));
        log->connect("note_moved", Callable(this, "_on_note_moved"));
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

    Node *player = get_tree()->get_root()->find_child("Player", true, false);
    if (player && player->has_signal("work_started")) {
        player->connect("work_started", Callable(this, "_on_work_started"));
    }
    Node *figure = player ? player->get_node_or_null("Figure") : nullptr;
    if (figure && figure->has_signal("stepped")) {
        figure->connect("stepped", Callable(this, "_on_stepped"));
    }
    _connect_room();
}

void SoundBoard::play(const String &sound_name) {
    if (!started || !players.has(sound_name)) return;
    AudioStreamPlayer *player = Object::cast_to<AudioStreamPlayer>(players[sound_name]);
    if (player && player->get_stream().is_valid()) player->play();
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
void SoundBoard::_on_log_opened() {
    // A note has the sound of its paper instead.
    LogDisplay *log = LogDisplay::get_singleton();
    if (!log || !log->is_showing_note()) play("open");
}
void SoundBoard::_on_page_turned(bool back) { _play_at("tap", back ? 0.8f : 1.0f); }
void SoundBoard::_on_note_moved(bool picked_up) { _play_at("page", picked_up ? 1.0f : 0.8f); }
void SoundBoard::_on_crate_pushed(const String &look) {
    // Never quite the same twice.
    _play_at(look == String("steel") ? "push_metal" : "push_wood", (float)UtilityFunctions::randf_range(0.9, 1.1));
}
void SoundBoard::_on_stepped() { _play_at("step", (float)UtilityFunctions::randf_range(0.95, 1.05)); }
void SoundBoard::_on_door_unlocked() { play("unlock"); }

void SoundBoard::_on_work_started(const String &kind) {
    if (kind == String("RelaySwitch")) play("switch");
    else if (kind == String("AccessPanel")) play("keypad");
    else if (kind == String("ItemSocket")) play("insert");
}

void SoundBoard::_on_flag_set(const StringName &flag) {
    play("solve");
    _update_music();
}

void SoundBoard::_on_room_changed(const String &room_name) {
    play("door");
    _update_music();
    _connect_room();
}

// Rooms come and go, so what is in each one is found again on arriving.
void SoundBoard::_connect_room() {
    _connect_group("crate_rooms", "crate_pushed", Callable(this, "_on_crate_pushed"));
    _connect_group("doors", "unlocked", Callable(this, "_on_door_unlocked"));
}

void SoundBoard::_connect_group(const StringName &group, const StringName &signal, const Callable &handler) {
    const TypedArray<Node> nodes = get_tree()->get_nodes_in_group(group);
    for (int i = 0; i < nodes.size(); i++) {
        Node *node = Object::cast_to<Node>(nodes[i]);
        if (node && !node->is_connected(signal, handler)) node->connect(signal, handler);
    }
}

void SoundBoard::_on_value_changed(const StringName &key) {
    // Picking an item up or putting it down both change this one value.
    if (key == StringName("carried_item")) play("pickup");
}

void SoundBoard::set_sound_dir(const String &p_dir) { sound_dir = p_dir; }
String SoundBoard::get_sound_dir() const { return sound_dir; }
void SoundBoard::set_recorded_dir(const String &p_dir) { recorded_dir = p_dir; }
String SoundBoard::get_recorded_dir() const { return recorded_dir; }
void SoundBoard::set_choices_file(const String &p_path) { choices_file = p_path; }
String SoundBoard::get_choices_file() const { return choices_file; }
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
