/**************************************************************************/
/*  spx_list_monitor.cpp                                                          */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "spx_list_monitor.h"

#include "scene/resources/text_line.h"
#include "scene/resources/text_paragraph.h"

void SpxListMonitor::_bind_methods() {
	// 允许场景脚本直接调用 set_items(label, items, color)。
	ClassDB::bind_method(D_METHOD("set_items", "label", "items", "color"), &SpxListMonitor::set_items);
}

SpxListMonitor::SpxListMonitor() {
	// 当场景没有显式指定尺寸时，为列表提供可用的默认最小尺寸。
	set_custom_minimum_size(Size2(100, 60));
	// 标题、列表行或底栏超出控件矩形时不允许绘制到外部。
	set_clip_contents(true);
	// 本控件需要截获滚轮和拖动事件，因此不让鼠标事件继续穿透。
	set_mouse_filter(MOUSE_FILTER_STOP);

	// 配置整个列表的浅色面板样式。
	panel_style.instantiate();
	panel_style->set_bg_color(Color(0.898039, 0.941176, 1));
	panel_style->set_border_width_all(1);
	panel_style->set_border_color(Color(0, 0, 0, 0.15));
	panel_style->set_corner_radius_all(4);

	// 配置每条数据行的默认橙色样式；set_items() 可以覆盖背景色。
	row_style.instantiate();
	row_style->set_bg_color(Color(1, 0.4, 0.1));
	row_style->set_border_width_all(1);
	row_style->set_border_color(Color(0, 0, 0, 0.15));
	row_style->set_corner_radius_all(4);

	// 滚动条是唯一的内部子控件，数据行本身全部由本类直接绘制。
	scroll = memnew(VScrollBar);
	scroll->set_name("ScrollBar");
	// step=0 允许代码按像素设置连续滚动值，而不是吸附到整数步长。
	scroll->set_step(0);
	add_child(scroll);
	// 滚动位置变化后只需重新绘制，不需要重新创建任何列表节点。
	scroll->connect("value_changed", callable_mp(this, &SpxListMonitor::scroll_changed));
}

void SpxListMonitor::set_items(const String &p_label, const PackedStringArray &p_items, const Color &p_color) {
	// 保存调用方传入的数据；后续布局和绘制都以这三个成员为数据源。
	label = p_label;
	items = p_items;
	row_style->set_bg_color(p_color);

	// 标题换行后高度可能改变，列表长度也可能改变，因此必须重新计算滚动范围。
	update_scroll();
	// 数据更新不会自动触发 Control 重绘，需要主动提交重绘请求。
	queue_redraw();
}

void SpxListMonitor::update_scroll() {
	// 标题的可排版宽度等于控件宽度减去左右各 4 像素的留白。
	const float header_height = get_header_height(MAX(0.0f, get_size().x - 8));
	// page 表示标题栏和底栏之间实际可显示列表行的高度。
	const double page = MAX(0.0, get_size().y - header_height - BAR_HEIGHT);
	// total 是全部数据行在局部坐标系中展开后的总高度。
	const double total = double(items.size()) * ROW_HEIGHT;

	// 滚动条贴在控件右侧，仅覆盖中间的列表内容区域。
	scroll->set_position(Vector2(get_size().x - scroll->get_combined_minimum_size().x - 1, header_height));
	scroll->set_size(Size2(scroll->get_combined_minimum_size().x, page));
	// Range 使用 max/page 的组合限制最大滚动值，max 至少不能小于 page。
	scroll->set_max(MAX(total, page));
	scroll->set_page(page);
	// 只有所有数据行无法一次显示时才显示滚动条。
	scroll->set_visible(total > page);
}

void SpxListMonitor::scroll_changed(double p_value) {
	// p_value 已经由 VScrollBar 保存；绘制时直接通过 scroll->get_value() 读取。
	(void)p_value;
	queue_redraw();
}

