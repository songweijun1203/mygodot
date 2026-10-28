/**************************************************************************/
/*  spx_pixel_query.h                                                    */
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

#ifndef SPX_PIXEL_QUERY_H
#define SPX_PIXEL_QUERY_H

#include "scene/2d/animated_sprite_2d.h"

#include <array>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

namespace SpxPixelQuery {

// 固定构建三层 Alpha 金字塔：
// - 第 0 层以 0..255 保存原图每个像素 Alpha 的保守上界；
// - 第 1 层的每个元素保存原图 2x2 区域的最大 Alpha；
// - 第 2 层的每个元素保存原图 4x4 区域的最大 Alpha。
// 双精灵 Alpha 碰撞在步长 2/4 时先查询高层最大值排除透明块，再逐层细化到第 0 层确认。
struct AlphaPyramid {
	static constexpr int LEVEL_COUNT = 3;

	struct Level {
		Vector2i size;
		// 按行连续保存，索引为 y * size.x + x；每个元素只占 1 字节。
		std::vector<uint8_t> max_alpha;

		uint8_t alpha_at(int p_x, int p_y) const;
	};

	std::array<Level, LEVEL_COUNT> levels;
};

// 一次像素查询的只读快照：保存当前帧纹理、世界包围盒和世界坐标到图片坐标的逆变换。
// 它不拥有 manager 或 sprite；CPU 图片会等到包围盒相交后再延迟读取。
struct Snapshot {
	Ref<Texture2D> texture;
	Ref<Image> image;
	Rect2 bounds;
	Rect2 local_rect;
	Transform2D inverse_transform;
	Vector2i image_size;
	real_t collision_alpha_scale = 1.0f;
	bool flip_h = false;
	bool flip_v = false;
	// 画笔离屏纹理保存预乘 Alpha 的 RGB，普通角色造型则不是。
	bool image_premultiplied = false;

	// 与当前 CPU 图片对应的只读 Alpha 金字塔；多个查询快照可以共享同一份数据。
	std::shared_ptr<const AlphaPyramid> alpha_pyramid;
};

struct ImageEntry {
	// 保持纹理存活，确保本轮缓存使用的裸指针键有效。
	Ref<Texture2D> texture;
	Ref<Image> image;
	// 金字塔按需构建；非空时必须与 image 来自同一个纹理版本。
	std::shared_ptr<const AlphaPyramid> alpha_pyramid;
	uint64_t version;
};

using ImageCache = std::unordered_map<const Texture2D *, ImageEntry>;

struct Layer {
	enum Order {
		BACKDROP,
		PEN,
		SPRITE,
	};

	Snapshot pixel_query;
	int z_index = 0;
	Order order = SPRITE;
	int tree_index = 0;
	bool in_front_of(const Layer &p_other) const;
};

Ref<Texture2D> frame_texture(AnimatedSprite2D *p_animation);
Rect2 local_rect(AnimatedSprite2D *p_animation, const Vector2 &p_texture_size);
Rect2 world_bounds(const Transform2D &p_transform, const Rect2 &p_local_rect);
// 从图片原始 Alpha 构建三层最大值金字塔。Alpha 向上量化为 0..255，保证排除查询
// 不会低估真实值；uniform ghost 透明度不写入金字塔，查询时再统一应用。
bool build_alpha_pyramid(const Ref<Image> &p_image, AlphaPyramid &r_pyramid);
bool capture(AnimatedSprite2D *p_animation, bool p_apply_collision_alpha, Snapshot &r_snapshot);
// 只准备 CPU Image；颜色、点击等不使用 Alpha 金字塔的查询停在这里。
bool load_image(Snapshot &r_snapshot, ImageCache *p_cache = nullptr);
// 在 load_image 的基础上按需构建或复用 Alpha 金字塔，仅由 Alpha 碰撞路径调用。
bool ensure_alpha_pyramid(Snapshot &r_snapshot, ImageCache *p_cache = nullptr);
// 判断一组世界像素中心映射到的纹理范围内，是否可能存在超过阈值的 Alpha。
// 结果为 false 时可以安全跳过整个世界块；true 只表示需要继续细化确认。
bool may_have_alpha(const Snapshot &p_snapshot, const Rect2i &p_world_pixels, real_t p_alpha_threshold);

// 将浮点世界包围盒转换成待检查的整数像素中心范围。
Rect2i pixel_centers(const Rect2 &p_bounds);
Rect2i overlap(const Rect2 &p_a, const Rect2 &p_b);
template <typename Predicate>
bool any_pixel_center(const Rect2i &p_rect, int p_step, const Predicate &p_matches) {
	// 原流程固定从矩形左上起点开始，每隔 p_step 个世界像素调用一次谓词。
	// p_step 大于 1 时，中间没有落在网格上的 Alpha 或 RGB 像素不会被检查。
	const Vector2i end = p_rect.position + p_rect.size;
	for (int x = p_rect.position.x; x < end.x; x += p_step) {
		for (int y = p_rect.position.y; y < end.y; y += p_step) {
			if (p_matches(Vector2((real_t)x + 0.5f, (real_t)y + 0.5f))) {
				return true;
			}
		}
	}
	return false;
}

// load_image 成功后才能采样。sample 会应用逆变换、中心/轴心偏移和水平垂直翻转，
// 再向下取整得到纹理像素；这样旋转、缩放和负缩放都映射回当前帧图片。
bool sample(const Snapshot &p_snapshot, const Vector2 &p_world_pos, Color &r_color);
bool sample_premultiplied(const Snapshot &p_snapshot, const Vector2 &p_world_pos, Color &r_color);
// p_sampling_step=1 时直接检查每个世界像素中心；2/4 时分别从 2x2/4x4 世界块开始细化。
// 其他正数会向下规范到金字塔支持的最近块大小，最大使用 4x4。
bool alpha_overlaps(const Snapshot &p_a, const Snapshot &p_b, const Rect2i &p_world_pixels, real_t p_alpha_threshold, int p_sampling_step);

// 输入图层已经按从前到后排序；按预乘 Alpha 逐层合成，最后叠到白色透明底上，
// 得到 touchingColor 在该世界采样点实际比较的场景颜色。
Color composite(const std::vector<Layer> &p_layers, const Vector2 &p_world_pos);

} // namespace SpxPixelQuery

#endif // SPX_PIXEL_QUERY_H
