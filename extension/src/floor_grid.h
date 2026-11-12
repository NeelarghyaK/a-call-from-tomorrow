#pragma once
#include <godot_cpp/classes/node2d.hpp>

namespace godot {

// Draws a faint grid of floor tiles, centred on its own position.
// Purely decorative. It exists so rooms read as a floor and not a flat
// colour, without needing any image files.
class FloorGrid : public Node2D {
    GDCLASS(FloorGrid, Node2D)

private:
    Vector2 size = Vector2(776, 476);
    float cell = 48.0f;
    Color line_color = Color(1.0f, 1.0f, 1.0f, 0.05f);

protected:
    static void _bind_methods();

public:
    void _draw() override;

    void set_size(const Vector2 &p_size);
    Vector2 get_size() const;
    void set_cell(float p_cell);
    float get_cell() const;
    void set_line_color(const Color &p_color);
    Color get_line_color() const;
};

} // namespace godot
