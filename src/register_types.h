#ifndef STEP_LOADER_REGISTER_TYPES_H
#define STEP_LOADER_REGISTER_TYPES_H

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void initialize_step_loader_module(ModuleInitializationLevel p_level);
void uninitialize_step_loader_module(ModuleInitializationLevel p_level);

#endif