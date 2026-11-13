#pragma once
#include "interactable.h"
#include "timeline.h"
#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// A place that takes one specific carried item (a card reader, a lens mount).
// It only accepts the item in the times marked "active". Filling it uses the
// item up and sets `fill_flag` in GameState, which is how other objects (a
// locked Pickup, an Activator, a Door) find out.
class ItemSocket : public Interactable {
    GDCLASS(ItemSocket, Interactable)

private:
    String accepts_item;   // item id
    String slot_name;      // e.g. "Lens Mount"
    StringName fill_flag;
    StringName required_flag;   // if set, the socket does nothing until GameState has it
    String unpowered_message;
    String empty_message;  // active, nothing suitable carried
    String fill_message;   // the moment the item goes in
    String filled_message; // afterwards

    bool active_in[TIMELINE_COUNT] = { false, false, false };
    String inactive_message[TIMELINE_COUNT];

    Timeline current_timeline = TIMELINE_PRESENT;
    Art *slot_visual = nullptr;
    CanvasItem *filled_visual = nullptr;
    Label *name_label = nullptr;

    bool _is_filled() const;
    bool _is_powered() const;
    void _update_visual();
    void _finish_work() override;

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void interact() override;
    String get_prompt_text() const override;

    void _on_timeline_changed(int timeline);
    void _on_flag_set(const StringName &flag);

    void set_accepts_item(const String &p_id);
    String get_accepts_item() const;
    void set_slot_name(const String &p_name);
    String get_slot_name() const;
    void set_fill_flag(const StringName &p_flag);
    StringName get_fill_flag() const;
    void set_required_flag(const StringName &p_flag);
    StringName get_required_flag() const;
    void set_unpowered_message(const String &p_message);
    String get_unpowered_message() const;
    void set_empty_message(const String &p_message);
    String get_empty_message() const;
    void set_fill_message(const String &p_message);
    String get_fill_message() const;
    void set_filled_message(const String &p_message);
    String get_filled_message() const;

    void set_active_in(int timeline, bool p_active);
    bool get_active_in(int timeline) const;
    void set_inactive_message(int timeline, const String &p_message);
    String get_inactive_message(int timeline) const;
};

} // namespace godot
