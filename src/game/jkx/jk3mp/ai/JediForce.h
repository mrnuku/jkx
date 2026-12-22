#pragma once

#include "Jedi.h"
#include "../../ai/JediRage.h"
#include "../../mp/MovementSpeed.h"

namespace jkx {

constexpr bool JediPowerHeldJK3MP( bool active, int level ) {
	return active && level > 1;
}

constexpr bool JediWoundedJK3MP( int health, int maximum ) {
	return health < maximum * 0.75f;
}

// codemp calls Q_irand(0,-2). Its signed product is shifted by 15
// without sorting the endpoints, yielding -1 for any nonzero draw.
constexpr int JediRecoveringRageJK3MP( int draw ) {
	return draw ? -1 : 0;
}

// BG_AdjustClientSpeed applies to non-vehicle NPCs. Both local steering
// and native route movement already include the unmodified base speed.
constexpr float JediSpeedScaleJK3MP( bool backwardRun, bool grip, bool speed, bool gripped, bool rage,
									 bool recovering ) {
	speedMP_t movement( true, 1 );
	movement.Force( backwardRun, grip, speed ? 1.7f : 1.0f, false, gripped, rage, recovering );
	return movement.speed;
}

// The three switch cases in Jedi_Attack fall through to chance = 1.
template<class Random>
constexpr bool JediMatchSpeedJK3MP( Random &draw, int rank, int skill, bool tavion, bool desann, bool playerSpeed,
									bool active ) {
	return ( tavion || ( skill && ( desann || rank >= jk2::RANK_CREWMAN +
														  draw( jk2::RANK_CAPTAIN - jk2::RANK_CREWMAN + 1 ) ) ) ) &&
		   playerSpeed && !active && !draw( 2 );
}

} // namespace jkx
