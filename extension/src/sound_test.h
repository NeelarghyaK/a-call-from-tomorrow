#pragma once
#include <godot_cpp/classes/audio_stream_player.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <vector>

namespace godot {

class SoundBoard;

// For testing only: a page of the test menu that plays the original and the
// recorded version of each sound, and chooses which one the game uses.
//
// It plays them itself, at the volume the game uses, because the game and its
// sounds are paused while the test menu is open. SoundBoard keeps the choices.
class SoundTest : public VBoxContainer {
    GDCLASS(SoundTest, VBoxContainer)

private:
    NodePath sound_board_path;

    AudioStreamPlayer *player = nullptr;
    Button *first_button = nullptr;
    Label *status = nullptr;

    struct Row {
        String name;
        Button *choice = nullptr;
    };
    std::vector<Row> rows;

    // Steps are played as a short walk: one on its own says very little.
    int repeats_left = 0;
    double next_repeat = 0.0;

    SoundBoard *_board() const;
    Button *_add_button(Node *parent, const String &text, const Callable &pressed);
    void _build();
    void _refresh();
    void _show_saved(bool saved);

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _process(double delta) override;

    void open();
    void stop();

    void _on_listen(const String &sound_name, bool recorded);
    void _on_choice(const String &sound_name);
    void _on_choose_all(bool recorded);

    void set_sound_board_path(const NodePath &p_path);
    NodePath get_sound_board_path() const;
};

} // namespace godot
