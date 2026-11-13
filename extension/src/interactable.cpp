#include "interactable.h"
#include "work_bar.h"
#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

Interactable::Interactable() {}
Interactable::~Interactable() {}

void Interactable::_bind_methods() {
    ClassDB::bind_method(D_METHOD("interact"), &Interactable::interact);
    ClassDB::bind_method(D_METHOD("get_prompt_text"), &Interactable::get_prompt_text);

    ClassDB::bind_method(D_METHOD("_work_done"), &Interactable::_work_done);
    ClassDB::bind_method(D_METHOD("set_art", "art"), &Interactable::set_art);
    ClassDB::bind_method(D_METHOD("get_art"), &Interactable::get_art);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "art"), "set_art", "get_art");
}

void Interactable::interact() {}

String Interactable::get_prompt_text() const {
    return "Interact";
}

void Interactable::set_highlighted(bool p_on) {
    CanvasItem *highlight = Object::cast_to<CanvasItem>(get_node_or_null("Highlight"));
    if (highlight) {
        highlight->set_visible(p_on);
    }
}

Art *Interactable::_find_art(const String &node_name) {
    Art *node = Object::cast_to<Art>(get_node_or_null(node_name));
    if (node && !art.is_empty()) {
        node->set_kind(art);
    }
    return node;
}

void Interactable::set_art(const String &p_art) { art = p_art; }
String Interactable::get_art() const { return art; }

void Interactable::_begin_work(const String &caption, double seconds, Art *picture) {
    WorkBar::start(this, caption, seconds, Callable(this, "_work_done"), picture);
}

void Interactable::_work_done() {
    _finish_work();
}

void Interactable::_finish_work() {}
