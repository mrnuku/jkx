// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
enum taunt_t {
	TAUNT_TAUNT,
	TAUNT_BOW,
	TAUNT_MEDITATE,
	TAUNT_FLOURISH,
	TAUNT_GLOAT
};

struct tauntAnim_t {
	const char *clip;
	int			blades; // -1 extinguish, 0 unchanged, 1 ignite
};
} // namespace jkx
