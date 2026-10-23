#include "terminal.h"
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

Terminal::Terminal() {}
Terminal::~Terminal() {}

void Terminal::_bind_methods() {}

void Terminal::interact() {
    UtilityFunctions::print("Meridian terminal activated.");
}

String Terminal::get_prompt_text() const {
    return "Examine Terminal";
}
