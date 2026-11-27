#include "register_types.h"

#include "game/game_root.h"
#include "runtime/gd_runtime.h"

void initialize_gdmodules_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}

	GDREGISTER_CLASS(GdGameRoot);
	GdRuntime::register_main_loop_callbacks();
}

void uninitialize_gdmodules_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}

	GdRuntime::unregister_main_loop_callbacks();
}
