#include "interactable.h"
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
