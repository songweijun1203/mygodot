#pragma once
#include <cstdint>

using Object_t = int64_t;

struct XVec2{
	float x{};
	float y{};
};

struct XVec3{
	float x{};
	float y{};
	float z{};
};

struct XVec4{
	float x{};
	float y{};
	float z{};
	float w{};
};

struct XRect2{
	XVec2 position{};
	XVec2 size{};
};


// Godot Key 的特殊键编码：SPECIAL = 1 << 22。
// SpxInputProxy 会把方向键转换为这些值后传入回调。
enum class Keys : int64_t {
	left = (1LL << 22) | 0x0F,  // Godot Key::LEFT  = 0x40000F = 4194319
	up = (1LL << 22) | 0x10,    // Godot Key::UP    = 0x400010 = 4194320
	right = (1LL << 22) | 0x11, // Godot Key::RIGHT = 0x400011 = 4194321
	down = (1LL << 22) | 0x12,  // Godot Key::DOWN  = 0x400012 = 4194322
	space = 0x20,               // Godot Key::SPACE = 0x20 = 32

	// Godot 字母键即大写字母的 ASCII 码，无 SPECIAL 位，直接照排 a~z。
	a = 0x41, b = 0x42, c = 0x43, d = 0x44, e = 0x45, f = 0x46,
	g = 0x47, h = 0x48, i = 0x49, j = 0x4A, k = 0x4B, l = 0x4C,
	m = 0x4D, n = 0x4E, o = 0x4F, p = 0x50, q = 0x51, r = 0x52,
	s = 0x53, t = 0x54, u = 0x55, v = 0x56, w = 0x57, x = 0x58,
	y = 0x59, z = 0x5A,
};

enum class MouseKey:int64_t{
	none =0,
	left=1,
	right=2,
	middle=4
};

enum class PhysicsMode {
    NoPhysics = 0,
    Kinematic = 1,
    Dynamic = 2,
    Static = 3,
};

struct Matrix3f{
	float colo[3];
	float col1[3];
	float col2[3];
};
