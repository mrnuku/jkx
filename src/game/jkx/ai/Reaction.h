// Copyright (C) 2026 JKX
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

// Only named bosses use CONFUSE. Ordinary Jedi spend an extra draw
// choosing between a taunt and a gloat before picking the numbered line.
template<class Random> constexpr const char *JediResistanceCue( bool boss, Random &random ) {
	return boss ? "snd_confuse" : random( 2 ) ? "snd_taunt" : "snd_gloat";
}

constexpr bool JediVictorySide( bool friendly, bool academyKyle, int flags, bool killedPlayer ) {
	return !friendly || ( academyKyle && ( flags & 1 ) && killedPlayer );
}

enum class gloatStep_t {
	Walk,
	Stop,
	Speak,
	Done
};

// Jedi_Attack uses -1 while approaching the corpse and -2 once the line
// has been requested. Reaching it early expires the timer for the next think.
constexpr gloatStep_t JediApproachVictoryJK3( int now, int &walkTime, int &deadline, bool walk ) {
	if ( walkTime >= 0 && walkTime < now ) {
		deadline = now + 10000;
		walkTime = -1;
	}
	if ( deadline >= now ) {
		if ( walk ) {
			return gloatStep_t::Walk;
		}
		deadline = now;
		return gloatStep_t::Stop;
	}
	if ( walkTime == -1 ) {
		walkTime = -2;
		return gloatStep_t::Speak;
	}
	return gloatStep_t::Done;
}

} // namespace jkx