float SpxListMonitor::get_header_height(float p_width) const {
	// 空标题或没有可用宽度时，仍保留一个标准单行标题栏。
	if (label.is_empty() || p_width <= 0) {
		return BAR_HEIGHT;
	}

	// TextParagraph 会按给定宽度完成多行排版，并返回排版后的总高度。
	Ref<TextParagraph> paragraph;
	paragraph.instantiate();
	paragraph->set_width(p_width);
	// 优先按单词边界换行；单个词过长时允许自适应拆分；同时去掉行首尾空格。
	paragraph->set_break_flags(TextServer::BREAK_MANDATORY | TextServer::BREAK_WORD_BOUND |
			TextServer::BREAK_ADAPTIVE | TextServer::BREAK_TRIM_EDGE_SPACES);
	paragraph->add_string(label, get_theme_font("font", "Label"), FONT_SIZE);

	// 短标题保持 BAR_HEIGHT；多行标题按实际文字高度加上下内边距扩展。
	return MAX((float)BAR_HEIGHT, paragraph->get_size().y + HEADER_PADDING * 2);
}

void SpxListMonitor::draw_text(const String &p_text, const Rect2 &p_rect, const Color &p_color, HorizontalAlignment p_alignment) {
	// TextLine 只负责单行文本排版，适合列表行、序号和底部统计文字。
	Ref<TextLine> line;
	line.instantiate();
	line->add_string(p_text, get_theme_font("font", "Label"), FONT_SIZE);
	// 可用宽度不能为负；TextLine 根据该宽度执行对齐和裁剪。
	line->set_width(MAX(0.0, p_rect.size.x));
	line->set_horizontal_alignment(p_alignment);
	// 单行内容过长时保留末尾省略号，不改变固定的行高。
	line->set_text_overrun_behavior(TextServer::OVERRUN_TRIM_ELLIPSIS);
	// x 使用矩形左边界，y 根据文字实际高度在矩形内垂直居中。
	line->draw(get_canvas_item(), p_rect.position + Vector2(0, (p_rect.size.y - line->get_size().y) / 2), p_color);
}

void SpxListMonitor::draw_wrapped_text(const String &p_text, const Rect2 &p_rect, const Color &p_color, HorizontalAlignment p_alignment) {
	// 标题使用 TextParagraph，以支持根据矩形宽度产生多行文本。
	Ref<TextParagraph> paragraph;
	paragraph.instantiate();
	paragraph->set_width(MAX(0.0f, p_rect.size.x));
	paragraph->set_alignment(p_alignment);
	// 与标题高度测量使用完全相同的换行规则，保证测量结果与绘制结果一致。
	paragraph->set_break_flags(TextServer::BREAK_MANDATORY | TextServer::BREAK_WORD_BOUND |
			TextServer::BREAK_ADAPTIVE | TextServer::BREAK_TRIM_EDGE_SPACES);
	paragraph->add_string(p_text, get_theme_font("font", "Label"), FONT_SIZE);

	// TextParagraph 内部处理每一行的水平对齐；这里只计算整个段落的垂直居中偏移。
	paragraph->draw(get_canvas_item(), p_rect.position + Vector2(0, MAX(0.0f, (p_rect.size.y - paragraph->get_size().y) / 2)), p_color);
}

