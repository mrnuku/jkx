// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// tr_light uses these levels instead of sampling the map light grid for
// RDF_NOWORLDMODEL. The minimum ambient add applies to every entity.
constexpr float HudModelLight( bool sun ) {
	return ( sun ? 150.f : 150.f + 32.f ) / 255.f;
}

constexpr float HudModelDistance( float height ) {
	return .5f * height / .268f;
}

} // namespace jkx
