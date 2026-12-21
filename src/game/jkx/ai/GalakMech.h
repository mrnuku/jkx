#pragma once

#include "NPC.h"
#include "GalakShield.h"

class jkxGalakMech : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxGalakMech );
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
	jk2::galakShield_t shield;
	int				   generatorDamage = 0;
	bool			   quarterDamage   = false;
	bool			   generatorHit	   = false;
	void ResizeHull( );
};
