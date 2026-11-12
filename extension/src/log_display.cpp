#include "log_display.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void LogDisplay::_bind_methods() {
    ClassDB::bind_method(D_METHOD("show_log", "title", "body"), &LogDisplay::show_log);
    ClassDB::bind_method(D_METHOD("close_log"), &LogDisplay::close_log);
    ClassDB::bind_method(D_METHOD("is_open"), &LogDisplay::is_open);
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &LogDisplay::_on_timeline_changed);

    ADD_SIGNAL(MethodInfo("log_opened"));
    ADD_SIGNAL(MethodInfo("log_closed"));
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
    title_label = Object::cast_to<Label>(get_node_or_null("Panel/Margin/VBox/TitleLabel"));
    body_label = Object::cast_to<Label>(get_node_or_null("Panel/Margin/VBox/BodyLabel"));

    if (!panel || !title_label || !body_label) {
        UtilityFunctions::push_error("[LogDisplay] Missing Panel/TitleLabel/BodyLabel child nodes.");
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
    if (!panel || !title_label || !body_label) return;

    title_label->set_text(title);
    title_label->set_visible(!title.is_empty());
    body_label->set_text(body);
    panel->show();

    if (!open) {
        open = true;
        emit_signal("log_opened");
    }
}

void LogDisplay::close_log() {
    if (!open) return;
    open = false;
    if (panel) {
        panel->hide();
    }
    emit_signal("log_closed");
}

bool LogDisplay::is_open() const {
    return open;
}

void LogDisplay::_on_timeline_changed(int timeline) {
    close_log();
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
