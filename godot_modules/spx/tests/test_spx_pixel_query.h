/**************************************************************************/
/*  test_spx_pixel_query.h                                                    */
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

#ifndef TEST_SPX_PIXEL_QUERY_H
#define TEST_SPX_PIXEL_QUERY_H

#include "../spx_image_texture.h"
#include "../spx_pixel_query.h"
#include "scene/resources/atlas_texture.h"
#include "scene/resources/image_texture.h"
#include "tests/test_macros.h"

#include <algorithm>

namespace TestSpxPixelQuery {

static int alpha_upper_bound_byte(const Ref<Image> &p_image, int p_x, int p_y) {
	const real_t alpha = CLAMP(p_image->get_pixel(p_x, p_y).a, (real_t)0.0f, (real_t)1.0f);
	return (int)Math::ceil(alpha * 255.0f);
}

static uint32_t next_differential_random(uint32_t &r_state) {
	// 固定种子的线性同余序列让差分用例可重复；失败时每次都会落在同一组输入上。
	r_state = r_state * 1664525U + 1013904223U;
	return r_state;
}

TEST_CASE("[SPX] Alpha pyramid builds three max levels and keeps odd image edges") {
	Ref<Image> image = Image::create_empty(5, 3, false, Image::FORMAT_RGBAF);
	const real_t alpha[3][5] = {
		{ 0.10f, 0.20f, 0.30f, 0.40f, 0.50f },
		{ 0.60f, 0.70f, 0.80f, 0.90f, 1.00f },
		{ 0.05f, 0.15f, 0.25f, 0.35f, 0.45f },
	};
	for (int y = 0; y < 3; ++y) {
		for (int x = 0; x < 5; ++x) {
			image->set_pixel(x, y, Color(0, 0, 0, alpha[y][x]));
		}
	}

	SpxPixelQuery::AlphaPyramid pyramid;
	REQUIRE(SpxPixelQuery::build_alpha_pyramid(image, pyramid));

	// 第 0 层把原图 5x3 Alpha 向上量化为 0..255，每个元素只占一个字节。
	CHECK(pyramid.levels[0].size == Vector2i(5, 3));
	CHECK(pyramid.levels[0].max_alpha.size() == 15);
	CHECK(sizeof(pyramid.levels[0].max_alpha[0]) == 1);
	CHECK((int)pyramid.levels[0].alpha_at(4, 2) == 115);

	// 第 1 层覆盖 2x2 原图块，奇数边缘形成不完整块。
	CHECK(pyramid.levels[1].size == Vector2i(3, 2));
	CHECK(pyramid.levels[1].max_alpha.size() == 6);
	CHECK((int)pyramid.levels[1].alpha_at(0, 0) == 179);
	CHECK((int)pyramid.levels[1].alpha_at(1, 0) == 230);
	CHECK((int)pyramid.levels[1].alpha_at(2, 0) == 255);
	CHECK((int)pyramid.levels[1].alpha_at(0, 1) == 39);
	CHECK((int)pyramid.levels[1].alpha_at(1, 1) == 90);
	CHECK((int)pyramid.levels[1].alpha_at(2, 1) == 115);

	// 第 2 层覆盖 4x4 原图块。
	CHECK(pyramid.levels[2].size == Vector2i(2, 1));
	CHECK(pyramid.levels[2].max_alpha.size() == 2);
	CHECK((int)pyramid.levels[2].alpha_at(0, 0) == 230);
	CHECK((int)pyramid.levels[2].alpha_at(1, 0) == 255);
}

TEST_CASE("[SPX] Byte alpha pyramid keeps every nonzero floating alpha") {
	SpxPixelQuery::Snapshot snapshot;
	snapshot.image = Image::create_empty(1, 1, false, Image::FORMAT_RGBAF);
	snapshot.image->set_pixel(0, 0, Color(0, 0, 0, 0.0001f));
	REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(snapshot));
	REQUIRE(snapshot.alpha_pyramid != nullptr);
	CHECK((int)snapshot.alpha_pyramid->levels[0].alpha_at(0, 0) == 1);
	CHECK(SpxPixelQuery::may_have_alpha(snapshot, Rect2i(0, 0, 1, 1), 0.0f));
}

