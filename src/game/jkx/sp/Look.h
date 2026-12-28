// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr float LookItemRating( float distance, float facing, bool key ) {
	return ( 1.0f - distance / 256.0f ) * facing * ( key ? 2.0f : 1.0f );
}

constexpr bool LookAtCorpse( bool academy, bool attack, bool focus ) {
	return !attack && !( academy && focus );
}

constexpr bool LookAtHealth( bool academy, bool rage, int health, int maximum ) {
	return health < maximum && !( academy && rage );
}

constexpr float LookTorsoAngle( float existing, float gaze ) {
	return existing != 0.0f ? ( existing + gaze ) * 0.5f : gaze;
}
}
