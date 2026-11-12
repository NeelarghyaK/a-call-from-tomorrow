#pragma once
#include <godot_cpp/classes/audio_stream_player.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// All of the game's sound, in one place. It listens to signals the game
// already emits (a shift, a log opening, a flag being set, a room change)
// and plays the matching sound, so no gameplay class knows audio exists.
//
// Sounds are .wav files in `sound_dir`, loaded by name at start-up. A file
// that is missing is skipped with no error, so the game runs without audio.
class SoundBoard : public Node {
    GDCLASS(SoundBoard, Node)

private:
    String sound_dir = "res://assets/audio";
    float effects_db = -8.0f;
    float ambience_db = -24.0f;

    Dictionary players;    // sound name -> AudioStreamPlayer
    bool started = false;  // false during start-up, so setup signals stay silent

    AudioStreamPlayer *_add_player(const String &sound_name, float volume_db);

protected:
    static void _bind_methods();

public:
    void _ready() override;

    void play(const String &sound_name);

    void _start();
    void _on_timeline_changed(int timeline);
    void _on_shift_refused();
    void _on_log_opened();
    void _on_flag_set(const StringName &flag);
    void _on_value_changed(const StringName &key);
    void _on_room_changed(const String &room_name);

    void set_sound_dir(const String &p_dir);
    String get_sound_dir() const;
    void set_effects_db(float p_db);
    float get_effects_db() const;
    void set_ambience_db(float p_db);
    float get_ambience_db() const;
};

} // namespace godot
