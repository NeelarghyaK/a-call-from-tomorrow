#pragma once
#include "timeline.h"
#include <godot_cpp/classes/node2d.hpp>

namespace godot {

// The look of a room, drawn over its plain floor and walls: worn tiles, wall
// panels, shadows, ceiling lamps, and the marks each time leaves behind.
//   Past     lamps lit and warm, floor clean.
//   Present  lamps dead, floor cracked and littered.
//   Future   the cracks glow, shards of floor drift upward, the air ripples.
// The cracks are in the same places in the Present and the Future, so the
// player can see that it is the same room. Purely decoration: nothing here
// can be touched and no puzzle depends on it.
class Backdrop : public Node2D {
    GDCLASS(Backdrop, Node2D)

private:
    Vector2 size = Vector2(776, 476);  // the walkable floor
    int seed = 1;                      // different per room, so rooms differ
    Timeline timeline = TIMELINE_PRESENT;
    float time = 0.0f;

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _process(double delta) override;
    void _draw() override;
    void _on_timeline_changed(int p_timeline);

    void set_size(const Vector2 &p_size);
    Vector2 get_size() const;
    void set_seed(int p_seed);
    int get_seed() const;
};

// A piece of furniture or equipment that is only there to be looked at: a
// plant, a crate, a bank of machines. Like the Backdrop it changes with the
// time, and it has no name label, which is how the player tells it apart
// from the things that can be used.
class Decor : public Node2D {
    GDCLASS(Decor, Node2D)

private:
    String kind;
    Timeline timeline = TIMELINE_PRESENT;
    float time = 0.0f;

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _process(double delta) override;
    void _draw() override;
    void _on_timeline_changed(int p_timeline);

    void set_kind(const String &p_kind);
    String get_kind() const;
};

} // namespace godot
