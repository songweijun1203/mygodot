/**************************************************************************/
/*  spx_pixel_query.cpp                                                    */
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

#include "spx_pixel_query.h"

#include "scene/resources/material.h"
#include "spx_image_texture.h"

namespace SpxPixelQuery {

Ref<Texture2D> frame_texture(AnimatedSprite2D *p_anim2d) {
	if (!p_anim2d) {
		return Ref<Texture2D>();
	}

	Ref<SpriteFrames> frames = p_anim2d->get_sprite_frames();
	if (frames.is_null()) {
		return Ref<Texture2D>();
	}

	const StringName current_animation = p_anim2d->get_animation();
	const int current_frame = p_anim2d->get_frame();
	if (!frames->has_animation(current_animation)) {
		return Ref<Texture2D>();
	}

	return frames->get_frame_texture(current_animation, current_frame);
}

Rect2 local_rect(AnimatedSprite2D *p_anim2d, const Vector2 &p_texture_size) {
	Vector2 ofs = p_anim2d->get_offset();
	if (p_anim2d->is_centered()) {
		ofs -= p_texture_size / 2.0;
	}
	return Rect2(ofs, p_texture_size);
}

Rect2 world_bounds(const Transform2D &p_transform, const Rect2 &p_local_rect) {
	return p_transform.xform(p_local_rect);
}

uint8_t AlphaPyramid::Level::alpha_at(int p_x, int p_y) const {
	ERR_FAIL_INDEX_V(p_x, size.x, 0);
	ERR_FAIL_INDEX_V(p_y, size.y, 0);
	return max_alpha[(size_t)p_y * (size_t)size.x + (size_t)p_x];
}

bool build_alpha_pyramid(const Ref<Image> &p_image, AlphaPyramid &r_pyramid) {
	// 先清空输出，确保构建失败时调用者不会继续使用上一次的金字塔。
	r_pyramid = AlphaPyramid();
	if (p_image.is_null() || p_image->is_empty()) {
		return false;
	}

	// Image::get_pixel() 不能直接读取压缩图片。复制后解压，避免修改调用者持有的原图。
	Ref<Image> source_image = p_image;
	if (source_image->is_compressed()) {
		source_image = p_image->duplicate();
		if (source_image.is_null() || source_image->decompress() != OK) {
			return false;
		}
	}

	// 第 0 层与原图一一对应。使用 0..255 的单字节 Alpha，三层数据的内存占用
	// 约为原 real_t 方案的四分之一，也便于后续一次比较多个字节。
	AlphaPyramid::Level &base_level = r_pyramid.levels[0];
	base_level.size = source_image->get_size();
	if (base_level.size.x <= 0 || base_level.size.y <= 0) {
		r_pyramid = AlphaPyramid();
		return false;
	}
	base_level.max_alpha.resize((size_t)base_level.size.x * (size_t)base_level.size.y);

	// 金字塔只用于安全排除，不能因为量化值偏小而漏掉真实 Alpha。
	// 因此这里向上取整：完全透明仍为 0，任意大于 0 的 Alpha 至少保存为 1。
	for (int y = 0; y < base_level.size.y; ++y) {
		for (int x = 0; x < base_level.size.x; ++x) {
			const real_t alpha = CLAMP(source_image->get_pixel(x, y).a, (real_t)0.0f, (real_t)1.0f);
			base_level.max_alpha[(size_t)y * (size_t)base_level.size.x + (size_t)x] = (uint8_t)Math::ceil(alpha * 255.0f);
		}
	}

	// 每一层都由前一层的 2x2 区域取最大值得到。
	// 使用 (n + 1) / 2 向上取整，保证奇数尺寸图片最右列和最下行不会丢失。
	for (int level_index = 1; level_index < AlphaPyramid::LEVEL_COUNT; ++level_index) {
		const AlphaPyramid::Level &previous = r_pyramid.levels[level_index - 1];
		AlphaPyramid::Level &current = r_pyramid.levels[level_index];
		current.size = Vector2i((previous.size.x + 1) / 2, (previous.size.y + 1) / 2);
		current.max_alpha.resize((size_t)current.size.x * (size_t)current.size.y);

		for (int y = 0; y < current.size.y; ++y) {
			for (int x = 0; x < current.size.x; ++x) {
				uint8_t max_alpha = 0;
				// 边缘块可能不足 2x2，因此每个子坐标都要先检查前一层边界。
				for (int child_y = y * 2; child_y < MIN(y * 2 + 2, previous.size.y); ++child_y) {
					for (int child_x = x * 2; child_x < MIN(x * 2 + 2, previous.size.x); ++child_x) {
						const size_t child_index = (size_t)child_y * (size_t)previous.size.x + (size_t)child_x;
						max_alpha = MAX(max_alpha, previous.max_alpha[child_index]);
					}
				}
				current.max_alpha[(size_t)y * (size_t)current.size.x + (size_t)x] = max_alpha;
			}
		}
	}

	return true;
}

// 读取 SPX 精灵着色器中的“虚像效果”，并换算为碰撞采样时应保留的 Alpha 比例。
// GPU 着色器使用同样的公式：最终 Alpha = 纹理 Alpha * clamp(1 - alpha_amount, 0, 1)。
// 注意：alpha_amount 表示“透明了多少”，不是“还剩多少不透明度”，因此这里需要用 1 减去它。
static _FORCE_INLINE_ real_t get_collision_alpha_scale(AnimatedSprite2D *p_anim2d) {
	// 没有可采样的精灵节点时，不应产生任何可见 Alpha。
	// capture() 当前也会提前检查空指针；这里保留检查，让该辅助函数自身仍然安全。
	if (p_anim2d == nullptr) {
		return 0.0f;
	}

	// StringName 会在 Godot 中保存经过驻留/哈希处理的名称，适合反复查询同一个属性，
	// 避免每次调用都临时构造并比较普通 String。
	static const StringName alpha_amount_param("alpha_amount");

	// CanvasItem::get_material() 的声明类型是 Ref<Material>，实际对象可能是
	// ShaderMaterial、其他 Material 子类，或者为空。
	Ref<Material> base_material = p_anim2d->get_material();
	// Godot 的 Ref 跨类型赋值会通过 Object::cast_to<ShaderMaterial>() 做运行时安全转换。
	// 如果实际对象不是 ShaderMaterial，shader_material 会变成无效 Ref，而不是发生不安全强转。
	Ref<ShaderMaterial> shader_material = base_material;
	// 既要确认材质确实是 ShaderMaterial，也要确认它已经绑定了有效的 Shader 资源。
	if (shader_material.is_valid() && shader_material->get_shader().is_valid()) {
		// ShaderMaterial 以 Variant 保存显式写入的 uniform 参数。
		// 如果 alpha_amount 从未通过 set_shader_parameter() 写入，Godot 会返回 NIL Variant；
		// 这里不会自动取得 gdshader 中声明的 uniform 默认值。
		const Variant alpha_amount = shader_material->get_shader_parameter(alpha_amount_param);
		if (alpha_amount.get_type() != Variant::NIL) {
			// SPX 写入的是 0..1 的浮点数：0 表示没有虚像效果，1 表示完全透明。
			// CLAMP 与着色器侧的 clamp 保持一致，并防御代码写入超出范围的参数。
			return CLAMP((real_t)(1.0 - (double)alpha_amount), (real_t)0.0f, (real_t)1.0f);
		}
	}

	// 没有兼容材质、有效 Shader 或显式参数时，等价于 alpha_amount = 0，
	// 即不额外削弱纹理 Alpha。这里返回 1 并不代表纹理所有像素都不透明；
	// 后续采样仍会读取每个纹理像素原本的 Alpha，再乘以这个比例。
	return 1.0f;
}

Rect2i pixel_centers(const Rect2 &p_rect) {
	// 世界像素中心位于 n+0.5；这里计算包围盒内第一个和最后一个中心对应的整数 n。
	const Vector2i begin(
			(int)Math::ceil(p_rect.position.x - 0.5f),
			(int)Math::ceil(p_rect.position.y - 0.5f));
	const Vector2i end(
			(int)Math::floor(p_rect.position.x + p_rect.size.x - 0.5f) + 1,
			(int)Math::floor(p_rect.position.y + p_rect.size.y - 0.5f) + 1);

	return Rect2i(begin, Vector2i(MAX(end.x - begin.x, 0), MAX(end.y - begin.y, 0)));
}

Rect2i overlap(const Rect2 &p_a, const Rect2 &p_b) {
	return pixel_centers(p_a).intersection(pixel_centers(p_b));
}

static _FORCE_INLINE_ bool read_image_pixel(const Ref<Image> &p_image, const Vector2i &p_image_size, const Vector2 &p_local_pos, Color &r_color) {
	const int px = (int)Math::floor(p_local_pos.x);
	const int py = (int)Math::floor(p_local_pos.y);
	if (px < 0 || px >= p_image_size.x || py < 0 || py >= p_image_size.y) {
		return false;
	}

	r_color = p_image->get_pixel(px, py);
	return true;
}

bool capture(AnimatedSprite2D *p_anim2d, bool p_apply_collision_alpha, Snapshot &r_query) {
	// Snapshot 可能被重复使用，先清空旧纹理、旧图片和旧变换，避免失败返回后残留上次查询状态。
	r_query = Snapshot();
	// p_anim2d 是 SpxSprite 内真正显示造型的 Godot AnimatedSprite2D 节点。
	if (!p_anim2d) {
		return false;
	}

	// p_apply_collision_alpha 决定是否把角色材质中的 ghost/透明效果用于“被检测对象”。
	// get_collision_alpha_scale 返回 1-alpha_amount；不应用时固定为 1，表示使用造型原始 Alpha。
	r_query.collision_alpha_scale = p_apply_collision_alpha ? get_collision_alpha_scale(p_anim2d) : 1.0f;
	// 应用透明效果且已经完全透明时，该角色不可能贡献任何场景像素，可以提前排除。
	if (p_apply_collision_alpha && r_query.collision_alpha_scale <= 0.0f) {
		return false;
	}

	// 只取 AnimatedSprite2D“当前动画的当前帧”纹理，不读取其他动画帧。
	// Ref<Texture2D> 保证后续查询期间当前帧纹理仍然存活。
	r_query.texture = frame_texture(p_anim2d);
	if (r_query.texture.is_null()) {
		return false;
	}

	// texture_size 是 Texture2D 自身坐标系中的宽高。
	// 对普通图片通常等于原始像素宽高；对 AtlasTexture 则是当前图集区域的输出尺寸。
	// 它不是精灵最终在世界中的显示尺寸：节点缩放、Scratch 尺寸、SVG 像素到逻辑尺寸的换算，
	// 都已经包含在 AnimatedSprite2D 的 global_transform 中。
	const Vector2 texture_size = r_query.texture->get_size();

	// local_rect 描述整张纹理在 AnimatedSprite2D 局部坐标中的占用区域。
	// 例如 100x60 的居中纹理且 offset=0 时，矩形为 (-50,-30,100,60)；
	// 不居中时起点通常是 offset，矩形大小仍为 texture_size。
	r_query.local_rect = local_rect(p_anim2d, texture_size);

	// 将局部纹理矩形应用完整全局变换，得到世界坐标中的轴对齐包围盒。
	// global_transform 包含节点及父节点带来的平移、旋转和缩放；旋转后的矩形会取外接 AABB。
	// 后续先用 bounds 求两个精灵的世界重叠区域，避免对完全分离的纹理读取像素。
	r_query.bounds = world_bounds(p_anim2d->get_global_transform(), r_query.local_rect);

	// 实际碰撞循环遍历的是“世界像素中心”，但 Image::get_pixel 需要“纹理像素坐标”。
	// 因此保存全局变换的逆矩阵，采样时执行：世界坐标 -> AnimatedSprite2D 局部坐标。
	r_query.inverse_transform = p_anim2d->get_global_transform().affine_inverse();

	// image_size 用于图片边界检查和翻转坐标换算。这里先使用纹理报告的整数尺寸；
	// load_image() 真正取得 CPU Image 后会再以 Image::get_size() 更新它。
	r_query.image_size = Vector2i((int)texture_size.x, (int)texture_size.y);

	// AnimatedSprite2D 的 flip_h/flip_v 不一定体现在 Transform2D 中，必须单独记录；
	// 世界点映射回局部坐标后，还要根据这两个标记镜像到正确的纹理像素。
	r_query.flip_h = p_anim2d->is_flipped_h();
	r_query.flip_v = p_anim2d->is_flipped_v();

	// capture 只准备几何信息和纹理引用，此时通常还没有调用 Texture2D::get_image()。
	// CPU 图片会在包围盒确认相交后由 load_image() 延迟获取。
	return true;
}

bool load_image(Snapshot &r_query, ImageCache *p_cache) {
	// Snapshot 可能已经由调用者直接放入 CPU Image，也可能需要从 Texture2D 延迟获取。
	// 只有两者都不存在时才无法继续；本函数不构建 Alpha 金字塔。
	if (r_query.image.is_null() && r_query.texture.is_null()) {
		return false;
	}

	// 目前只有 SpxImageTexture 提供可靠的内容版本号，因此只有它能安全复用缓存。
	// AtlasTexture 等其他纹理可以被读取，但不会写入这个按纹理指针索引的长期缓存。
	const SpxImageTexture *texture = p_cache != nullptr && r_query.texture.is_valid() ? dynamic_cast<const SpxImageTexture *>(r_query.texture.ptr()) : nullptr;
	const uint64_t version = texture != nullptr ? texture->image_version() : 0;
	if (r_query.image.is_null() && texture != nullptr) {
		const auto it = p_cache->find(texture);
		if (it != p_cache->end() && it->second.version == version) {
			// 图片和已经存在的可选金字塔来自同一个版本，一并恢复到查询快照。
			r_query.image = it->second.image;
			r_query.alpha_pyramid = it->second.alpha_pyramid;
		}
	}
	if (r_query.image.is_null()) {
		// Texture2D::get_image() 把当前纹理取得为 CPU Image，之后才能逐像素读取。
		r_query.image = r_query.texture->get_image();
	}
	if (r_query.image.is_null()) {
		if (texture != nullptr) {
			p_cache->erase(texture);
		}
		return false;
	}

	r_query.image_size = r_query.image->get_size();

	// 图片成功取得后即可发布缓存；金字塔可能尚未构建，用空指针明确表示这一状态。
	if (texture != nullptr) {
		(*p_cache)[texture] = { r_query.texture, r_query.image, r_query.alpha_pyramid, version };
	}
	return true;
}

bool ensure_alpha_pyramid(Snapshot &r_query, ImageCache *p_cache) {
	// 先复用通用图片加载流程；缓存命中时会把已有金字塔一并恢复到 Snapshot。
	if (!load_image(r_query, p_cache)) {
		return false;
	}
	if (r_query.alpha_pyramid) {
		return true;
	}

	// 只在真正执行 Alpha 碰撞时构建。先在局部对象中完成，失败时不会留下半成品。
	std::shared_ptr<AlphaPyramid> pyramid = std::make_shared<AlphaPyramid>();
	if (!build_alpha_pyramid(r_query.image, *pyramid)) {
		return false;
	}
	r_query.alpha_pyramid = std::move(pyramid);

	// 目前只有 SpxImageTexture 具备可靠内容版本。load_image 已为它建立同版本图片条目；
	// 确认条目仍指向本次 Image 后，再补上金字塔，避免覆盖其他版本的数据。
	const SpxImageTexture *texture = p_cache != nullptr && r_query.texture.is_valid() ? dynamic_cast<const SpxImageTexture *>(r_query.texture.ptr()) : nullptr;
	if (texture != nullptr) {
		const auto it = p_cache->find(texture);
		if (it != p_cache->end() && it->second.version == texture->image_version() && it->second.image == r_query.image) {
			it->second.alpha_pyramid = r_query.alpha_pyramid;
		}
	}
	return true;
}

static _FORCE_INLINE_ Vector2 to_image_coord(const Snapshot &p_query, const Vector2 &p_world_pos) {
	// 世界坐标 -> 角色局部坐标 -> 去掉纹理在角色上的局部偏移 -> 应用造型翻转。
	Vector2 image_pos = p_query.inverse_transform.xform(p_world_pos) - p_query.local_rect.position;
	if (p_query.flip_h) {
		image_pos.x = (real_t)p_query.image_size.x - image_pos.x;
	}
	if (p_query.flip_v) {
		image_pos.y = (real_t)p_query.image_size.y - image_pos.y;
	}
	return image_pos;
}

static bool alpha_node_may_match(
		const AlphaPyramid &p_pyramid,
		int p_level,
		int p_x,
		int p_y,
		const Rect2i &p_image_rect,
		real_t p_alpha_scale,
		real_t p_alpha_threshold) {
	const AlphaPyramid::Level &level = p_pyramid.levels[p_level];
	if (p_x < 0 || p_x >= level.size.x || p_y < 0 || p_y >= level.size.y) {
		return false;
	}

	// 第 L 层的一个元素覆盖第 0 层中 2^L x 2^L 的像素块；奇数边缘按原图尺寸裁剪。
	const int block_size = 1 << p_level;
	const Vector2i block_position(p_x * block_size, p_y * block_size);
	const Vector2i base_size = p_pyramid.levels[0].size;
	const Rect2i block_rect(
			block_position,
			Vector2i(
					MIN(block_size, base_size.x - block_position.x),
					MIN(block_size, base_size.y - block_position.y)));
	// 字节值除以 255 恢复到调用接口使用的 0..1 Alpha 空间，再应用精灵整体透明度。
	const real_t max_alpha = (real_t)level.alpha_at(p_x, p_y) / 255.0f;
	if (!block_rect.intersects(p_image_rect) || max_alpha * p_alpha_scale <= p_alpha_threshold) {
		return false;
	}

	// 查询范围完整包含该节点时，节点最大值已经证明其中至少有一个像素超过阈值。
	if (p_image_rect.encloses(block_rect) || p_level == 0) {
		return true;
	}

	// 查询只覆盖节点的一部分时必须下钻，防止最大 Alpha 实际位于查询范围之外。
	const AlphaPyramid::Level &child_level = p_pyramid.levels[p_level - 1];
	for (int child_x = p_x * 2; child_x < MIN(p_x * 2 + 2, child_level.size.x); ++child_x) {
		for (int child_y = p_y * 2; child_y < MIN(p_y * 2 + 2, child_level.size.y); ++child_y) {
			if (alpha_node_may_match(p_pyramid, p_level - 1, child_x, child_y, p_image_rect, p_alpha_scale, p_alpha_threshold)) {
				return true;
			}
		}
	}
	return false;
}

bool may_have_alpha(const Snapshot &p_query, const Rect2i &p_world_pixels, real_t p_alpha_threshold) {
	if (!p_world_pixels.has_area() || !p_query.alpha_pyramid || p_query.collision_alpha_scale <= 0.0f) {
		return false;
	}

	// p_world_pixels 保存的是整数像素编号，真正采样点位于 (x+0.5, y+0.5)。
	// 仿射变换在矩形上的坐标极值一定出现在四个角，因此四角足以得到保守的纹理像素范围。
	const Vector2 first_center(
			(real_t)p_world_pixels.position.x + 0.5f,
			(real_t)p_world_pixels.position.y + 0.5f);
	const Vector2 last_center(
			(real_t)(p_world_pixels.position.x + p_world_pixels.size.x) - 0.5f,
			(real_t)(p_world_pixels.position.y + p_world_pixels.size.y) - 0.5f);
	const Vector2 image_corners[] = {
		to_image_coord(p_query, first_center),
		to_image_coord(p_query, Vector2(last_center.x, first_center.y)),
		to_image_coord(p_query, Vector2(first_center.x, last_center.y)),
		to_image_coord(p_query, last_center),
	};

	Vector2 image_min = image_corners[0];
	Vector2 image_max = image_corners[0];
	for (int i = 1; i < 4; ++i) {
		image_min = image_min.min(image_corners[i]);
		image_max = image_max.max(image_corners[i]);
	}
	const Vector2i image_begin((int)Math::floor(image_min.x), (int)Math::floor(image_min.y));
	const Vector2i image_end((int)Math::floor(image_max.x) + 1, (int)Math::floor(image_max.y) + 1);
	const Rect2i image_bounds(Vector2i(), p_query.alpha_pyramid->levels[0].size);
	const Rect2i image_rect = Rect2i(image_begin, image_end - image_begin).intersection(image_bounds);
	if (!image_rect.has_area()) {
		return false;
	}

	// 三层金字塔的最高层是若干个 4x4 根节点；只遍历与查询纹理范围相交的节点。
	const int top_level = AlphaPyramid::LEVEL_COUNT - 1;
	const int top_block_size = 1 << top_level;
	const Vector2i image_rect_end = image_rect.position + image_rect.size;
	const Vector2i top_begin(image_rect.position.x / top_block_size, image_rect.position.y / top_block_size);
	const Vector2i top_end(
			(image_rect_end.x + top_block_size - 1) / top_block_size,
			(image_rect_end.y + top_block_size - 1) / top_block_size);
	for (int top_x = top_begin.x; top_x < top_end.x; ++top_x) {
		for (int top_y = top_begin.y; top_y < top_end.y; ++top_y) {
			if (alpha_node_may_match(*p_query.alpha_pyramid, top_level, top_x, top_y, image_rect, p_query.collision_alpha_scale, p_alpha_threshold)) {
				return true;
			}
		}
	}
	return false;
}

bool sample(
		const Snapshot &p_query,
		const Vector2 &p_world_pos,
		Color &r_color) {
	// 最终读取单个纹理像素，并把场景中的 ghost/透明效果乘到 Alpha 上。
	const Vector2 local_pos = to_image_coord(p_query, p_world_pos);
	if (!read_image_pixel(p_query.image, p_query.image_size, local_pos, r_color)) {
		return false;
	}
	r_color.a *= p_query.collision_alpha_scale;
	return true;
}

bool sample_premultiplied(
		const Snapshot &p_query,
		const Vector2 &p_world_pos,
		Color &r_color) {
	if (!sample(p_query, p_world_pos, r_color)) {
		return false;
	}
	// 普通造型在这里执行 RGB*Alpha；画笔图片已经预乘，只补乘额外透明效果。
	const real_t rgb_scale = p_query.image_premultiplied ? p_query.collision_alpha_scale : r_color.a;
	r_color.r *= rgb_scale;
	r_color.g *= rgb_scale;
	r_color.b *= rgb_scale;
	return true;
}

static _FORCE_INLINE_ bool alpha_samples_overlap(
		const Snapshot &p_a,
		const Snapshot &p_b,
		const Vector2 &p_world_pos,
		real_t p_alpha_threshold) {
	Color color_a;
	if (!sample(p_a, p_world_pos, color_a) || color_a.a <= p_alpha_threshold) {
		return false;
	}
	Color color_b;
	return sample(p_b, p_world_pos, color_b) && color_b.a > p_alpha_threshold;
}

static bool alpha_overlap_block(
		const Snapshot &p_a,
		const Snapshot &p_b,
		const Rect2i &p_world_block,
		int p_block_size,
		real_t p_alpha_threshold) {
	if (!p_world_block.has_area()) {
		return false;
	}
	if (p_block_size <= 1 || p_world_block.size == Vector2i(1, 1)) {
		const Vector2 sample_pos(
				(real_t)p_world_block.position.x + 0.5f,
				(real_t)p_world_block.position.y + 0.5f);
		return alpha_samples_overlap(p_a, p_b, sample_pos, p_alpha_threshold);
	}

	// 任一精灵在整个世界块内都不可能出现有效 Alpha 时，可以安全跳过，不产生漏检。
	if (!may_have_alpha(p_a, p_world_block, p_alpha_threshold) || !may_have_alpha(p_b, p_world_block, p_alpha_threshold)) {
		return false;
	}

	const int child_size = MAX(p_block_size / 2, 1);
	const Vector2i block_end = p_world_block.position + p_world_block.size;
	for (int x = p_world_block.position.x; x < block_end.x; x += child_size) {
		for (int y = p_world_block.position.y; y < block_end.y; y += child_size) {
			const Rect2i child(
					Vector2i(x, y),
					Vector2i(MIN(child_size, block_end.x - x), MIN(child_size, block_end.y - y)));
			if (alpha_overlap_block(p_a, p_b, child, child_size, p_alpha_threshold)) {
				return true;
			}
		}
	}
	return false;
}

bool alpha_overlaps(
		const Snapshot &p_a,
		const Snapshot &p_b,
		const Rect2i &p_world_pixels,
		real_t p_alpha_threshold,
		int p_sampling_step) {
	if (!p_world_pixels.has_area() || p_a.image.is_null() || p_b.image.is_null()) {
		return false;
	}

	// 步长 1 已经覆盖交集中的每个世界像素中心，结果就是最终结果，
	// 不需要构建或查询 Alpha 金字塔，也不需要再执行任何细化。
	if (p_sampling_step <= 1) {
		return any_pixel_center(p_world_pixels, 1, [&](const Vector2 &sample_pos) {
			return alpha_samples_overlap(p_a, p_b, sample_pos, p_alpha_threshold);
		});
	}

	if (!p_a.alpha_pyramid || !p_b.alpha_pyramid) {
		return false;
	}

	// 金字塔只有 1x1、2x2、4x4 三层。项目配置正常只传入 1/2/4；
	// 对底层接口传入的其他值，选择不大于它的最大支持块，且最高不超过 4x4。
	const int max_block_size = 1 << (AlphaPyramid::LEVEL_COUNT - 1);
	const int top_block_size = p_sampling_step >= max_block_size ? max_block_size : 2;
	const Vector2i world_end = p_world_pixels.position + p_world_pixels.size;
	for (int x = p_world_pixels.position.x; x < world_end.x; x += top_block_size) {
		for (int y = p_world_pixels.position.y; y < world_end.y; y += top_block_size) {
			const Rect2i block(
					Vector2i(x, y),
					Vector2i(MIN(top_block_size, world_end.x - x), MIN(top_block_size, world_end.y - y)));
			if (alpha_overlap_block(p_a, p_b, block, top_block_size, p_alpha_threshold)) {
				return true;
			}
		}
	}
	return false;
}

bool Layer::in_front_of(const Layer &p_other) const {
	if (z_index != p_other.z_index) {
		return z_index > p_other.z_index;
	}
	if (order != p_other.order) {
		return order > p_other.order;
	}
	return tree_index > p_other.tree_index;
}

Color composite(
		const std::vector<Layer> &p_queries,
		const Vector2 &p_world_pos) {
	Color composed_color(0.0f, 0.0f, 0.0f, 0.0f);
	real_t remaining_alpha = 1.0f;

	// 图层从前往后合成；前层越不透明，后层能够贡献的比例越小。
	for (const Layer &query : p_queries) {
		if (remaining_alpha <= 0.0f) {
			break;
		}
		if (!query.pixel_query.bounds.has_point(p_world_pos)) {
			continue;
		}

		Color sample_color;
		if (!sample_premultiplied(query.pixel_query, p_world_pos, sample_color) || sample_color.a <= 0.0f) {
			continue;
		}

		composed_color.r += sample_color.r * remaining_alpha;
		composed_color.g += sample_color.g * remaining_alpha;
		composed_color.b += sample_color.b * remaining_alpha;
		remaining_alpha *= 1.0f - sample_color.a;
	}

	// Scratch 将仍然透明的剩余部分叠到白色底上。
	composed_color.r += remaining_alpha;
	composed_color.g += remaining_alpha;
	composed_color.b += remaining_alpha;
	composed_color.a = 1.0f - remaining_alpha;
	return composed_color;
}

} // namespace SpxPixelQuery
