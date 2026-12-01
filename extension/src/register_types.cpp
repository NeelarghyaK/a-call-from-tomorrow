#include "register_types.h"
#include "interactable.h"
#include "player.h"
#include "terminal.h"
#include "timeline_controller.h"
#include "temporal_object.h"
#include "access_panel.h"
#include "game_state.h"
#include "room_manager.h"
#include "door.h"
#include "log_display.h"
#include "computer_screen.h"
#include "note_paper.h"
#include "sequence_puzzle.h"
#include "relay_switch.h"
#include "temporal_visual.h"
#include "power_junction.h"
#include "generator.h"
#include "shift_tint.h"
#include "pickup.h"
#include "item_socket.h"
#include "activator.h"
#include "art.h"
#include "crate_room.h"
#include "backdrop.h"
#include "work_bar.h"
#include "carry_slot.h"
#include "player_figure.h"
#include "story_card.h"
#include "story_moment.h"
#include "story_scene.h"
#include "portrait.h"
#include "voice_wave.h"
#include "reunion.h"
#include "sound_test.h"
#include "test_menu.h"
#include "shift_limit.h"
#include "ending_trigger.h"
#include "room_label.h"
#include "goal_label.h"
#include "floor_grid.h"
#include "sound_board.h"
#include <gdextension_interface.h>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/classes/input_map.hpp>
#include <godot_cpp/classes/input_event_key.hpp>

using namespace godot;

// Registers an action and its key bindings only if not already present.
// Godot 4.7.x reformats project.godot with multiline arrays that its own
// config parser fails to read back, silently dropping all custom actions.
// Defining them here guarantees they exist regardless of project.godot state.
static void ensure_input_action(InputMap *imap, const char *name,
                                 std::initializer_list<Key> physical_keycodes)
{
    if (imap->has_action(name)) return;
    imap->add_action(name, 0.5f);
    for (Key kc : physical_keycodes) {
        Ref<InputEventKey> ev;
        ev.instantiate();
        ev->set_physical_keycode(kc);
        imap->action_add_event(name, ev);
    }
}

void initialize_echoes_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }

    ClassDB::register_abstract_class<Interactable>();
    ClassDB::register_class<Player>();
    ClassDB::register_class<Terminal>();
    ClassDB::register_class<TimelineController>();
    ClassDB::register_abstract_class<TemporalObject>();
    ClassDB::register_class<AccessPanel>();
    ClassDB::register_class<GameState>();
    ClassDB::register_class<RoomManager>();
    ClassDB::register_class<Door>();
    ClassDB::register_class<ComputerScreen>();
    ClassDB::register_class<NotePaper>();
    ClassDB::register_class<LogDisplay>();
    ClassDB::register_class<SequencePuzzle>();
    ClassDB::register_class<RelaySwitch>();
    ClassDB::register_class<TemporalVisual>();
    ClassDB::register_class<PowerJunction>();
    ClassDB::register_class<Generator>();
    ClassDB::register_class<ShiftTint>();
    ClassDB::register_class<Pickup>();
    ClassDB::register_class<ItemSocket>();
    ClassDB::register_class<Activator>();
    ClassDB::register_class<Art>();
    ClassDB::register_class<Crate>();
    ClassDB::register_class<CrateRoom>();
    ClassDB::register_class<CrateReset>();
    ClassDB::register_class<Backdrop>();
    ClassDB::register_class<Decor>();
    ClassDB::register_class<WorkBar>();
    ClassDB::register_class<CarrySlot>();
    ClassDB::register_class<PlayerFigure>();
    ClassDB::register_class<Portrait>();
    ClassDB::register_class<VoiceWave>();
    ClassDB::register_class<StoryScene>();
    ClassDB::register_class<StoryCard>();
    ClassDB::register_class<StoryMoment>();
    ClassDB::register_class<Reunion>();
    ClassDB::register_class<SoundTest>();
    ClassDB::register_class<TestMenu>();
    ClassDB::register_class<ShiftLimit>();
    ClassDB::register_class<EndingTrigger>();
    ClassDB::register_class<RoomLabel>();
    ClassDB::register_class<GoalLabel>();
    ClassDB::register_class<FloorGrid>();
    ClassDB::register_class<SoundBoard>();

    // "shift" has two keys on purpose: on Windows, five quick presses of the
    // Shift key open the Sticky Keys dialog, so it must never be the only way.
    InputMap *imap = InputMap::get_singleton();
    if (imap) {
        ensure_input_action(imap, "move_left",  {KEY_A, KEY_LEFT});
        ensure_input_action(imap, "move_right", {KEY_D, KEY_RIGHT});
        ensure_input_action(imap, "move_up",    {KEY_W, KEY_UP});
        ensure_input_action(imap, "move_down",  {KEY_S, KEY_DOWN});
        ensure_input_action(imap, "interact",   {KEY_E});
        ensure_input_action(imap, "shift",      {KEY_SHIFT, KEY_SPACE});
        ensure_input_action(imap, "reset_room", {KEY_R});
        ensure_input_action(imap, "back",       {KEY_Q});
    }
}

void uninitialize_echoes_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }
}

extern "C" {
GDExtensionBool GDE_EXPORT echoes_library_init(
    GDExtensionInterfaceGetProcAddress p_get_proc_address,
    const GDExtensionClassLibraryPtr p_library,
    GDExtensionInitialization *r_initialization)
{
    godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);
    init_obj.register_initializer(initialize_echoes_module);
    init_obj.register_terminator(uninitialize_echoes_module);
    init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
    return init_obj.init();
}
}
