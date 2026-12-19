#pragma once

namespace jkx {
// Raven ForceShootLightning checks the nearest point on the bounds for
// range, but aims the cone at their center. The outer edge is excluded.
inline constexpr float lightningRadiusSP = 512.0f;
inline constexpr float lightningRadiusMP = 300.0f;

constexpr bool LightningTarget( float distance, float dot, float radius ) {
	return distance < radius && dot >= 0.5f;
}

// A caster can still hit their own thermal detonators in the area pass.
constexpr bool LightningProjectileTarget( bool owned, bool thermal ) {
	return !owned || thermal;
}
} // namespace jkx
