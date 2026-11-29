#pragma once
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include "portrait.h"
#include "story_scene.h"
#include "story_text.h"

namespace godot {

// A full-screen text card: the opening, the call and the ending.
// Lives in main.tscn and registers as an Engine singleton. While a card is
// up the Player does not move and shifting is ignored; "interact" dismisses
// it. A card can ask for the game to restart when it is dismissed.
//
// Text is split into pages as described in story_text.h. Each page can have
// an animated picture, a portrait and a sound wave, and its text types itself
// out. Words written [[like this]] start blanked out, and appear one after
// another once the rest has been typed.
class StoryCard : public CanvasLayer {
    GDCLASS(StoryCard, CanvasLayer)

private:
    String intro_title;
    String intro_body;

    Control *root = nullptr;
    Label *title_label = nullptr;
    RichTextLabel *body_label = nullptr;
    Label *hint_label = nullptr;
    StoryScene *picture = nullptr;
    Portrait *portrait = nullptr;
    bool open = false;
    bool restart_on_dismiss = false;
    std::vector<story_text::Page> pages;
    int page = 0;
    int furthest_page = -1;

    String body_source;  // the current page, with its [[hidden words]]
    int hidden_total = 0;
    int hidden_shown = 0;
    double reveal_wait = 0.0;
    double typed = 0.0;     // characters typed out so far
    int typed_total = 0;

    void _show_page();
    void _render_body();
    void _update_signal();
    void _reveal_all();
    void _fit_to_window();

protected:
    static void _bind_methods();

public:
    void _enter_tree() override;
    void _exit_tree() override;
    void _ready() override;
    void _process(double delta) override;

    void show_card(const String &title, const String &body, bool restart_after);
    // Shows `text` one page at a time.
    void show_pages(const String &text, bool restart_after);
    // An ending: adds the number of shifts taken, and restarts afterwards.
    void show_ending(const String &p_text);
    void dismiss();
    // Back to the page before this one, if there is one.
    void go_back();
    // Closes the card at once, unread pages and all. For testing.
    void close_card();
    bool is_open() const;
    // True while the page's text is still appearing.
    bool is_revealing() const;

    void set_intro_title(const String &p_text);
    String get_intro_title() const;
    void set_intro_body(const String &p_text);
    String get_intro_body() const;

    static StoryCard *get_singleton();
};

} // namespace godot
