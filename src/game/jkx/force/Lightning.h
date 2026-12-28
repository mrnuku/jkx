// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Academy's ForceLightningCheck2Handed counts a saber only while it is lit.
constexpr bool ForceLightningCheck2Handed( bool armed, bool melee, bool saber, bool lit ) {
	return !armed || melee || ( saber && !lit );
}

constexpr bool TwoHandedLightningSP( bool academy, int rank, bool handsFree ) {
	return academy && rank >= 3 && handsFree;
}

// Outcast explicitly requests START on activation. Academy calls ForceLightningAnim
// immediately, so START only runs if another caller already requested that pose.
constexpr bool HoldLightningSP( bool academy, int rank, bool activation, bool playingStart ) {
	return rank >= 2 && ( academy || !activation ) && !playingStart;
}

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
