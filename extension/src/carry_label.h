#pragma once
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// HUD line that shows what the player is carrying, and hides when their
// hands are empty. It only reads carry state; it never changes it.
class CarryLabel : public Label {
    GDCLASS(CarryLabel, Label)

private:
    void _refresh();

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _on_value_changed(const StringName &key);
};

} // namespace godot
