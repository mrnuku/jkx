// Copyright (C) 2026 JKX
#pragma once

class jkxIonCannon : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxIonCannon );
	~jkxIonCannon( ) override;

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	bool Shielded( ) const;
	bool HitShield( const idDict &missile );

private:
	void Event_Activate( idEntity *activator );
	void ScheduleShot( );
	void Fire( );
	void UpdateShield( );
	void FreeShield( );

	bool enabled		  = false;
	int	 nextThink		  = 0;
	int	 count			  = 0;
	int	 painDebounceTime = 0;
	int	 shieldHandle	  = -1;
};
