#pragma once
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/tween.hpp>

namespace godot {

// The sheet of paper a note is read on. It only draws the paper: LogDisplay
// puts the words on it. In the Past it is new. In the Present and the Future,
// thirty years later, it is yellow, stained and creased.
class NotePaper : public Control {
    GDCLASS(NotePaper, Control)

private:
    bool old = false;
    Ref<Tween> tween;

protected:
    static void _bind_methods();

public:
    void _draw() override;

    void set_old(bool p_old);
    bool is_old() const;
    // Plays the paper being picked up and held out to read.
    void pop_up();
};

} // namespace godot
