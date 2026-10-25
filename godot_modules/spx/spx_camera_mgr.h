/**************************************************************************/
/*  spx_camera_mgr.h                                                      */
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

#ifndef SPX_CAMERA_MGR_H
#define SPX_CAMERA_MGR_H

#include "gdextension_spx_ext.h"
#include "spx_manager.h"

class Camera2D;

class SpxCameraMgr : public SpxManager {

private:
	Camera2D *camera = nullptr;
	bool owns_camera = false;

public:
	void on_awake() override;
	void on_destroy() override;
	void on_reset(int reset_code) override;
	Camera2D *get_camera() { return camera; }
	Vector2 get_global_mouse_position();
	void set_stretch_clear_color();

public:
	SPX_BIND GdVec2 get_camera_position();
	SPX_BIND void set_camera_position(GdVec2 position);
	SPX_BIND GdVec2 get_camera_zoom();
	SPX_BIND void set_camera_zoom(GdVec2 size);
	SPX_BIND GdRect2 get_viewport_rect();
	SPX_BIND GdRect2 get_global_camera_rect();
	SPX_BIND GdRect2 get_stage_limits_rect();
	SPX_BIND void set_camera_limit(GdInt side, GdInt limit);
	SPX_BIND void set_camera_smoothing(GdBool enabled);
	// 坐标变换：世界坐标用 SPX 约定（舞台中心原点、Y 向上），屏幕坐标用
	// Godot 原生约定（视口左上原点、Y 向下、像素），与鼠标事件及 UI
	// Control 坐标同向；Y 翻转在变换内部完成。
	// 变换取自 viewport 的 canvas_transform，相机平滑/死区/limits/zoom
	// 全部已折叠其中，结果与当帧实际渲染一致。
	SPX_BIND GdVec2 world_to_screen(GdVec2 world_pos);
	SPX_BIND GdVec2 screen_to_world(GdVec2 screen_pos);
};

#endif // SPX_CAMERA_MGR_H
