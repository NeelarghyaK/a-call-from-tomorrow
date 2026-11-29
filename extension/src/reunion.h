#pragma once
#include "interactable.h"
#include "timeline.h"
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// The last scene: Rin meets his mother. One spot in the Core Chamber that
// changes as the story goes on.
//   1. Nothing is here until `call_flag` is set (the call has been sent).
//      That gives the player one last shift, which leads straight to the Past.
//   2. In the Past, Mom is here. Using her plays `conversation`.
//   3. When it ends, time returns to the Present and `goodbye_flag` is set.
//      The photo she left is here until it is picked up (`photo_flag`).
// All progress is in GameState flags, so doors can wait for them.
class Reunion : public Interactable {
    GDCLASS(Reunion, Interactable)

private:
    StringName call_flag;
    StringName goodbye_flag;
    StringName photo_flag;
    String meeting_hint;  // on the HUD once the last shift has been used
    String conversation;
    String parting_text;  // shown back in the Present
    String photo_text;

    Timeline current_timeline = TIMELINE_PRESENT;
    Label *name_label = nullptr;
    bool talking = false;
    float time = 0.0f;
    float fade = 1.0f;

    bool _has(const StringName &flag) const;
    bool _mom_here() const;
    bool _photo_here() const;
    void _refresh();

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _exit_tree() override;
    void _process(double delta) override;
    void _draw() override;
    void interact() override;
    String get_prompt_text() const override;

    void _offer_last_shift();
    void _on_flag_set(const StringName &flag);
    void _on_timeline_changed(int timeline);
    void _on_log_closed();
    void _part();

    void set_call_flag(const StringName &p_flag);
    StringName get_call_flag() const;
    void set_goodbye_flag(const StringName &p_flag);
    StringName get_goodbye_flag() const;
    void set_photo_flag(const StringName &p_flag);
    StringName get_photo_flag() const;
    void set_meeting_hint(const String &p_text);
    String get_meeting_hint() const;
    void set_conversation(const String &p_text);
    String get_conversation() const;
    void set_parting_text(const String &p_text);
    String get_parting_text() const;
    void set_photo_text(const String &p_text);
    String get_photo_text() const;
};

} // namespace godot
