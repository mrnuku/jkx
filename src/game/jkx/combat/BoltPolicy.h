// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr bool ValidBoltWeights( int count ) {
	return count >= 1 && count <= 4;
}

constexpr int MAX_BOLT_ENTITIES = 128;

} // namespace jkx
