#ifndef GDMODULES_GAME_ROOT_H
#define GDMODULES_GAME_ROOT_H

#include "scene/main/node.h"

class GdGameRoot : public Node {
	GDCLASS(GdGameRoot, Node);

	bool interface_created = false;

	void create_debug_interface();

protected:
	static void _bind_methods();
	void _notification(int p_what);
};

#endif // GDMODULES_GAME_ROOT_H
