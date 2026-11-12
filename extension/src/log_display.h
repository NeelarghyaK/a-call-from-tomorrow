#pragma once
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/label.hpp>

namespace godot {

// Screen-space reader for terminal logs and short interaction feedback.
// Lives in main.tscn (outside any room) and registers as an Engine singleton,
// so room objects can show text without knowing anything about the UI nodes.
// It only presents text: what the text says is decided by the caller.
class LogDisplay : public CanvasLayer {
    GDCLASS(LogDisplay, CanvasLayer)

private:
    Control *panel = nullptr;
    Label *title_label = nullptr;
    Label *body_label = nullptr;
    bool open = false;

protected:
    static void _bind_methods();

public:
    void _enter_tree() override;
    void _exit_tree() override;
    void _ready() override;

    void show_log(const String &title, const String &body);
    void close_log();
    bool is_open() const;

    void _on_timeline_changed(int timeline);

    static LogDisplay *get_singleton();

    // Convenience for gameplay objects: shows the text on screen, or falls
    // back to the console if no LogDisplay exists (e.g. a room run with F6).
    static void present(const String &title, const String &body);
};

} // namespace godot
