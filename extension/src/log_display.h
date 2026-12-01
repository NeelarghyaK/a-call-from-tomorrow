#pragma once
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include "computer_screen.h"
#include "note_paper.h"
#include "portrait.h"
#include "story_text.h"
#include "voice_wave.h"

namespace godot {

// Screen-space reader for terminal logs and short interaction feedback.
// Lives in main.tscn (outside any room) and registers as an Engine singleton,
// so room objects can show text without knowing anything about the UI nodes.
// It only presents text: what the text says is decided by the caller.
//
// Story text is different from a log: it has pages (see story_text.h), it
// waits for any text already up, and shifting is held until it has been read.
// It can also show who is speaking, and a sound wave for a voice message.
//
// A note pops up on a sheet of paper in the middle of the screen, and a
// computer log on a monitor. Everything else is in the text box at the bottom.
// Each line of a note can be in someone's handwriting. Each writer is a font,
// such as assets/fonts/rin.ttf, made by tools/make_handwriting.py.
class LogDisplay : public CanvasLayer {
    GDCLASS(LogDisplay, CanvasLayer)

private:
    Control *panel = nullptr;
    Label *title_label = nullptr;
    Label *body_label = nullptr;
    Label *hint_label = nullptr;
    Portrait *portrait = nullptr;
    VoiceWave *wave = nullptr;
    Control *note = nullptr;  // the note pop-up, and what is in it
    NotePaper *note_paper = nullptr;
    Label *note_title = nullptr;
    RichTextLabel *note_body = nullptr;
    Label *note_hint = nullptr;
    Control *computer = nullptr;  // the computer pop-up, and what is in it
    ComputerScreen *computer_screen = nullptr;
    Label *computer_title = nullptr;
    Label *computer_body = nullptr;
    Label *computer_hint = nullptr;
    bool open = false;

    // Everything shown since the text opened, and what is still to come.
    // A log is a single page. Pages from `first_story_page` on are story.
    std::vector<story_text::Page> pages;
    int page = 0;
    int furthest_page = -1;
    int first_story_page = -1;

    bool _showing_story() const;
    void _show(const String &title, const String &body, story_text::Look look, const String &writers = String());
    void _add_log(const String &title, const String &body, story_text::Look look, const String &writers);
    void _write_note(const story_text::Page &note_page, bool old);
    bool _has_nodes() const;
    void _show_page();
    void _next_page();
    void _present_hint();

protected:
    static void _bind_methods();

public:
    void _enter_tree() override;
    void _exit_tree() override;
    void _ready() override;

    void show_log(const String &title, const String &body);
    void show_note(const String &title, const String &body);
    void show_computer(const String &title, const String &body);
    bool is_showing_note() const;
    void show_story(const String &text);
    // What the player's key press does: the next page, or close.
    void advance();
    // Back to the page before this one, if there is one.
    void go_back();
    void close_log();
    // True while story text is up or waiting, so a shift cannot skip it.
    bool holds_shift() const;
    bool is_open() const;

    void _on_timeline_changed(int timeline);

    static LogDisplay *get_singleton();

    // Convenience for gameplay objects: shows the text on screen, or falls
    // back to the console if no LogDisplay exists (e.g. a room run with F6).
    static void present(const String &title, const String &body,
        story_text::Look look = story_text::LOOK_BOX, const String &writers = String());
};

} // namespace godot
