#include "log_display.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static const int PRINT_SIZE = 20;
static const int WRITING_SIZE = 32;  // handwriting is small for its size
static const Color FRESH_INK(0.09f, 0.16f, 0.5f, 1.0f);
static const Color FADED_INK(0.17f, 0.17f, 0.3f, 1.0f);
static const Color PRINT_INK(0.12f, 0.14f, 0.24f, 1.0f);

void LogDisplay::_bind_methods() {
    ClassDB::bind_method(D_METHOD("show_log", "title", "body"), &LogDisplay::show_log);
    ClassDB::bind_method(D_METHOD("show_note", "title", "body"), &LogDisplay::show_note);
    ClassDB::bind_method(D_METHOD("show_computer", "title", "body"), &LogDisplay::show_computer);
    ClassDB::bind_method(D_METHOD("is_showing_note"), &LogDisplay::is_showing_note);
    ClassDB::bind_method(D_METHOD("show_story", "text"), &LogDisplay::show_story);
    ClassDB::bind_method(D_METHOD("advance"), &LogDisplay::advance);
    ClassDB::bind_method(D_METHOD("go_back"), &LogDisplay::go_back);
    ClassDB::bind_method(D_METHOD("holds_shift"), &LogDisplay::holds_shift);
    ClassDB::bind_method(D_METHOD("close_log"), &LogDisplay::close_log);
    ClassDB::bind_method(D_METHOD("is_open"), &LogDisplay::is_open);
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &LogDisplay::_on_timeline_changed);

    ADD_SIGNAL(MethodInfo("log_opened"));
    ADD_SIGNAL(MethodInfo("log_closed"));
    ADD_SIGNAL(MethodInfo("story_page_shown", PropertyInfo(Variant::STRING, "title"),
        PropertyInfo(Variant::FLOAT, "wave")));
    // The player pressed a key that did something to the text: next or back.
    // Not sent for a note, which has its own signal.
    ADD_SIGNAL(MethodInfo("page_turned", PropertyInfo(Variant::BOOL, "back")));
    // A note was picked up, or the player put it down.
    ADD_SIGNAL(MethodInfo("note_moved", PropertyInfo(Variant::BOOL, "picked_up")));
}

void LogDisplay::_enter_tree() {
    Engine::get_singleton()->register_singleton("LogDisplay", this);
}

void LogDisplay::_exit_tree() {
    if (Engine::get_singleton()->has_singleton("LogDisplay")) {
        Engine::get_singleton()->unregister_singleton("LogDisplay");
    }
}

void LogDisplay::_ready() {
    panel = Object::cast_to<Control>(get_node_or_null("Panel"));
    title_label = Object::cast_to<Label>(get_node_or_null("Panel/Margin/Row/VBox/TitleLabel"));
    body_label = Object::cast_to<Label>(get_node_or_null("Panel/Margin/Row/VBox/BodyLabel"));

    hint_label = Object::cast_to<Label>(get_node_or_null("Panel/Margin/Row/VBox/HintLabel"));
    portrait = Object::cast_to<Portrait>(get_node_or_null("Panel/Margin/Row/Portrait"));
    wave = Object::cast_to<VoiceWave>(get_node_or_null("Panel/Margin/Row/VBox/Wave"));

    note = Object::cast_to<Control>(get_node_or_null("Note"));
    note_paper = Object::cast_to<NotePaper>(get_node_or_null("Note/Paper"));
    note_title = Object::cast_to<Label>(get_node_or_null("Note/Paper/Margin/VBox/TitleLabel"));
    note_body = Object::cast_to<RichTextLabel>(get_node_or_null("Note/Paper/Margin/VBox/BodyLabel"));
    note_hint = Object::cast_to<Label>(get_node_or_null("Note/Paper/Margin/VBox/HintLabel"));

    computer = Object::cast_to<Control>(get_node_or_null("Computer"));
    computer_screen = Object::cast_to<ComputerScreen>(get_node_or_null("Computer/Monitor"));
    computer_title = Object::cast_to<Label>(get_node_or_null("Computer/Monitor/Margin/VBox/TitleLabel"));
    computer_body = Object::cast_to<Label>(get_node_or_null("Computer/Monitor/Margin/VBox/BodyLabel"));
    computer_hint = Object::cast_to<Label>(get_node_or_null("Computer/Monitor/Margin/VBox/HintLabel"));

    if (!_has_nodes()) {
        UtilityFunctions::push_error("[LogDisplay] Missing child nodes.");
        return;
    }
    panel->hide();
    note->hide();
    computer->hide();

    // Text on screen describes one timeline state; once the state changes it
    // is stale, so close rather than show a PAST log over a FUTURE room.
    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
    }
}

