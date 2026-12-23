#pragma once

namespace jkx {
struct groundHullJK3MP_t {
	float radius;
	float height;
};

// BG_VehicleAdjustBBoxForOrientation requires all three dimensions, even
// though the ground hull is square and only uses width for its footprint.
constexpr groundHullJK3MP_t GroundHullJK3MP( bool airborneType, float length, float width, float height ) {
	return !airborneType && length > 0.0f && width > 0.0f && height > 0.0f ? groundHullJK3MP_t{ width * 0.5f, height }
																		   : groundHullJK3MP_t{ 0.0f, 0.0f };
}
} // namespace jkx
