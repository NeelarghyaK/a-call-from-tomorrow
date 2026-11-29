#include "log_display.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void LogDisplay::_bind_methods() {
    ClassDB::bind_method(D_METHOD("show_log", "title", "body"), &LogDisplay::show_log);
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
    ADD_SIGNAL(MethodInfo("page_turned", PropertyInfo(Variant::BOOL, "back")));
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

    if (!panel || !title_label || !body_label || !portrait || !wave) {
        UtilityFunctions::push_error("[LogDisplay] Missing child nodes.");
        return;
    }
    panel->hide();

    // Text on screen describes one timeline state; once the state changes it
    // is stale, so close rather than show a PAST log over a FUTURE room.
    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
    }
}

void LogDisplay::show_log(const String &title, const String &body) {
    // Never cut a story short: this text follows it.
    if (holds_shift()) {
        _add_log(title, body);
        _present_hint();
        return;
    }
    pages.clear();
    furthest_page = -1;
    page = 0;
    _add_log(title, body);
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
    emit_signal("page_turned", false);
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
    emit_signal("page_turned", true);
    page--;
    _show_page();
}

bool LogDisplay::holds_shift() const {
    return first_story_page >= 0;
}

bool LogDisplay::_showing_story() const {
    return first_story_page >= 0 && page >= first_story_page;
}

void LogDisplay::_add_log(const String &title, const String &body) {
    // Not parsed: a log is shown exactly as it is written.
    story_text::Page log;
    log.title = title;
    log.body = body;
    pages.push_back(log);
}

void LogDisplay::_present_hint() {
    if (!hint_label) return;
    String hint = page + 1 < (int)pages.size() ? "[E]  Next" : "[E]  Close";
    if (page > 0) hint = String("[Q]  Back        ") + hint;
    hint_label->set_text(hint);
}

void LogDisplay::_show_page() {
    if (!panel || !title_label || !body_label || !portrait || !wave) return;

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
    panel->show();

    if (!open) {
        open = true;
        emit_signal("log_opened");
    }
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
    emit_signal("log_closed");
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

void LogDisplay::present(const String &title, const String &body) {
    LogDisplay *display = get_singleton();
    if (display) {
        display->show_log(title, body);
    } else {
        UtilityFunctions::print("[", title, "] ", body);
    }
}
