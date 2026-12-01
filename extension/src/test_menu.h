#pragma once
#include "sound_test.h"
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/line_edit.hpp>

namespace godot {

// For testing only: pass the current level, go straight to any level, or
// listen to the sounds and choose between them (SoundTest).
// F2 opens it. It asks for the password once each time the game is run.
//
// The password is the first line of `password_file`, which is not in Git and
// is not exported. With no such file, or in a release build, F2 does nothing.
// The game is paused while the menu is open, so typing cannot move the player.
class TestMenu : public CanvasLayer {
    GDCLASS(TestMenu, CanvasLayer)

private:
    String password_file = "res://test_password.txt";

    Control *root = nullptr;
    Control *locked_box = nullptr;
    Control *menu_box = nullptr;
    SoundTest *sounds_box = nullptr;
    LineEdit *password_edit = nullptr;
    Label *message_label = nullptr;

    // Passing a level shows its story first, and moves on once it is read.
    String next_scene;
    StringName next_spawn;
    int wait_frames = 0;

    String _password() const;
    void _open();
    void _close();
    void _show_sounds(bool p_show);
    void _pass_level();
    void _go_to_level(int index);

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _process(double delta) override;
    void _input(const Ref<InputEvent> &event) override;

    void _on_password_submitted(const String &text);
    void _clear_text();

    void set_password_file(const String &p_path);
    String get_password_file() const;
};

} // namespace godot
