#include "game_root.h"

#include "scene/gui/color_rect.h"
#include "scene/gui/label.h"
#include "scene/main/canvas_layer.h"

void GdGameRoot::_bind_methods() {
}

void GdGameRoot::_notification(int p_what) {
	if (p_what == NOTIFICATION_READY) {
		create_debug_interface();
	}
}

void GdGameRoot::create_debug_interface() {
	if (interface_created) {
		return;
	}
	interface_created = true;

	CanvasLayer *canvas = memnew(CanvasLayer);
	canvas->set_name("GameInterface");
	add_child(canvas);

	ColorRect *background = memnew(ColorRect);
	background->set_name("Background");
	background->set_color(Color(0.055f, 0.067f, 0.086f));
	background->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	canvas->add_child(background);
	background->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);

	ColorRect *accent = memnew(ColorRect);
	accent->set_name("Accent");
	accent->set_position(Vector2(32, 36));
	accent->set_size(Vector2(6, 84));
	accent->set_color(Color(0.18f, 0.72f, 0.58f));
	accent->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	canvas->add_child(accent);

	Label *title = memnew(Label);
	title->set_name("Title");
	title->set_position(Vector2(54, 34));
	title->set_size(Vector2(760, 44));
	title->add_theme_font_size_override("font_size", 28);
	title->add_theme_color_override("font_color", Color(0.92f, 0.95f, 0.97f));
	title->set_text("gdmodules 纯 C++ 运行时已启动");
	canvas->add_child(title);

	Label *status = memnew(Label);
	status->set_name("Status");
	status->set_position(Vector2(56, 82));
	status->set_size(Vector2(760, 34));
	status->add_theme_font_size_override("font_size", 16);
	status->add_theme_color_override("font_color", Color(0.64f, 0.70f, 0.75f));
	status->set_text("界面和节点均由 gdmodules/game/game_root.cpp 创建");
	canvas->add_child(status);
}
