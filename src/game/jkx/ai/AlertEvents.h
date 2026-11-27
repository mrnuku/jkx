#pragma once

#include "AlertSenses.h"

namespace jk2 {

struct alertEvent_t {
	idVec3		 position;
	float		 radius;
	alertLevel_t level;
	alertType_t	 type;
	int			 ownerSpawnId;
	int			 id;
	int			 time;
	bool		 needLOS;
};

void AddAlertEvent( idEntity &owner, const idVec3 &position, float radius, alertLevel_t level, alertType_t type,
					bool needLOS = false );
const alertEvent_t *CheckAlertEvents( const idActor &actor, int lastId = -1, alertLevel_t minimum = alertLevel_t::MINOR,
									  bool requireOwner = false );
void ThrownSaberAlert( idActor &owner, const idVec3 &position, float bladeLength );
void PlayerFootstepAlert( idPlayer &player );
void RecordSightTurn( idActor &actor, const idAngles &before, const idAngles &after );
float SightTurn( const idActor &actor );
void ClearAlertEvents( );
void SaveAlertEvents( idSaveGame &save );
void RestoreAlertEvents( idRestoreGame &save );
}