void SpxListMonitor::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_RESIZED:
		case NOTIFICATION_THEME_CHANGED:
		case NOTIFICATION_TRANSLATION_CHANGED:
			// 尺寸、字体主题或翻译变化都会影响标题换行和列表可见高度。
			update_scroll();
			queue_redraw();
			break;
		case NOTIFICATION_DRAW: {
			// 整个控件的局部尺寸；后续所有 Rect2 坐标都相对于左上角 (0, 0)。
			const Size2 size = get_size();
			// 标题、序号和底部统计信息统一使用的深灰蓝色。
			const Color text_color(0.341176, 0.368627, 0.458824);
			// 标题栏高度随标题换行数变化，最小为 BAR_HEIGHT。
			const float header_height = get_header_height(MAX(0.0f, size.x - 8));

			// 第一阶段：绘制整个监视器的面板背景和外边框。
			draw_style_box(panel_style, Rect2(Vector2(), size));

			// right 是列表数据行可用的最右边界；滚动条可见时需要扣除其宽度。
			const float right = size.x - (scroll->is_visible() ? scroll->get_size().x + 1 : 0);
			// 序号列宽度按最大序号（即 items.size()）的文字宽度计算，并增加 10 像素留白。
			const float index_width = get_theme_font("font", "Label")->get_string_size(itos(items.size()), HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE).x + 10;
			// offset 是当前纵向滚动的像素距离，0 表示从第一行开始显示。
			const double offset = scroll->get_value();
			// first 是当前视口中第一条可能可见的数据索引，避免绘制滚动区域上方的行。
			const int first = int(offset / ROW_HEIGHT);
			// end 是最后一条可能可见数据的后一位索引；向上取整可覆盖底部只露出一部分的行。
			const int end = MIN(items.size(), int(Math::ceil((offset + size.y - header_height - BAR_HEIGHT) / ROW_HEIGHT)));

			// 第二阶段：仅绘制 [first, end) 范围内当前可见的列表行。
			for (int i = first; i < end; i++) {
				// 当前行的屏幕内 y 坐标 = 标题高度 + 数据索引偏移 - 当前滚动距离。
				const float y = header_height + i * double(ROW_HEIGHT) - offset;
				// 左侧绘制从 1 开始的序号，右对齐到序号列末端。
				draw_text(itos(i + 1), Rect2(2, y, index_width - 4, ROW_HEIGHT), text_color, HORIZONTAL_ALIGNMENT_RIGHT);
				// row 是橙色数据胶囊的矩形，右侧会避开滚动条，并保留少量间距。
				const Rect2 row(index_width + 2, y + 1, MAX(0.0f, right - index_width - 5), ROW_HEIGHT - 2);
				draw_style_box(row_style, row);
				// 每个列表元素只显示第一行；元素内显式换行后的内容不会挤高固定行高。
				draw_text(items[i].get_slice("\n", 0).get_slice("\r", 0), row.grow_individual(-5, 0, -5, 0), Color(1, 1, 1));
			}

			// 空列表没有可循环绘制的数据，在内容区域顶部显示占位提示。
			if (items.is_empty()) {
				draw_text(atr("(empty)"), Rect2(2, header_height + 3, right - 4, ROW_HEIGHT), text_color, HORIZONTAL_ALIGNMENT_CENTER);
			}

			// 第三阶段：在列表行之后覆盖绘制不透明的标题栏和底栏。
			// 这样滚动到边界时，局部可见的数据行不会穿透到两个固定栏中。
			draw_rect(Rect2(1, 1, size.x - 2, header_height - 1), Color(1, 1, 1));
			draw_rect(Rect2(1, size.y - BAR_HEIGHT, size.x - 2, BAR_HEIGHT - 1), Color(1, 1, 1));
			// 标题栏下方的分隔线会跟随自动换行后的实际标题高度移动。
			draw_line(Vector2(1, header_height), Vector2(size.x - 1, header_height), Color(0, 0, 0, 0.15));
			// 标题采用智能换行并整体居中；底栏显示列表的总元素数量。
			draw_wrapped_text(label, Rect2(4, 0, size.x - 8, header_height), text_color, HORIZONTAL_ALIGNMENT_CENTER);
			draw_text(atr("length %d").replace("%d", itos(items.size())), Rect2(4, size.y - BAR_HEIGHT, size.x - 8, BAR_HEIGHT), text_color, HORIZONTAL_ALIGNMENT_CENTER);
			break;
		}
	}
}

void SpxListMonitor::gui_input(const Ref<InputEvent> &p_event) {
	// 桌面鼠标滚轮：每一个滚轮单位滚动 3 行，factor 兼容高精度滚轮。
	Ref<InputEventMouseButton> mouse = p_event;
	if (mouse.is_valid() && mouse->is_pressed()) {
		if (mouse->get_button_index() == MouseButton::WHEEL_UP || mouse->get_button_index() == MouseButton::WHEEL_DOWN) {
			const int direction = mouse->get_button_index() == MouseButton::WHEEL_UP ? -1 : 1;
			scroll->set_value(scroll->get_value() + direction * ROW_HEIGHT * 3 * mouse->get_factor());
			accept_event();
		}
	}

	// 触控板平移手势：delta.y 的正负决定滚动方向。
	Ref<InputEventPanGesture> pan = p_event;
	if (pan.is_valid()) {
		scroll->set_value(scroll->get_value() + pan->get_delta().y * ROW_HEIGHT);
		accept_event();
	}

	// 触摸屏拖动：内容跟随手指移动，所以滚动值与 relative.y 方向相反。
	Ref<InputEventScreenDrag> drag = p_event;
	if (drag.is_valid()) {
		scroll->set_value(scroll->get_value() - drag->get_relative().y);
		accept_event();
	}
}
