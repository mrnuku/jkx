#pragma once

namespace jkx {
constexpr bool GuardFacesMissileSP( float horizontalDot ) {
	return horizontalDot > 0.2f;
}

// G_RunMissile tests interception before G_MissileImpact rolls to reflect.
// Raven draws inclusively from zero through the square of the defense rank.
constexpr int GuardDrawBoundJK3SP( int defense ) {
	return defense * defense + 1;
}

// Academy G_MissileImpact uses a single inclusive roll. Speed improves
// an existing defense but never grants the ability to deflect by itself.
constexpr int ReflectionChanceJK3SP( int defense, int speed ) {
	const int chance = defense == 3 ? 10 : defense == 2 ? 3 : defense == 1 ? 1 : 0;
	return chance ? chance + speed * 2 : 0;
}
} // namespace jkx
