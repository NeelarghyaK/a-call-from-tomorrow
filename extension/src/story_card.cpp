#include "story_card.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void StoryCard::_bind_methods() {
    ClassDB::bind_method(D_METHOD("show_card", "title", "body", "restart_after"), &StoryCard::show_card);
    ClassDB::bind_method(D_METHOD("show_ending", "title", "body"), &StoryCard::show_ending);
    ClassDB::bind_method(D_METHOD("dismiss"), &StoryCard::dismiss);
    ClassDB::bind_method(D_METHOD("is_open"), &StoryCard::is_open);

    ClassDB::bind_method(D_METHOD("set_intro_title", "text"), &StoryCard::set_intro_title);
    ClassDB::bind_method(D_METHOD("get_intro_title"), &StoryCard::get_intro_title);
    ClassDB::bind_method(D_METHOD("set_intro_body", "text"), &StoryCard::set_intro_body);
    ClassDB::bind_method(D_METHOD("get_intro_body"), &StoryCard::get_intro_body);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "intro_title"), "set_intro_title", "get_intro_title");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "intro_body", PROPERTY_HINT_MULTILINE_TEXT),
        "set_intro_body", "get_intro_body");

    ADD_SIGNAL(MethodInfo("card_opened"));
    ADD_SIGNAL(MethodInfo("card_closed"));
}

void StoryCard::_enter_tree() {
    Engine::get_singleton()->register_singleton("StoryCard", this);
}

void StoryCard::_exit_tree() {
    if (Engine::get_singleton()->has_singleton("StoryCard")) {
        Engine::get_singleton()->unregister_singleton("StoryCard");
    }
}

void StoryCard::_ready() {
    root = Object::cast_to<Control>(get_node_or_null("Root"));
    title_label = Object::cast_to<Label>(get_node_or_null("Root/Center/VBox/TitleLabel"));
    body_label = Object::cast_to<Label>(get_node_or_null("Root/Center/VBox/BodyLabel"));

    if (!root || !title_label || !body_label) {
        UtilityFunctions::push_error("[StoryCard] Missing Root/TitleLabel/BodyLabel child nodes.");
        return;
    }
    root->hide();

    // The game opens on the intro card, if one is set.
    if (!intro_body.is_empty()) {
        PackedStringArray pages = intro_body.split("\n---\n");
        show_card(intro_title, pages[0], false);
        pages.remove_at(0);
        pending_pages = pages;
    }
}

void StoryCard::show_card(const String &title, const String &body, bool restart_after) {
    if (!root || !title_label || !body_label) return;

    title_label->set_text(title);
    title_label->set_visible(!title.is_empty());
    body_label->set_text(body);
    restart_on_dismiss = restart_after;
    root->show();

    if (!open) {
        open = true;
        emit_signal("card_opened");
    }
}

void StoryCard::show_ending(const String &title, const String &body) {
    String text = body;
    if (Engine::get_singleton()->has_singleton("TimelineController")) {
        TimelineController *tc = TimelineController::get_singleton();
        if (tc) {
            text += String("\n\nShifts taken: ") + String::num_int64(tc->get_total_shifts());
        }
    }
    show_card(title, text, true);
}

void StoryCard::dismiss() {
    if (!open) return;

    // More pages queued: turn the page instead of closing.
    if (!pending_pages.is_empty()) {
        String next = pending_pages[0];
        pending_pages.remove_at(0);
        show_card(String(), next, false);
        return;
    }
    open = false;
    if (root) {
        root->hide();
    }
    emit_signal("card_closed");

    if (restart_on_dismiss) {
        restart_on_dismiss = false;
        // Deferred: we are inside the Player's _process; reloading the scene
        // right now would free the node that is calling us.
        SceneTree *tree = get_tree();
        if (tree) {
            tree->call_deferred("reload_current_scene");
        }
    }
}

bool StoryCard::is_open() const {
    return open;
}

void StoryCard::set_intro_title(const String &p_text) { intro_title = p_text; }
String StoryCard::get_intro_title() const { return intro_title; }
void StoryCard::set_intro_body(const String &p_text) { intro_body = p_text; }
String StoryCard::get_intro_body() const { return intro_body; }

StoryCard *StoryCard::get_singleton() {
    Engine *engine = Engine::get_singleton();
    if (!engine->has_singleton("StoryCard")) return nullptr;
    return Object::cast_to<StoryCard>(engine->get_singleton("StoryCard"));
}
