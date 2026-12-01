#pragma once
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/tween.hpp>

namespace godot {

// The computer a log is read on. It draws the monitor, and LogDisplay puts the
// words on it. In the Past it is clean. In the Present and the Future, thirty
// years later, it is rusty and cracked, and its picture is dimmer.
//
// Nothing on it flashes quickly, so it is comfortable to look at.
class ComputerScreen : public Control {
    GDCLASS(ComputerScreen, Control)

private:
    bool old = false;
    float time = 0.0f;
    Ref<Tween> tween;

protected:
    static void _bind_methods();

public:
    void _process(double delta) override;
    void _draw() override;

    void set_old(bool p_old);
    bool is_old() const;
    // Plays the picture opening out from a line, and `text` being typed.
    void turn_on(Label *text);
};

} // namespace godot
