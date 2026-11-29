#pragma once
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// The picture of the player: a person who turns to face the way they walk,
// swings their arms and legs while moving, and holds whatever is carried.
// It reads the parent body's velocity; it never moves anything itself.
class PlayerFigure : public Node2D {
    GDCLASS(PlayerFigure, Node2D)

private:
    int facing = 0;      // 0 down, 1 up, 2 left, 3 right
    float phase = 0.0f;  // walk cycle, radians
    float time = 0.0f;   // seconds, for idle motion

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _process(double delta) override;
    void _draw() override;

    void _on_value_changed(const StringName &key);
};

} // namespace godot
