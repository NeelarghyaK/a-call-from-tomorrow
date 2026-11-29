#pragma once
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

// A framed picture of whoever is speaking, with their name under it.
// Faces: "rin", "mom", "hale" (Mom, under her crew name) and "unknown", a
// dark outline for a voice nobody can place. Any other face hides it.
class Portrait : public Control {
    GDCLASS(Portrait, Control)

private:
    String face;
    float time = 0.0f;

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _process(double delta) override;
    void _draw() override;

    void set_face(const String &p_face);
    String get_face() const;

    // The name and colour that go with a face.
    static String name_of(const String &face);
    static Color color_of(const String &face);
};

} // namespace godot
