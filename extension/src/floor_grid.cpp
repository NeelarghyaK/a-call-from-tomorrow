#include "floor_grid.h"
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void FloorGrid::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_size", "size"), &FloorGrid::set_size);
    ClassDB::bind_method(D_METHOD("get_size"), &FloorGrid::get_size);
    ClassDB::bind_method(D_METHOD("set_cell", "cell"), &FloorGrid::set_cell);
    ClassDB::bind_method(D_METHOD("get_cell"), &FloorGrid::get_cell);
    ClassDB::bind_method(D_METHOD("set_line_color", "color"), &FloorGrid::set_line_color);
    ClassDB::bind_method(D_METHOD("get_line_color"), &FloorGrid::get_line_color);

    ADD_PROPERTY(PropertyInfo(Variant::VECTOR2, "size"), "set_size", "get_size");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "cell"), "set_cell", "get_cell");
    ADD_PROPERTY(PropertyInfo(Variant::COLOR, "line_color"), "set_line_color", "get_line_color");
}

void FloorGrid::_draw() {
    if (cell < 4.0f) return;  // guard against a zero or tiny cell freezing the loop

    const Vector2 half = size * 0.5f;
    // Lines are laid out from the centre so the pattern is symmetrical.
    for (float x = 0.0f; x <= half.x; x += cell) {
        draw_line(Vector2(x, -half.y), Vector2(x, half.y), line_color, 1.0f);
        if (x > 0.0f) {
            draw_line(Vector2(-x, -half.y), Vector2(-x, half.y), line_color, 1.0f);
        }
    }
    for (float y = 0.0f; y <= half.y; y += cell) {
        draw_line(Vector2(-half.x, y), Vector2(half.x, y), line_color, 1.0f);
        if (y > 0.0f) {
            draw_line(Vector2(-half.x, -y), Vector2(half.x, -y), line_color, 1.0f);
        }
    }
}

void FloorGrid::set_size(const Vector2 &p_size) { size = p_size; queue_redraw(); }
Vector2 FloorGrid::get_size() const { return size; }
void FloorGrid::set_cell(float p_cell) { cell = p_cell; queue_redraw(); }
float FloorGrid::get_cell() const { return cell; }
void FloorGrid::set_line_color(const Color &p_color) { line_color = p_color; queue_redraw(); }
Color FloorGrid::get_line_color() const { return line_color; }