TEST_CASE("[SPX] Alpha pyramid clears stale output when the source image is invalid") {
	Ref<Image> image = Image::create_empty(1, 1, false, Image::FORMAT_RGBA8);
	image->set_pixel(0, 0, Color(0, 0, 0, 0.75f));
	SpxPixelQuery::AlphaPyramid pyramid;
	REQUIRE(SpxPixelQuery::build_alpha_pyramid(image, pyramid));
	REQUIRE_FALSE(pyramid.levels[0].max_alpha.empty());

	CHECK_FALSE(SpxPixelQuery::build_alpha_pyramid(Ref<Image>(), pyramid));
	for (const SpxPixelQuery::AlphaPyramid::Level &level : pyramid.levels) {
		CHECK(level.size == Vector2i());
		CHECK(level.max_alpha.empty());
	}
}

TEST_CASE("[SPX] Pixel sampling keeps world-center origin at larger steps") {
	const Rect2i centers = SpxPixelQuery::pixel_centers(Rect2(-0.6, -0.6, 3.2, 3.2));
	Vector<Vector2> visited;
	CHECK_FALSE(SpxPixelQuery::any_pixel_center(centers, 2, [&](Vector2 point) {
		visited.push_back(point);
		return false;
	}));
	REQUIRE(visited.size() == 4);
	CHECK(visited[0] == Vector2(-0.5, -0.5));
	CHECK(visited[1] == Vector2(-0.5, 1.5));
	CHECK(visited[2] == Vector2(1.5, -0.5));
	CHECK(visited[3] == Vector2(1.5, 1.5));
}

TEST_CASE("[SPX] Pixel sampling applies flips after inverse transforms") {
	SpxPixelQuery::Snapshot snapshot;
	snapshot.image = Image::create_empty(2, 1, false, Image::FORMAT_RGBA8);
	snapshot.image->set_pixel(0, 0, Color(1, 0, 0, 1));
	snapshot.image->set_pixel(1, 0, Color(0, 1, 0, 1));
	snapshot.image_size = Vector2i(2, 1);
	snapshot.inverse_transform = Transform2D(0, Vector2(-10, 0));
	Color color;
	CHECK(SpxPixelQuery::sample(snapshot, Vector2(10.5, 0.5), color));
	CHECK(color == Color(1, 0, 0, 1));
	snapshot.flip_h = true;
	snapshot.collision_alpha_scale = 0.5;
	CHECK(SpxPixelQuery::sample_premultiplied(snapshot, Vector2(10.5, 0.5), color));
	CHECK(color == Color(0, 0.5, 0, 0.5));
	CHECK_FALSE(SpxPixelQuery::sample(snapshot, Vector2(12.5, 0.5), color));
}

static SpxPixelQuery::Layer solid_layer(const Color &p_color, SpxPixelQuery::Layer::Order p_order) {
	SpxPixelQuery::Layer layer;
	layer.order = p_order;
	layer.pixel_query.image = Image::create_empty(1, 1, false, Image::FORMAT_RGBAF);
	layer.pixel_query.image->fill(p_color);
	layer.pixel_query.image_size = Vector2i(1, 1);
	layer.pixel_query.bounds = Rect2(0, 0, 1, 1);
	layer.pixel_query.local_rect = layer.pixel_query.bounds;
	return layer;
}

