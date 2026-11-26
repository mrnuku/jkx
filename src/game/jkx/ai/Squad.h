#pragma once

class jkxStormtrooper;

namespace jk2 {
// Outcast ai.h, AI_Utils.cpp and AI_Stormtrooper.cpp.
enum class squadState_t {
	IDLE,
	STAND_AND_SHOOT,
	RETREAT,
	COVER,
	TRANSITION,
	POINT,
	SCOUT,
	COUNT
};

struct squad_t {
	int					  target;
	int					  commander;
	int					  team;
	int					  nextValidation;
	int					  nextDecision;
	int					  activeMember;
	int					  lastSeen;
	int					  lastClearShot;
	int					  morale;
	int					  moraleAdjust;
	int					  moraleDebounce;
	int					  stateCounts[ static_cast<int>( squadState_t::COUNT ) ];
	idVec3				  lastPosition;
	idStaticList<int, 31> members;
};

int CurrentSquadSize( const idEntity &actor );
squad_t *CombatSquad( jkxStormtrooper &self );
void SaveSquads( idSaveGame &save );
void RestoreSquads( idRestoreGame &save );
void ClearSquads( );
}
