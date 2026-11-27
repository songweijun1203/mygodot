#ifndef GDMODULES_RUNTIME_H
#define GDMODULES_RUNTIME_H

#include "main/main_loop_phase_callback_bus.h"

class MainLoop;

class GdRuntime {
	static MainLoopPhaseCallbackBus::RegistrationID callback_registration;
	static bool started;

	static void on_start(void *p_userdata, MainLoop *p_main_loop);
	static void on_destroy(void *p_userdata);

public:
	static void register_main_loop_callbacks();
	static void unregister_main_loop_callbacks();
};

#endif // GDMODULES_RUNTIME_H