TEST_CASE("[SceneTree][SPX] Pixel image cache tracks reloads and atlas changes") {
	Ref<Image> red = Image::create_empty(1, 1, false, Image::FORMAT_RGBA8);
	red->fill(Color(1, 0, 0));
	Ref<Image> blue = Image::create_empty(1, 1, false, Image::FORMAT_RGBA8);
	blue->fill(Color(0, 0, 1));
	Ref<ImageTexture> texture = SpxImageTexture::create_from_image(red);

	SpxPixelQuery::Snapshot first;
	first.texture = texture;
	SpxPixelQuery::Snapshot shared;
	shared.texture = texture;
	SpxPixelQuery::ImageCache cache;
	REQUIRE(SpxPixelQuery::load_image(first, &cache));
	CHECK(first.alpha_pyramid == nullptr);
	REQUIRE(cache.find(texture.ptr()) != cache.end());
	CHECK(cache.find(texture.ptr())->second.alpha_pyramid == nullptr);
	REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(first, &cache));
	REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(shared, &cache));
	CHECK(cache.size() == 1);
	CHECK(first.image == shared.image);
	REQUIRE(first.alpha_pyramid != nullptr);
	CHECK(first.alpha_pyramid == shared.alpha_pyramid);
	CHECK((int)first.alpha_pyramid->levels[0].alpha_at(0, 0) == 255);
	CHECK(first.image->get_pixel(0, 0).r == 1.0f);

	blue->set_pixel(0, 0, Color(0, 0, 1, 0.25f));
	SpxImageTexture::replace_image(texture, blue);
	SpxPixelQuery::Snapshot reloaded;
	reloaded.texture = texture;
	REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(reloaded, &cache));
	CHECK(cache.size() == 1);
	CHECK(reloaded.image != first.image);
	REQUIRE(reloaded.alpha_pyramid != nullptr);
	CHECK(reloaded.alpha_pyramid != first.alpha_pyramid);
	CHECK((int)reloaded.alpha_pyramid->levels[0].alpha_at(0, 0) == alpha_upper_bound_byte(reloaded.image, 0, 0));
	CHECK(reloaded.image->get_pixel(0, 0).b == 1.0f);
	CHECK(first.image->get_pixel(0, 0).r == 1.0f);

	Ref<AtlasTexture> atlas;
	atlas.instantiate();
	atlas->set_atlas(texture);
	atlas->set_region(Rect2(0, 0, 1, 1));
	SpxPixelQuery::Snapshot atlas_query;
	atlas_query.texture = atlas;
	REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(atlas_query, &cache));
	CHECK(cache.size() == 1);
	REQUIRE(atlas_query.alpha_pyramid != nullptr);
	CHECK((int)atlas_query.alpha_pyramid->levels[0].alpha_at(0, 0) == alpha_upper_bound_byte(atlas_query.image, 0, 0));
	CHECK(atlas_query.image->get_pixel(0, 0).b == 1.0f);
	Ref<Image> strip = Image::create_empty(2, 1, false, Image::FORMAT_RGBA8);
	strip->fill(Color(0, 0, 1));
	strip->set_pixel(1, 0, Color(0, 1, 0));
	SpxImageTexture::replace_image(texture, strip);
	atlas->set_region(Rect2(1, 0, 1, 1));
	SpxPixelQuery::Snapshot moved_region;
	moved_region.texture = atlas;
	REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(moved_region, &cache));
	CHECK(cache.size() == 1);
	REQUIRE(moved_region.alpha_pyramid != nullptr);
	CHECK((int)moved_region.alpha_pyramid->levels[0].alpha_at(0, 0) == 255);
	CHECK(moved_region.image->get_pixel(0, 0).g == 1.0f);
	const int refs = texture->get_reference_count();
	cache.clear();
	CHECK(texture->get_reference_count() == refs - 1);
}

