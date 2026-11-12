#include "sequence_puzzle.h"
#include "game_state.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void SequencePuzzle::_bind_methods() {
    ClassDB::bind_method(D_METHOD("is_step_active", "step_id"), &SequencePuzzle::is_step_active);
    ClassDB::bind_method(D_METHOD("is_solved"), &SequencePuzzle::is_solved);
    ClassDB::bind_method(D_METHOD("get_progress"), &SequencePuzzle::get_progress);
    ClassDB::bind_method(D_METHOD("get_step_count"), &SequencePuzzle::get_step_count);

    ClassDB::bind_method(D_METHOD("set_puzzle_id", "id"), &SequencePuzzle::set_puzzle_id);
    ClassDB::bind_method(D_METHOD("get_puzzle_id"), &SequencePuzzle::get_puzzle_id);
    ClassDB::bind_method(D_METHOD("set_sequence", "sequence"), &SequencePuzzle::set_sequence);
    ClassDB::bind_method(D_METHOD("get_sequence"), &SequencePuzzle::get_sequence);

    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "puzzle_id"), "set_puzzle_id", "get_puzzle_id");
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "sequence"), "set_sequence", "get_sequence");

    // Emitted whenever progress changes (step accepted, reset, or solved).
    ADD_SIGNAL(MethodInfo("state_changed"));
    ADD_SIGNAL(MethodInfo("puzzle_solved"));
}

void SequencePuzzle::_enter_tree() {
    // Restore here rather than in _ready(): every node's _enter_tree() runs
    // before any sibling's _ready(), so switches that query us in their
    // _ready() always see the restored state regardless of node order.
    if (puzzle_id.is_empty()) {
        UtilityFunctions::push_error("[SequencePuzzle] puzzle_id is not set on ", get_name());
    }
    if (sequence.is_empty()) {
        UtilityFunctions::push_error("[SequencePuzzle] sequence is empty on ", get_name());
    }

    GameState *gs = GameState::get_singleton();
    if (gs && !puzzle_id.is_empty() && gs->has_flag(puzzle_id)) {
        solved = true;
        progress = (int)sequence.size();
    }
}

SequencePuzzle::Result SequencePuzzle::submit(const String &step_id) {
    if (solved || is_step_active(step_id)) {
        return RESULT_ALREADY_ACTIVE;
    }

    if (progress >= sequence.size() || sequence[progress] != step_id) {
        progress = 0;
        emit_signal("state_changed");
        return RESULT_REJECTED;
    }

    progress++;
    if (progress < sequence.size()) {
        emit_signal("state_changed");
        return RESULT_ACCEPTED;
    }

    solved = true;
    UtilityFunctions::print("[SequencePuzzle] Puzzle solved: ", puzzle_id);
    if (GameState *gs = GameState::get_singleton()) {
        gs->set_flag(puzzle_id);
    }
    emit_signal("state_changed");
    emit_signal("puzzle_solved");
    return RESULT_SOLVED;
}

bool SequencePuzzle::is_step_active(const String &step_id) const {
    int64_t index = sequence.find(step_id);
    return index >= 0 && index < progress;
}

bool SequencePuzzle::is_solved() const { return solved; }
int SequencePuzzle::get_progress() const { return progress; }
int SequencePuzzle::get_step_count() const { return (int)sequence.size(); }

void SequencePuzzle::set_puzzle_id(const StringName &p_id) { puzzle_id = p_id; }
StringName SequencePuzzle::get_puzzle_id() const { return puzzle_id; }
void SequencePuzzle::set_sequence(const PackedStringArray &p_sequence) { sequence = p_sequence; }
PackedStringArray SequencePuzzle::get_sequence() const { return sequence; }