bool LogDisplay::_has_nodes() const {
    return panel && title_label && body_label && portrait && wave
        && note && note_paper && note_title && note_body && note_hint
        && computer && computer_screen && computer_title && computer_body && computer_hint;
}

void LogDisplay::show_log(const String &title, const String &body) { _show(title, body, story_text::LOOK_BOX); }
void LogDisplay::show_note(const String &title, const String &body) { _show(title, body, story_text::LOOK_PAPER); }
void LogDisplay::show_computer(const String &title, const String &body) { _show(title, body, story_text::LOOK_SCREEN); }

void LogDisplay::_show(const String &title, const String &body, story_text::Look look,
        const String &writers) {
    // Never cut a story short: this text follows it.
    if (holds_shift()) {
        _add_log(title, body, look, writers);
        _present_hint();
        return;
    }
    pages.clear();
    furthest_page = -1;
    page = 0;
    _add_log(title, body, look, writers);
    _show_page();
}

void LogDisplay::show_story(const String &text) {
    if (text.is_empty()) return;

    const bool was_open = open;
    if (first_story_page < 0) first_story_page = (int)pages.size();
    // A page with no title of its own carries on from the one before it.
    story_text::Page before;
    for (story_text::Page next : story_text::parse(text)) {
        if (next.title.is_empty()) {
            next.title = before.title;
            next.face = before.face;
            next.wave = before.wave;
        }
        pages.push_back(next);
        before = next;
    }
    if (was_open) {
        _present_hint();
    } else {
        page = 0;
        _show_page();
    }
}

void LogDisplay::advance() {
    if (!open) return;
    if (is_showing_note()) emit_signal("note_moved", false);
    else emit_signal("page_turned", false);
    _next_page();
}

void LogDisplay::_next_page() {
    if (page + 1 >= (int)pages.size()) {
        close_log();
        return;
    }
    page++;
    _show_page();
}

void LogDisplay::go_back() {
    if (!open || page == 0) return;
    if (is_showing_note()) emit_signal("note_moved", false);
    else emit_signal("page_turned", true);
    page--;
    _show_page();
}

bool LogDisplay::holds_shift() const {
    return first_story_page >= 0;
}

bool LogDisplay::_showing_story() const {
    return first_story_page >= 0 && page >= first_story_page;
}

void LogDisplay::_add_log(const String &title, const String &body, story_text::Look look,
        const String &writers) {
    // Not parsed: a log is shown exactly as it is written.
    story_text::Page log;
    log.title = title;
    log.body = body;
    log.look = look;
    log.writers = writers;
    pages.push_back(log);
}

void LogDisplay::_write_note(const story_text::Page &note_page, bool old) {
    // A no-break space after a dash, so that "— Ito" is not split over two lines.
    const String body = note_page.body.replace(String::utf8("— "), String::utf8("—\u00A0"));
    const PackedStringArray lines = body.split("\n");
    const PackedStringArray writers = note_page.writers.split(",");
    ResourceLoader *loader = ResourceLoader::get_singleton();

    note_body->clear();
    for (int i = 0; i < lines.size(); i++) {
        if (i > 0) note_body->newline();
        const String writer = writers.is_empty() ? String()
            : writers[MIN(i, (int)writers.size() - 1)].strip_edges();
        Ref<Font> font;
        if (!writer.is_empty() && writer != String("print")) {
            const String path = String("res://assets/fonts/") + writer + String(".ttf");
            if (loader->exists(path)) font = loader->load(path);
            if (font.is_null()) UtilityFunctions::push_warning("[LogDisplay] No handwriting at ", path);
        }
        if (font.is_null()) {
            note_body->push_color(PRINT_INK);
            note_body->push_font_size(PRINT_SIZE);
            note_body->add_text(lines[i]);
            note_body->pop();
        } else {
            // Rin wrote only days ago, so Rin's ink has not faded.
            note_body->push_color(old && writer != String("rin") ? FADED_INK : FRESH_INK);
            note_body->push_font(font, WRITING_SIZE);
            note_body->add_text(lines[i]);
            note_body->pop();
        }
        note_body->pop();
    }
}

