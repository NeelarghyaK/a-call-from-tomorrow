#include "carry_slot.h"
#include "art.h"
#include "carry.h"
#include "game_state.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/rect2.hpp>

using namespace godot;

static const Color FRAME(0.0f, 0.8f, 0.8f, 0.7f);
static const Color BACK(0.04f, 0.06f, 0.09f, 0.92f);
static const Color WELL(0.1f, 0.13f, 0.18f, 1.0f);
static const Color HELD_TEXT(1.0f, 0.86f, 0.3f, 1.0f);
static const Color EMPTY_TEXT(0.62f, 0.7f, 0.75f, 1.0f);

void CarrySlot::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_value_changed", "key"), &CarrySlot::_on_value_changed);
}

void CarrySlot::_ready() {
    item_name = Object::cast_to<Label>(get_node_or_null("ItemName"));
    GameState *gs = GameState::get_singleton();
    if (gs) {
        gs->connect("value_changed", Callable(this, "_on_value_changed"));
    }
    _refresh();
}

void CarrySlot::_on_value_changed(const StringName &key) {
    _refresh();
}

void CarrySlot::_refresh() {
    if (item_name) {
        const bool holding = carry::is_holding();
        item_name->set_text(holding ? carry::held_name().to_upper() : String("NOTHING"));
        item_name->add_theme_color_override("font_color", holding ? HELD_TEXT : EMPTY_TEXT);
    }
    queue_redraw();
}

void CarrySlot::_draw() {
    const Vector2 size = get_size();
    draw_rect(Rect2(Vector2(), size), BACK);
    draw_rect(Rect2(Vector2(), size), FRAME, false, 2.0f);

    // The square well in the middle holds the picture of the item.
    const float well = 72.0f;
    const Vector2 corner((size.x - well) * 0.5f, 30.0f);
    draw_rect(Rect2(corner, Vector2(well, well)), WELL);
    draw_rect(Rect2(corner, Vector2(well, well)), carry::is_holding() ? HELD_TEXT : FRAME, false, 1.5f);

    if (carry::is_holding()) {
        const float scale = well / 34.0f;
        draw_set_transform(corner + Vector2(well, well) * 0.5f, 0.0f, Vector2(scale, scale));
        art::draw(this, carry::held_item(), Color(1, 1, 1, 1), false);
        draw_set_transform(Vector2(), 0.0f, Vector2(1.0f, 1.0f));
    }
}
