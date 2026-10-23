#include "player.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

Player::Player() : speed(200.0f), current_interactable(nullptr), interaction_label(nullptr) {}
Player::~Player() {}

void Player::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_speed", "speed"), &Player::set_speed);
    ClassDB::bind_method(D_METHOD("get_speed"), &Player::get_speed);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "speed"), "set_speed", "get_speed");

    ClassDB::bind_method(D_METHOD("_on_area_entered", "area"), &Player::_on_area_entered);
    ClassDB::bind_method(D_METHOD("_on_area_exited", "area"), &Player::_on_area_exited);
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &Player::_on_timeline_changed);
}

void Player::_ready() {
    Area2D *zone = get_node<Area2D>("InteractionZone");
    if (zone) {
        zone->connect("area_entered", Callable(this, "_on_area_entered"));
        zone->connect("area_exited", Callable(this, "_on_area_exited"));
    }

    interaction_label = get_node<Label>("InteractionLabel");
    if (interaction_label) {
        interaction_label->hide();
    }

    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
    }
}

void Player::_physics_process(double delta) {
    Input *input = Input::get_singleton();
    Vector2 direction = input->get_vector("move_left", "move_right", "move_up", "move_down");
    set_velocity(direction * speed);
    move_and_slide();
}

void Player::_process(double delta) {
    if (current_interactable == nullptr) return;

    if (Input::get_singleton()->is_action_just_pressed("interact")) {
        current_interactable->interact();
    }
}

void Player::_on_area_entered(Area2D *area) {
    Interactable *interactable = Object::cast_to<Interactable>(area);
    if (!interactable) return;

    current_interactable = interactable;
    if (interaction_label) {
        interaction_label->set_text("[E]  " + interactable->get_prompt_text());
        interaction_label->show();
    }
}

void Player::_on_area_exited(Area2D *area) {
    Interactable *interactable = Object::cast_to<Interactable>(area);
    if (interactable && interactable == current_interactable) {
        current_interactable = nullptr;
        if (interaction_label) {
            interaction_label->hide();
        }
    }
}

void Player::_on_timeline_changed(int timeline) {
    if (current_interactable && interaction_label) {
        interaction_label->set_text("[E]  " + current_interactable->get_prompt_text());
    }
}

void Player::set_speed(float p_speed) {
    speed = p_speed;
}

float Player::get_speed() const {
    return speed;
}