void LogDisplay::_present_hint() {
    if (!hint_label) return;
    String hint = page + 1 < (int)pages.size() ? "[E]  Next" : "[E]  Close";
    if (page > 0) hint = String("[Q]  Back        ") + hint;
    hint_label->set_text(hint);
    if (note_hint) note_hint->set_text(hint);
    if (computer_hint) computer_hint->set_text(hint);
}

void LogDisplay::_show_page() {
    if (!_has_nodes()) return;

    const story_text::Page &current = pages[page];
    title_label->set_text(current.title);
    // A speaker's name is already under their portrait.
    title_label->set_visible(!current.title.is_empty() && story_text::face_for(current.title).is_empty());
    body_label->set_text(current.body);
    portrait->set_face(current.face);

    wave->set_visible(current.wave >= 0.0f);
    if (current.wave >= 0.0f) {
        VoiceSignal signal;
        signal.glitch = current.wave;
        signal.gaps = story_text::gaps(current.body);
        signal.color = Portrait::color_of(current.face);
        wave->set_signal(signal);
    }
    _present_hint();
    const bool on_paper = current.look == story_text::LOOK_PAPER;
    const bool on_screen = current.look == story_text::LOOK_SCREEN;
    panel->set_visible(!on_paper && !on_screen);
    note->set_visible(on_paper);
    computer->set_visible(on_screen);

    TimelineController *tc = TimelineController::get_singleton();
    const bool old = tc && tc->get_timeline() != TIMELINE_PAST;
    if (on_paper) {
        note_title->set_text(current.title);
        _write_note(current, old);
        note_paper->set_old(old);
        note_paper->pop_up();
    } else if (on_screen) {
        computer_title->set_text(current.title);
        computer_body->set_text(current.body);
        computer_screen->set_old(old);
        computer_screen->turn_on(computer_body);
    }

    if (!open) {
        open = true;
        emit_signal("log_opened");
    }
    if (on_paper) emit_signal("note_moved", true);
    // Only the first time: going back does not replay a page's sound.
    if (page > furthest_page) {
        furthest_page = page;
        if (_showing_story()) emit_signal("story_page_shown", current.title, current.wave);
    }
}

void LogDisplay::close_log() {
    if (!open) return;
    open = false;
    pages.clear();
    page = 0;
    furthest_page = -1;
    first_story_page = -1;
    if (panel) {
        panel->hide();
    }
    if (note) {
        note->hide();
    }
    if (computer) {
        computer->hide();
    }
    emit_signal("log_closed");
}

bool LogDisplay::is_showing_note() const {
    return open && page < (int)pages.size() && pages[page].look == story_text::LOOK_PAPER;
}

bool LogDisplay::is_open() const {
    return open;
}

void LogDisplay::_on_timeline_changed(int timeline) {
    // Story text does not describe one time, so it stays up.
    if (_showing_story()) return;
    if (open) _next_page();
}

LogDisplay *LogDisplay::get_singleton() {
    Engine *engine = Engine::get_singleton();
    if (!engine->has_singleton("LogDisplay")) return nullptr;
    return Object::cast_to<LogDisplay>(engine->get_singleton("LogDisplay"));
}

void LogDisplay::present(const String &title, const String &body, story_text::Look look,
        const String &writers) {
    LogDisplay *display = get_singleton();
    if (display) {
        display->_show(title, body, look, writers);
    } else {
        UtilityFunctions::print("[", title, "] ", body);
    }
}