TEST_CASE("[SceneTree][SPX] Pixel image cache bypasses unversioned textures") {
	class CpuTexture : public ImageTexture {
	public:
		Ref<Image> image;
		Ref<Image> get_image() const override { return image; }
	};
	Ref<CpuTexture> texture;
	texture.instantiate();
	texture->image = Image::create_empty(1, 1, false, Image::FORMAT_RGBA8);
	texture->image->fill(Color(1, 0, 0));
	SpxPixelQuery::ImageCache cache;
	SpxPixelQuery::Snapshot first;
	first.texture = texture;
	REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(first, &cache));
	CHECK(cache.empty());
	REQUIRE(first.alpha_pyramid != nullptr);
	texture->image = Image::create_empty(1, 1, false, Image::FORMAT_RGBA8);
	texture->image->fill(Color(0, 0, 1, 0.5f));
	SpxPixelQuery::Snapshot second;
	second.texture = texture;
	REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(second, &cache));
	CHECK(cache.empty());
	REQUIRE(second.alpha_pyramid != nullptr);
	CHECK(second.alpha_pyramid != first.alpha_pyramid);
	CHECK((int)second.alpha_pyramid->levels[0].alpha_at(0, 0) == alpha_upper_bound_byte(second.image, 0, 0));
	CHECK(second.image->get_pixel(0, 0).b == 1.0f);
	CHECK(first.image->get_pixel(0, 0).r == 1.0f);
}

TEST_CASE("[SPX] Alpha pyramid stays lazy for a directly supplied CPU image") {
	SpxPixelQuery::Snapshot snapshot;
	snapshot.image = Image::create_empty(2, 1, false, Image::FORMAT_RGBAF);
	snapshot.image->set_pixel(0, 0, Color(0, 0, 0, 0.25f));
	snapshot.image->set_pixel(1, 0, Color(0, 0, 0, 0.75f));

	REQUIRE(SpxPixelQuery::load_image(snapshot));
	CHECK(snapshot.alpha_pyramid == nullptr);
	REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(snapshot));
	REQUIRE(snapshot.alpha_pyramid != nullptr);
	CHECK(snapshot.image_size == Vector2i(2, 1));
	CHECK((int)snapshot.alpha_pyramid->levels[0].alpha_at(0, 0) == 64);
	CHECK((int)snapshot.alpha_pyramid->levels[1].alpha_at(0, 0) == 192);
	CHECK((int)snapshot.alpha_pyramid->levels[2].alpha_at(0, 0) == 192);
}

TEST_CASE("[SPX] Sampling step one is final and does not require alpha pyramids") {
	SpxPixelQuery::Snapshot first;
	first.image = Image::create_empty(2, 2, false, Image::FORMAT_RGBA8);
	first.image->fill(Color(0, 0, 0, 0));
	first.image->set_pixel(1, 1, Color(1, 1, 1, 1));
	first.image_size = first.image->get_size();

	SpxPixelQuery::Snapshot second;
	second.image = Image::create_empty(2, 2, false, Image::FORMAT_RGBA8);
	second.image->fill(Color(0, 0, 0, 0));
	second.image->set_pixel(1, 1, Color(1, 1, 1, 1));
	second.image_size = second.image->get_size();

	CHECK(first.alpha_pyramid == nullptr);
	CHECK(second.alpha_pyramid == nullptr);
	CHECK(SpxPixelQuery::alpha_overlaps(first, second, Rect2i(0, 0, 2, 2), 0.05f, 1));

	second.image->set_pixel(1, 1, Color(0, 0, 0, 0));
	CHECK_FALSE(SpxPixelQuery::alpha_overlaps(first, second, Rect2i(0, 0, 2, 2), 0.05f, 1));
}

