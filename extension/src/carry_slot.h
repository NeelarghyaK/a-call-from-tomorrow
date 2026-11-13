#pragma once
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// The inventory: a framed slot on the HUD that always shows what the player
// is carrying, as a picture and a name, or says that their hands are empty.
// The player can hold one item, so there is one slot. It only reads carry
// state; it never changes it.
//
// Expects a child Label named "ItemName" for the text.
class CarrySlot : public Control {
    GDCLASS(CarrySlot, Control)

private:
    Label *item_name = nullptr;
    void _refresh();

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _draw() override;
    void _on_value_changed(const StringName &key);
};

} // namespace godot
