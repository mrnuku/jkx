// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// The lateral escape is only chosen between the two inclusive forward dots.
constexpr int JediKnockdownForwardJK3( float forward ) {
	return forward >= 0.4f ? 1 : forward <= -0.4f ? -1 : 0;
}
} // namespace jkx
