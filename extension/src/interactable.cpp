#include "interactable.h"
#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

Interactable::Interactable() {}
Interactable::~Interactable() {}

void Interactable::_bind_methods() {
    ClassDB::bind_method(D_METHOD("interact"), &Interactable::interact);
    ClassDB::bind_method(D_METHOD("get_prompt_text"), &Interactable::get_prompt_text);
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