TEST_CASE("[SPX] Sampling steps two and four select matching refinement blocks") {
	SpxPixelQuery::Snapshot first;
	first.image = Image::create_empty(4, 4, false, Image::FORMAT_RGBA8);
	first.image->fill(Color(0, 0, 0, 0));
	first.image->set_pixel(1, 1, Color(1, 1, 1, 1));
	REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(first));

	SpxPixelQuery::Snapshot same_pixel;
	same_pixel.image = Image::create_empty(4, 4, false, Image::FORMAT_RGBA8);
	same_pixel.image->fill(Color(0, 0, 0, 0));
	same_pixel.image->set_pixel(1, 1, Color(1, 1, 1, 1));
	REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(same_pixel));

	// 步长 2 从 2x2 世界块开始，步长 4 从 4x4 世界块开始；两者最终都应细化到该像素。
	CHECK(SpxPixelQuery::alpha_overlaps(first, same_pixel, Rect2i(0, 0, 4, 4), 0.05f, 2));
	CHECK(SpxPixelQuery::alpha_overlaps(first, same_pixel, Rect2i(0, 0, 4, 4), 0.05f, 4));

	SpxPixelQuery::Snapshot different_pixel;
	different_pixel.image = Image::create_empty(4, 4, false, Image::FORMAT_RGBA8);
	different_pixel.image->fill(Color(0, 0, 0, 0));
	different_pixel.image->set_pixel(2, 1, Color(1, 1, 1, 1));
	REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(different_pixel));

	// 两个不透明像素位于同一个 4x4 粗块但世界位置不同，细化后不能产生误报。
	CHECK_FALSE(SpxPixelQuery::alpha_overlaps(first, different_pixel, Rect2i(0, 0, 4, 4), 0.05f, 2));
	CHECK_FALSE(SpxPixelQuery::alpha_overlaps(first, different_pixel, Rect2i(0, 0, 4, 4), 0.05f, 4));
}

TEST_CASE("[SPX] Coarse alpha refinement matches exact scan for every two by two binary pattern") {
	std::array<SpxPixelQuery::Snapshot, 16> patterns;
	for (int mask = 0; mask < 16; ++mask) {
		SpxPixelQuery::Snapshot &snapshot = patterns[(size_t)mask];
		snapshot.image = Image::create_empty(2, 2, false, Image::FORMAT_RGBA8);
		snapshot.image->fill(Color(0, 0, 0, 0));
		for (int bit = 0; bit < 4; ++bit) {
			if ((mask & (1 << bit)) != 0) {
				snapshot.image->set_pixel(bit % 2, bit / 2, Color(1, 1, 1, 1));
			}
		}
		REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(snapshot));
	}

	// 16 种图案两两组合，共覆盖 256 种像素重叠关系；步长 1 是逐像素精确结果。
	const Rect2i world_pixels(0, 0, 2, 2);
	for (int first_mask = 0; first_mask < 16; ++first_mask) {
		for (int second_mask = 0; second_mask < 16; ++second_mask) {
			INFO(first_mask);
			INFO(second_mask);
			const bool exact = SpxPixelQuery::alpha_overlaps(patterns[(size_t)first_mask], patterns[(size_t)second_mask], world_pixels, 0.0f, 1);
			CHECK(SpxPixelQuery::alpha_overlaps(patterns[(size_t)first_mask], patterns[(size_t)second_mask], world_pixels, 0.0f, 2) == exact);
			CHECK(SpxPixelQuery::alpha_overlaps(patterns[(size_t)first_mask], patterns[(size_t)second_mask], world_pixels, 0.0f, 4) == exact);
		}
	}
}

