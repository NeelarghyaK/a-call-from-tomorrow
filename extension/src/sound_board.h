#pragma once
#include <godot_cpp/classes/audio_stream.hpp>
#include <godot_cpp/classes/audio_stream_player.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/tween.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// All of the game's sound, in one place. It listens to signals the game
// already emits (a shift, a log opening, a flag being set, a room change)
// and plays the matching sound, so no gameplay class knows audio exists.
//
// Sounds are files in `sound_dir`, loaded by name at start-up. Each can be an
// .ogg, .mp3 or .wav; if there are several, the first of those is used, so a
// sound is replaced by adding, say, music.ogg. A file that is missing is
// skipped with no error, so the game runs without audio.
//
// A sound can also have a recorded version, in `recorded_dir`. Several takes
// of one (step_1, step_2 and so on) are played in a random order. Which version
// is used is read from `choices_file`, and the original is used if it does not
// say. The test menu (F2) changes the choices and saves them there.
class SoundBoard : public Node {
    GDCLASS(SoundBoard, Node)

private:
    String sound_dir = "res://assets/audio";
    String recorded_dir = "res://assets/audio/recorded_audio/ready";
    String choices_file = "res://assets/audio/sound_choices.cfg";
    float effects_db = -8.0f;
    float ambience_db = -32.0f;
    float music_db = -10.0f;
    float signal_db = -6.0f;  // the sound of a voice message

    Dictionary players;    // sound name -> AudioStreamPlayer
    Dictionary originals;  // sound name -> AudioStream
    Dictionary recordings; // sound name -> AudioStream
    Dictionary recorded;   // sound name -> true if its recording is chosen
    bool hum_due = false;  // start the hum once the game is not paused
    StringName music_flag = "call_sent";  // music plays only while this is set
    bool music_on = false;
    Ref<Tween> music_fade;

    bool started = false;  // false during start-up, so setup signals stay silent

    void _load_choices();
    void _add_player(const String &sound_name);
    void _update_stream(const String &sound_name);
    void _connect_group(const StringName &group, const StringName &signal, const Callable &handler);
    void _connect_room();
    void _play_at(const String &sound_name, float pitch);
    void _update_music();

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _process(double delta) override;

    // For the test menu.
    PackedStringArray get_sound_names() const;
    String get_sound_label(const String &sound_name) const;
    float get_volume(const String &sound_name) const;
    Ref<AudioStream> get_version(const String &sound_name, bool p_recorded) const;
    bool is_recorded(const String &sound_name) const;
    void use_recorded(const String &sound_name, bool p_recorded);
    bool save_choices();

    void play(const String &sound_name);

    void _start();
    void _on_timeline_changed(int timeline);
    void _on_shift_refused();
    void _on_story_page_shown(const String &title, float wave);
    void _on_title_shifted();
    void _on_page_turned(bool back);
    void _on_note_moved(bool picked_up);
    void _on_crate_pushed(const String &look);
    void _on_stepped();
    void _on_work_started(const String &kind);
    void _on_door_unlocked();
    void _on_log_opened();
    void _on_flag_set(const StringName &flag);
    void _on_value_changed(const StringName &key);
    void _on_room_changed(const String &room_name);

    void set_sound_dir(const String &p_dir);
    String get_sound_dir() const;
    void set_recorded_dir(const String &p_dir);
    String get_recorded_dir() const;
    void set_choices_file(const String &p_path);
    String get_choices_file() const;
    void set_effects_db(float p_db);
    float get_effects_db() const;
    void set_ambience_db(float p_db);
    float get_ambience_db() const;
    void set_music_db(float p_db);
    float get_music_db() const;
    void set_music_flag(const StringName &p_flag);
    StringName get_music_flag() const;
    void set_signal_db(float p_db);
    float get_signal_db() const;
};

} // namespace godot
