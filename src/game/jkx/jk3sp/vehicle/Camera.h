// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr float PullbackJK3SP( float range, float distance, float dot ) {
	return distance > range && distance < 400 && dot < -0.5f ? distance : range;
}
} // namespace jkx
