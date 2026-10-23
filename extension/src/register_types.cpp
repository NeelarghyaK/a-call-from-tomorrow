#include "register_types.h"
#include "interactable.h"
#include "player.h"
#include "terminal.h"
#include "timeline_controller.h"
#include "temporal_object.h"
#include "access_panel.h"
#include <gdextension_interface.h>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

using namespace godot;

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
