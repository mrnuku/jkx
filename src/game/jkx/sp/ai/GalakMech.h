// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/NPC.h"
#include "GalakShield.h"

class jkxGalakMech : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxGalakMech );
	CLASS_STATES_PROTOTYPE( jkxGalakMech );

public:
	static void RecordOpponentDeath( idEntity *killer, idActor &victim );
	void Muzzle( const char *tag, idVec3 &point, idMat3 &axis );
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	~jkxGalakMech( ) override;
	void Hide( ) override;
	void Spawn( );
	void Think( ) override;
	bool ShieldActive( ) const;
	bool PickupArmor( int quantity );
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	void AdjustHealthByDamage( int damage ) override;
	void Save( idSaveGame *out ) const;
	void Restore( idRestoreGame *in );

private:
	idRenderModel *shieldModel	= NULL;
	qhandle_t	   shieldHandle = -1;
	void PresentShield( );
	void ClearShield( );
	jk2::galakShield_t shield;
	int				   generatorDamage = 0;
	bool			   quarterDamage   = false;
	bool			   generatorHit	   = false;
	void ResizeHull( );
	bool CheckActions( ) override;
	stateResult_t State_Galak( const stateParms_t &parms );
	int Pose( const char *name, bool torso = false );
	void Surface( const char *name, bool show );
	void Cockpit( bool open );
	void Explosion( const char *tag, bool smallBlast );
	void Dying( );
	void Gloat( idActor &victim );
	void Laser( );
	void StopLaser( );
	void TrackLaser( bool damageTick );
	void Strike( idActor &target, int attack );
	bool Lob( const idVec3 &start, idEntity &target, idVec3 &velocity );
	void Fight( idEntity &target );
};
