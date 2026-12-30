// Copyright (C) 2026 JKX
#pragma once

class jkxNPC;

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
	int ClosestBuddy( const idEntity &member ) const;
	int					  enemySpawnId;
	int					  commanderSpawnId;
	int					  team;
	int					  memberValidateTime;
	int					  nextDecision;
	int					  activeMemberNum;
	int					  lastSeenEnemyTime;
	int					  lastClearShotTime;
	int					  morale;
	int					  moraleAdjust;
	int					  moraleDebounce;
	int					  stateCounts[ static_cast<int>( squadState_t::COUNT ) ];
	idVec3				  enemyLastSeenPos;
	idStaticList<int, 31> members;
};

jkxNPC *CurrentCommander( const idEntity &actor );
int CurrentSquadSize( const idEntity &actor );
void CurrentSquadStats( int &count, int &largest );
void SquadMemberKilled( jkxNPC &actor );
squad_t *CombatSquad( jkxNPC &self );
void SaveSquads( idSaveGame &save );
void RestoreSquads( idRestoreGame &save );
void ClearSquads( );
}
