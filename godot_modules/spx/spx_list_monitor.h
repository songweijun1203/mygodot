/**************************************************************************/
/*  spx_list_monitor.h                                                          */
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

#ifndef SPX_LIST_MONITOR_H
#define SPX_LIST_MONITOR_H

#include "scene/gui/control.h"
#include "scene/gui/scroll_bar.h"
#include "scene/resources/style_box_flat.h"

/**
 * @brief Scratch 风格的列表监视器。
 *
 * 该控件不为每一行创建独立的 Control/Label 节点，而是在
 * NOTIFICATION_DRAW 中直接绘制当前可见的行。这样即使列表很长，
 * 场景树节点数量和每次重绘时的文字排版成本也不会随总行数线性增长。
 */
class SpxListMonitor : public Control {
	GDCLASS(SpxListMonitor, Control);

	/** 每一条列表数据在控件局部坐标系中的固定高度。 */
	static constexpr int ROW_HEIGHT = 24;
	/** 单行标题栏的最小高度，同时也是底部统计栏的固定高度。 */
	static constexpr int BAR_HEIGHT = 22;
	/** 自动换行标题在顶部和底部预留的内边距。 */
	static constexpr int HEADER_PADDING = 4;
	/** 标题、序号、列表内容和底部统计文字使用的逻辑字号。 */
	static constexpr int FONT_SIZE = 12;

	/** 列表顶部显示的标题；标题宽度不足时会自动换行。 */
	String label;
	/** 当前列表保存的全部文本数据，每个元素对应一行。 */
	PackedStringArray items;
	/** 控制列表纵向浏览位置的滚动条，由本控件在构造时创建和管理。 */
	VScrollBar *scroll = nullptr;
	/** 整个列表监视器的浅色背景、边框和圆角样式。 */
	Ref<StyleBoxFlat> panel_style;
	/** 每一条数据行使用的背景、边框和圆角样式。 */
	Ref<StyleBoxFlat> row_style;

	/** 根据标题高度、底栏高度和列表总高度更新滚动条范围及位置。 */
	void update_scroll();
	/** 滚动值变化时请求控件重新绘制。 */
	void scroll_changed(double p_value);
	/** 根据标题文字和可用宽度计算标题栏实际高度。 */
	float get_header_height(float p_width) const;
	/** 在指定矩形内绘制单行文字，超出宽度的内容以省略号截断。 */
	void draw_text(const String &p_text, const Rect2 &p_rect, const Color &p_color, HorizontalAlignment p_alignment = HORIZONTAL_ALIGNMENT_LEFT);
	/** 在指定矩形内绘制可自动换行的多行文字。 */
	void draw_wrapped_text(const String &p_text, const Rect2 &p_rect, const Color &p_color, HorizontalAlignment p_alignment);

protected:
	/** 向 Godot ClassDB 注册可从脚本侧调用的方法。 */
	static void _bind_methods();
	/** 处理尺寸、主题、语言变化和实际绘制通知。 */
	void _notification(int p_what);
	/** 处理鼠标滚轮、触控板平移和触摸拖动输入。 */
	void gui_input(const Ref<InputEvent> &p_event) override;

public:
	/**
	 * @brief 一次性更新列表显示内容。
	 * @param p_label 顶部标题。
	 * @param p_items 每一行的数据文本。
	 * @param p_color 数据行背景色。
	 */
	void set_items(const String &p_label, const PackedStringArray &p_items, const Color &p_color);

	/** 创建默认样式和内部纵向滚动条。 */
	SpxListMonitor();
};

#endif
