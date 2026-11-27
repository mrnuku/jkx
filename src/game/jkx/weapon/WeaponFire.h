#pragma once
#include "JK2CombatPolicy.h"

class idProjectile;

// Retail Outcast weapon names; SDK player slots remain separate.
namespace jkx {

struct weaponFireProfile_t {
	float spread;
	int	  cadence;
	int	  cost;
	int	  projectiles  = 1;
	float power		   = 1.0f;
	int	  charge	   = 1;
	float impactCharge = 0.0f;
};
}

class jkxWeaponFire {
public:
	static jk2::weapon_t FromClass( const char *name );
	static jk2::weapon_t Equipped( const idEntity &target );
	static jk2::weapon_t FromDefinition( const char *name );
	static const char *AttackName( jk2::weapon_t weapon );
	static jk2::weapon_t FromAttack( const char *name );
	static const char *DefinitionName( jk2::weapon_t weapon );
	static const idDict *Definition( jk2::weapon_t weapon );
	static jkx::weaponFireProfile_t Profile( jk2::weapon_t weapon, bool alternate, int heldMsec = 0 );
	static void SelectAfterEmpty( idPlayer &player, jk2::weapon_t empty );
	static bool Charges( jk2::weapon_t weapon, bool alternate );
	static idVec3 Direction( const idMat3 &aim, float spread, bool flechette, bool grenade, int pellet );
	static void PrepareProjectile( idProjectile &projectile, bool flechette, float impactCharge );
	static void FinishProjectile( idProjectile &projectile, int thermalCharge = 3 );
	static void PrepareHitscan( idDict &attack, jk2::weapon_t weapon, bool alternate, int charge );
	static bool GuideRocket( idProjectile &projectile, idEntity *target, int lockMsec );
	static void ShotShaderParms( idEntity &model, float diversity );
	static bool StrikeBaton( idActor &owner, const idVec3 &origin, const idVec3 &direction );
};