TEST_CASE("[SPX] Coarse alpha refinement matches exact scan with transforms flips and thresholds") {
	uint32_t random_state = 0x5A17C9E3U;
	const real_t alpha_values[] = { 0.0f, 0.0f, 0.0f, 0.0001f, 0.02f, 0.2f, 1.0f };
	const real_t scale_values[] = { 0.55f, 0.9f, 1.25f, -0.7f };
	const real_t alpha_scales[] = { 0.35f, 0.7f, 1.0f };
	const real_t thresholds[] = { 0.0f, 0.01f, 0.05f, 0.5f, 0.9f };
	const Rect2i world_pixels(-4, -4, 9, 9);

	for (int trial = 0; trial < 64; ++trial) {
		INFO(trial);
		const int width = 3 + (int)(next_differential_random(random_state) % 5U);
		const int height = 3 + (int)(next_differential_random(random_state) % 5U);

		auto make_snapshot = [&](SpxPixelQuery::Snapshot &r_snapshot) {
			r_snapshot.image = Image::create_empty(width, height, false, Image::FORMAT_RGBAF);
			for (int y = 0; y < height; ++y) {
				for (int x = 0; x < width; ++x) {
					const real_t alpha = alpha_values[next_differential_random(random_state) % (sizeof(alpha_values) / sizeof(alpha_values[0]))];
					r_snapshot.image->set_pixel(x, y, Color(1, 1, 1, alpha));
				}
			}

			// 直接设置世界到图片局部空间的逆变换，组合旋转、缩放、错切和平移。
			const real_t rotation = ((int)(next_differential_random(random_state) % 7U) - 3) * 0.19f;
			const real_t skew = ((int)(next_differential_random(random_state) % 5U) - 2) * 0.07f;
			const Vector2 scale(
					scale_values[next_differential_random(random_state) % (sizeof(scale_values) / sizeof(scale_values[0]))],
					scale_values[next_differential_random(random_state) % (sizeof(scale_values) / sizeof(scale_values[0]))]);
			const Vector2 origin(
					(real_t)width * 0.5f + ((int)(next_differential_random(random_state) % 5U) - 2) * 0.4f,
					(real_t)height * 0.5f + ((int)(next_differential_random(random_state) % 5U) - 2) * 0.4f);
			r_snapshot.inverse_transform = Transform2D(rotation, scale, skew, origin);
			r_snapshot.local_rect.position = Vector2(
					((int)(next_differential_random(random_state) % 5U) - 2) * 0.35f,
					((int)(next_differential_random(random_state) % 5U) - 2) * 0.35f);
			r_snapshot.flip_h = (next_differential_random(random_state) & 1U) != 0;
			r_snapshot.flip_v = (next_differential_random(random_state) & 1U) != 0;
			r_snapshot.collision_alpha_scale = alpha_scales[next_differential_random(random_state) % (sizeof(alpha_scales) / sizeof(alpha_scales[0]))];
			REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(r_snapshot));
		};

		SpxPixelQuery::Snapshot first;
		SpxPixelQuery::Snapshot second;
		make_snapshot(first);
		make_snapshot(second);

		// 粗查询只允许减少工作量，不允许改变精确逐像素扫描给出的布尔结果。
		for (real_t threshold : thresholds) {
			INFO(threshold);
			const bool exact = SpxPixelQuery::alpha_overlaps(first, second, world_pixels, threshold, 1);
			CHECK(SpxPixelQuery::alpha_overlaps(first, second, world_pixels, threshold, 2) == exact);
			CHECK(SpxPixelQuery::alpha_overlaps(first, second, world_pixels, threshold, 4) == exact);
		}
	}
}

TEST_CASE("[SPX] Alpha pyramid world blocks follow inverse transforms and flips") {
	SpxPixelQuery::Snapshot snapshot;
	snapshot.image = Image::create_empty(2, 1, false, Image::FORMAT_RGBA8);
	snapshot.image->fill(Color(0, 0, 0, 0));
	snapshot.image->set_pixel(0, 0, Color(1, 1, 1, 1));
	snapshot.inverse_transform = Transform2D(0, Vector2(-10, 0));
	REQUIRE(SpxPixelQuery::ensure_alpha_pyramid(snapshot));

	CHECK(SpxPixelQuery::may_have_alpha(snapshot, Rect2i(10, 0, 1, 1), 0.05f));
	snapshot.flip_h = true;
	CHECK_FALSE(SpxPixelQuery::may_have_alpha(snapshot, Rect2i(10, 0, 1, 1), 0.05f));
}

