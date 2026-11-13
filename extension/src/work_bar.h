#pragma once
#include "art.h"
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/variant/callable.hpp>

namespace godot {

// A short "working..." moment: a caption and a bar that fills above an
// object, after which something happens (a door unlocks, a machine starts).
// While any bar is on screen the player cannot move, use things or shift, so
// the outcome can never be interrupted halfway.
//
// Create one with WorkBar::start(); it removes itself when it finishes.
class WorkBar : public Node2D {
    GDCLASS(WorkBar, Node2D)

private:
    static int active_count;

    double duration = 1.0;
    double elapsed = 0.0;
    Callable on_done;
    Art *picture = nullptr;  // optional: its `level` follows the bar

protected:
    static void _bind_methods();

public:
    // `picture` may be null. `on_done` is called once, when the bar is full.
    static void start(Node2D *owner, const String &caption, double seconds,
        const Callable &on_done, Art *picture = nullptr);

    // True while any bar is running anywhere.
    static bool busy();

    void _enter_tree() override;
    void _exit_tree() override;
    void _process(double delta) override;
    void _draw() override;
};

} // namespace godot
