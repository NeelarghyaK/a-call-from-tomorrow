#include "player.h"
#include <godot_cpp/variant/typed_array.hpp>
#include "log_display.h"
#include "work_bar.h"
#include "work_bar.h"
#include "story_card.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/property_tweener.hpp>
#include <godot_cpp/classes/tween.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

// How far (pixels) and how long (seconds) the view slides on a shift.
static const float SHIFT_NUDGE_PIXELS = 18.0f;
static const double SHIFT_NUDGE_SECONDS = 0.18;

Player::Player() : speed(200.0f), current_interactable(nullptr), interaction_label(nullptr) {}
Player::~Player() {}

void Player::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_speed", "speed"), &Player::set_speed);
    ClassDB::bind_method(D_METHOD("get_speed"), &Player::get_speed);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "speed"), "set_speed", "get_speed");

    ADD_SIGNAL(MethodInfo("work_started", PropertyInfo(Variant::STRING, "kind")));
    ClassDB::bind_method(D_METHOD("_on_area_entered", "area"), &Player::_on_area_entered);
    ClassDB::bind_method(D_METHOD("_on_area_exited", "area"), &Player::_on_area_exited);
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &Player::_on_timeline_changed);
    ClassDB::bind_method(D_METHOD("_on_log_visibility_changed"), &Player::_on_log_visibility_changed);
}

void Player::_ready() {
    Area2D *zone = get_node<Area2D>("InteractionZone");
    if (zone) {
        zone->connect("area_entered", Callable(this, "_on_area_entered"));
        zone->connect("area_exited", Callable(this, "_on_area_exited"));
    }

    camera = Object::cast_to<Camera2D>(get_node_or_null("Camera2D"));
    interaction_label = get_node<Label>("InteractionLabel");
    if (interaction_label) {
        interaction_label->hide();
    }

    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
    }

    LogDisplay *log = LogDisplay::get_singleton();
    if (log) {
        log->connect("log_opened", Callable(this, "_on_log_visibility_changed"));
        log->connect("log_closed", Callable(this, "_on_log_visibility_changed"));
    }

    StoryCard *card = StoryCard::get_singleton();
    if (card) {
        card->connect("card_opened", Callable(this, "_on_log_visibility_changed"));
        card->connect("card_closed", Callable(this, "_on_log_visibility_changed"));
    }
}

void Player::_physics_process(double delta) {
    // Reading pauses movement so the player cannot wander off mid-text.
    LogDisplay *log = LogDisplay::get_singleton();
    StoryCard *card = StoryCard::get_singleton();
    if ((log && log->is_open()) || (card && card->is_open()) || WorkBar::busy()) {
        set_velocity(Vector2());
        return;
    }

    Input *input = Input::get_singleton();
    Vector2 direction = input->get_vector("move_left", "move_right", "move_up", "move_down");
    set_velocity(direction * speed);
    move_and_slide();
}

void Player::_process(double delta) {
    if (WorkBar::busy()) return;

    if (Input::get_singleton()->is_action_just_pressed("back")) {
        StoryCard *card = StoryCard::get_singleton();
        LogDisplay *log = LogDisplay::get_singleton();
        if (card && card->is_open()) {
            card->go_back();
        } else if (log && log->is_open()) {
            log->go_back();
        }
        return;
    }
    if (!Input::get_singleton()->is_action_just_pressed("interact")) return;

    // One press does one thing: while a card or log is open, "interact"
    // closes it instead of re-triggering the object behind it.
    StoryCard *card = StoryCard::get_singleton();
    if (card && card->is_open()) {
        card->dismiss();
        return;
    }
    LogDisplay *log = LogDisplay::get_singleton();
    if (log && log->is_open()) {
        log->advance();
        return;
    }

    if (current_interactable) {
        // Read first: using a door can clear it.
        const String kind = current_interactable->get_class();
        current_interactable->interact();
        if (WorkBar::busy()) emit_signal("work_started", kind);
        // The interaction may have changed the object's state (e.g. solved).
        _refresh_prompt();
    }
}

void Player::_on_area_entered(Area2D *area) {
    Interactable *interactable = Object::cast_to<Interactable>(area);
    if (!interactable) return;

    if (current_interactable) {
        current_interactable->set_highlighted(false);
    }
    current_interactable = interactable;
    current_interactable->set_highlighted(true);
    _refresh_prompt();
}

void Player::_on_area_exited(Area2D *area) {
    Interactable *interactable = Object::cast_to<Interactable>(area);
    if (interactable && interactable == current_interactable) {
        current_interactable->set_highlighted(false);
        current_interactable = nullptr;

        // Something else may still be in reach (a door beside a crate that
        // has just been pushed away): fall back to the nearest of those.
        Area2D *zone = Object::cast_to<Area2D>(get_node_or_null("InteractionZone"));
        if (zone) {
            const TypedArray<Area2D> near = zone->get_overlapping_areas();
            float best = 0.0f;
            for (int64_t i = 0; i < near.size(); i++) {
                Interactable *other = Object::cast_to<Interactable>(near[i]);
                if (!other || other == interactable || other->is_queued_for_deletion()) continue;
                const float d = other->get_global_position().distance_squared_to(get_global_position());
                if (!current_interactable || d < best) {
                    current_interactable = other;
                    best = d;
                }
            }
        }
        if (current_interactable) {
            current_interactable->set_highlighted(true);
        }
        _refresh_prompt();
    }
}

void Player::_on_timeline_changed(int timeline) {
    // Deferred: signal handlers run in connection order, and objects in a room
    // loaded after the Player connected later than it did. Refreshing right
    // away would read their prompt before they have seen the new timeline.
    call_deferred("_on_log_visibility_changed");

    // The view jumps sideways and settles back, so the shift is felt as a
    // physical displacement and not only as a colour change.
    if (camera) {
        camera->set_offset(Vector2(SHIFT_NUDGE_PIXELS, 0.0f));
        Ref<Tween> tween = create_tween();
        tween->tween_property(camera, NodePath("offset"), Vector2(), SHIFT_NUDGE_SECONDS);
    }
}

void Player::_on_log_visibility_changed() {
    _refresh_prompt();
}

void Player::_refresh_prompt() {
    if (!interaction_label) return;

    LogDisplay *log = LogDisplay::get_singleton();
    StoryCard *card = StoryCard::get_singleton();
    bool log_open = (log && log->is_open()) || (card && card->is_open());
    if (!current_interactable || log_open || WorkBar::busy()) {
        interaction_label->hide();
        return;
    }
    interaction_label->set_text("[E]  " + current_interactable->get_prompt_text());
    interaction_label->show();
}

void Player::clear_interaction() {
    if (current_interactable) {
        current_interactable->set_highlighted(false);
    }
    current_interactable = nullptr;
    _refresh_prompt();
}

void Player::set_speed(float p_speed) {
    speed = p_speed;
}

float Player::get_speed() const {
    return speed;
}
