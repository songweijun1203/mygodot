#include "gd_runtime.h"

#include "core/object/class_db.h"
#include "core/os/memory.h"
#include "game/game_root.h"
#include "scene/main/scene_tree.h"
#include "scene/main/window.h"

MainLoopPhaseCallbackBus::RegistrationID GdRuntime::callback_registration =
		MainLoopPhaseCallbackBus::INVALID_REGISTRATION_ID;
bool GdRuntime::started = false;

void GdRuntime::register_main_loop_callbacks() {
	if (callback_registration != MainLoopPhaseCallbackBus::INVALID_REGISTRATION_ID) {
		return;
	}

	MainLoopPhaseCallbackBus::Callbacks callbacks;
	callbacks.start = &GdRuntime::on_start;
	callbacks.destroy = &GdRuntime::on_destroy;
	callback_registration = get_main_loop_phase_callback_bus().register_callbacks(callbacks);
}

void GdRuntime::unregister_main_loop_callbacks() {
	if (callback_registration == MainLoopPhaseCallbackBus::INVALID_REGISTRATION_ID) {
		return;
	}

	get_main_loop_phase_callback_bus().unregister_callbacks(callback_registration);
	callback_registration = MainLoopPhaseCallbackBus::INVALID_REGISTRATION_ID;
	started = false;
}

void GdRuntime::on_start(void *p_userdata, MainLoop *p_main_loop) {
	(void)p_userdata;
	if (started) {
		return;
	}

	SceneTree *tree = Object::cast_to<SceneTree>(p_main_loop);
	if (tree == nullptr || tree->get_root() == nullptr) {
		return;
	}

	GdGameRoot *game_root = memnew(GdGameRoot);
	game_root->set_name("GdGameRoot");
	tree->get_root()->add_child(game_root);
	started = true;
}

void GdRuntime::on_destroy(void *p_userdata) {
	(void)p_userdata;
	started = false;
}
