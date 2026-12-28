// Copyright (C) 2026 JKX
#pragma once

#include "FlybyPolicy.h"

class jkxFlyby : public idMover {
public:
	CLASS_PROTOTYPE( jkxFlyby );

	~jkxFlyby( ) override;
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;
	void Hide( ) override;
	void Show( ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

private:
	void Event_Activate( idEntity *activator );
	void Event_Flyby( );
	void TieFighterThink( idPlayer &player );
	void TieBomberThink( idPlayer &player );
	void ClearLight( );

	jkx::flyby_t mode				  = jkx::flyby_t::INACTIVE;
	idVec3		 previousOrigin		  = vec3_origin;
	int			 attackDebounceTime	  = 0;
	int			 flySoundDebounceTime = 0;
	int			 light				  = -1;
};
