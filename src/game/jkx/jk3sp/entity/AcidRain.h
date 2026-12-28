// Copyright (C) 2026 JKX
#pragma once

class idActor;

namespace jkx {
enum class acidResponse_t {
	DAMAGE,
	PROTECT,
	PROTECTED
};

constexpr acidResponse_t AcidResponse( bool npc, int protectRank, bool active ) {
	if ( !npc || protectRank <= 0 ) {
		return acidResponse_t::DAMAGE;
	}
	return active ? acidResponse_t::PROTECTED : acidResponse_t::PROTECT;
}

constexpr int AcidPainDelay( float draw, float fizzChance ) {
	return int( 200 + 10000.0f * draw * fizzChance );
}

void CheckAcidRain( idActor &actor );
void AcidDamage( idActor &actor );
}