TEST_CASE("[SPX] Scene colors blend premultiplied pen pixels between sprites and backdrop") {
	using SpxPixelQuery::Layer;
	Layer backdrop = solid_layer(Color(0, 1, 0, 1), Layer::BACKDROP);
	backdrop.tree_index = 100;
	Layer pen = solid_layer(Color(0.5, 0, 0, 0.5), Layer::PEN);
	pen.pixel_query.image_premultiplied = true;
	Layer sprite = solid_layer(Color(0, 0, 1, 1), Layer::SPRITE);
	std::vector<Layer> layers{backdrop, pen, sprite};
	auto sort_layers = [&]() {
		std::sort(layers.begin(), layers.end(), [](const Layer &a, const Layer &b) {
			return a.in_front_of(b);
		});
	};
	sort_layers();
	CHECK(layers[0].order == Layer::SPRITE);
	CHECK(layers[1].order == Layer::PEN);
	CHECK(layers[2].order == Layer::BACKDROP);
	CHECK(SpxPixelQuery::composite(layers, Vector2(0.5, 0.5)) == Color(0, 0, 1, 1));

	layers[0].pixel_query.collision_alpha_scale = 0.25;
	CHECK(SpxPixelQuery::composite(layers, Vector2(0.5, 0.5)) == Color(0.375, 0.375, 0.25, 1));
	layers[0].z_index = -1;
	sort_layers();
	CHECK(SpxPixelQuery::composite(layers, Vector2(0.5, 0.5)) == Color(0.5, 0.5, 0, 1));
}

TEST_CASE("[SPX] Scene colors keep transparent and tied layer ordering") {
	using SpxPixelQuery::Layer;
	Layer transparent = solid_layer(Color(1, 0, 0, 0), Layer::SPRITE);
	transparent.z_index = 2;
	Layer half = solid_layer(Color(0, 0, 1, 0.5), Layer::SPRITE);
	half.z_index = 1;
	Layer backdrop = solid_layer(Color(0, 1, 0, 1), Layer::BACKDROP);
	std::vector<Layer> layers{ transparent, half, backdrop };
	CHECK(SpxPixelQuery::composite(layers, Vector2(0.5, 0.5)) == Color(0, 0.5, 0.5, 1));

	transparent.pixel_query.image->fill(Color(1, 0, 0, 1));
	CHECK(SpxPixelQuery::composite(layers, Vector2(0.5, 0.5)) == Color(1, 0, 0, 1));

	layers[0].pixel_query.image->fill(Color(0, 0, 0, 0));
	layers[1].pixel_query.image->fill(Color(0, 0, 0, 0));
	layers[2].pixel_query.image->fill(Color(0, 0, 0, 0));
	CHECK(SpxPixelQuery::composite(layers, Vector2(0.5, 0.5)) == Color(1, 1, 1, 0));

	Layer first = solid_layer(Color(1, 0, 0, 1), Layer::SPRITE);
	Layer last = solid_layer(Color(0, 0, 1, 1), Layer::SPRITE);
	first.tree_index = 1;
	last.tree_index = 2;
	layers = { first, last };
	std::sort(layers.begin(), layers.end(), [](const Layer &a, const Layer &b) {
		return a.in_front_of(b);
	});
	CHECK(SpxPixelQuery::composite(layers, Vector2(0.5, 0.5)) == Color(0, 0, 1, 1));
}

TEST_CASE("[SPX] Premultiplied snapshots apply opacity once and retain world transforms") {
	SpxPixelQuery::Snapshot snapshot = solid_layer(Color(0.5, 0, 0, 0.5), SpxPixelQuery::Layer::PEN).pixel_query;
	snapshot.image_premultiplied = true;
	snapshot.inverse_transform = Transform2D(0, Vector2(-10, -20));
	snapshot.collision_alpha_scale = 0.5;
	Color color;
	CHECK(SpxPixelQuery::sample_premultiplied(snapshot, Vector2(10.5, 20.5), color));
	CHECK(color == Color(0.25, 0, 0, 0.25));
	CHECK_FALSE(SpxPixelQuery::sample_premultiplied(snapshot, Vector2(0.5, 0.5), color));
}

} // namespace TestSpxPixelQuery

#endif // TEST_SPX_PIXEL_QUERY_H
