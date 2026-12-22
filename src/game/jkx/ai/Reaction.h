#pragma once

namespace jkx {

enum class painTarget_t {
	Keep,
	Acquire,
	RememberOnPlayer
};

// NPC_CheckAttacker only replaces a living enemy on saber against saber.
// Its final difficulty roll changes the player's enemy, not the victim's.
constexpr painTarget_t PainTarget( bool locked, bool untargetable, bool same, bool liveEnemy, bool saberDuel,
								   bool playerHit ) {
	if ( locked || untargetable || same ) {
		return painTarget_t::Keep;
	}
	if ( !liveEnemy || saberDuel ) {
		return painTarget_t::Acquire;
	}
	return playerHit ? painTarget_t::RememberOnPlayer : painTarget_t::Keep;
}

constexpr bool RememberPain( int skill, float draw ) {
	return draw > ( skill == 0 ? 0.9f : skill == 1 ? 0.5f : 0.0f );
}

constexpr int ConfusionCue( bool alive, bool alert, bool investigating, int draw ) {
	return !alive ? 0 : alert ? 2 + draw : investigating ? 1 : 0;
}

} // namespace jkx
