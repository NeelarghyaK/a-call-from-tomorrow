#include "player_figure.h"
#include "art.h"
#include "carry.h"
#include "work_bar.h"
#include "game_state.h"
#include <godot_cpp/classes/character_body2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>

using namespace godot;

// Steps per second of walking, as radians of the walk cycle.
static const float WALK_RATE = 12.0f;

void PlayerFigure::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_value_changed", "key"), &PlayerFigure::_on_value_changed);
    ADD_SIGNAL(MethodInfo("stepped"));
}

void PlayerFigure::_ready() {
    GameState *gs = GameState::get_singleton();
    if (gs) {
        gs->connect("value_changed", Callable(this, "_on_value_changed"));
    }
}

void PlayerFigure::_process(double delta) {
    CharacterBody2D *body = Object::cast_to<CharacterBody2D>(get_parent());
    if (!body) return;

    time += (float)delta;
    queue_redraw();  // the figure breathes and blinks even when standing still

    const Vector2 v = body->get_velocity();
    if (v.length_squared() < 1.0f) {
        phase = 0.0f;
        return;
    }

    if (Math::abs(v.x) > Math::abs(v.y)) {
        facing = v.x < 0.0f ? 2 : 3;
    } else {
        facing = v.y < 0.0f ? 1 : 0;
    }
    // A foot lands each time the legs are furthest apart.
    const float pi = (float)Math::PI;
    const float half = pi * 0.5f;
    const int steps_before = (int)((phase + half) / pi);
    phase += (float)delta * WALK_RATE;
    if ((int)((phase + half) / pi) > steps_before) emit_signal("stepped");
}

void PlayerFigure::_draw() {
    art::draw_person(this, facing, phase, time, WorkBar::busy());

    // The carried item is held out to one side, small, so it is always clear
    // that it travels with the player.
    if (carry::is_holding() && !WorkBar::busy()) {
        const float x = facing == 2 ? -15.0f : 15.0f;
        draw_set_transform(Vector2(x, -2.0f), 0.0f, Vector2(0.6f, 0.6f));
        art::draw(this, carry::held_item(), Color(1, 1, 1, 1), false);
        draw_set_transform(Vector2(), 0.0f, Vector2(1.0f, 1.0f));
    }
}

void PlayerFigure::_on_value_changed(const StringName &key) {
    queue_redraw();
}
