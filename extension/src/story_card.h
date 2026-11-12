#pragma once
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

namespace godot {

// A full-screen text card: the opening lines and the two endings.
// Lives in main.tscn and registers as an Engine singleton. While a card is
// up the Player does not move and shifting is ignored; "interact" dismisses
// it. A card can ask for the game to restart when it is dismissed.
class StoryCard : public CanvasLayer {
    GDCLASS(StoryCard, CanvasLayer)

private:
    String intro_title;
    String intro_body;

    Control *root = nullptr;
    Label *title_label = nullptr;
    Label *body_label = nullptr;
    bool open = false;
    bool restart_on_dismiss = false;
    // Pages still to show after the current one. `intro_body` is split into
    // pages on lines that contain only "---".
    PackedStringArray pending_pages;

protected:
    static void _bind_methods();

public:
    void _enter_tree() override;
    void _exit_tree() override;
    void _ready() override;

    void show_card(const String &title, const String &body, bool restart_after);
    // An ending: adds the number of shifts taken, and restarts afterwards.
    void show_ending(const String &title, const String &body);
    void dismiss();
    bool is_open() const;

    void set_intro_title(const String &p_text);
    String get_intro_title() const;
    void set_intro_body(const String &p_text);
    String get_intro_body() const;

    static StoryCard *get_singleton();
};

} // namespace godot
