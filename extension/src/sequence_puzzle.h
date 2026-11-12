#pragma once
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// Puzzle rule: a set of named steps must be submitted in one exact order.
// This node holds only the rule and its progress. It has no visuals and does
// not care what submits the steps (relays, levers, ...), so the logic stays
// separate from presentation. Solving sets `puzzle_id` in GameState.
class SequencePuzzle : public Node {
    GDCLASS(SequencePuzzle, Node)

public:
    enum Result {
        RESULT_ACCEPTED,       // correct next step, more remain
        RESULT_SOLVED,         // correct final step
        RESULT_REJECTED,       // wrong step: progress was reset
        RESULT_ALREADY_ACTIVE  // step already done (or puzzle already solved)
    };

private:
    StringName puzzle_id;
    PackedStringArray sequence;
    int progress = 0;  // number of steps completed so far
    bool solved = false;

protected:
    static void _bind_methods();

public:
    void _enter_tree() override;

    Result submit(const String &step_id);

    bool is_step_active(const String &step_id) const;
    bool is_solved() const;
    int get_progress() const;
    int get_step_count() const;

    void set_puzzle_id(const StringName &p_id);
    StringName get_puzzle_id() const;
    void set_sequence(const PackedStringArray &p_sequence);
    PackedStringArray get_sequence() const;
};

} // namespace godot
