#pragma once

#include "AlertSenses.h"
#include "../movement/Stride.h"

namespace jkx {

struct alertEvent_t {
	idVec3		 position;
	float		 radius;
	alertLevel_t level;
	alertType_t	 type;
	int			 ownerSpawnId;
	int			 id;
	int			 time;
	bool		 needLOS;
	float		 addLight;
};

void AddAlertEvent( idEntity &owner, const idVec3 &position, float radius, alertLevel_t level, alertType_t type,
					bool needLOS = false, float addLight = 0.0f );
const alertEvent_t *CheckAlertEvents( idActor &actor, int ignoreAlert = -1, alertLevel_t minimum = alertLevel_t::MINOR,
									  bool requireOwner = false, alertSense_t sense = alertSense_t::BOTH );
void ThrownSaberAlert( idActor &owner, const idVec3 &position, float bladeLength );
void PlayerFootstepAlert( idPlayer &player, footfall_t contact, int water );
void RecordSightTurn( idActor &actor, const idAngles &before, const idAngles &after );
float SightTurn( const idActor &actor );
void ClearAlertEvents( );
void SaveAlertEvents( idSaveGame &save );
void RestoreAlertEvents( idRestoreGame &save );
}
