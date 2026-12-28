// Copyright (C) 2026 JKX
#pragma once
#include "JK2CombatPolicy.h"

class idProjectile;

// Retail Outcast weapon names; SDK player slots remain separate.
namespace jkx {

struct weaponFireProfile_t {
	float spread;
	int	  fireTime;
	int	  energyPerShot;
	int	  numProjectiles = 1;
	float power		   = 1.0f;
	int	  charge	   = 1;
	float impactCharge = 0.0f;
};
}

class jkxWeaponFire {
public:
	static jkx::weapon_t FromClass( const char *name );
	static jkx::weapon_t Equipped( const idEntity &target );
	static jkx::weapon_t FromDefinition( const char *name );
	static const char *AttackName( jkx::weapon_t weapon );
	static jkx::weapon_t FromAttack( const char *name );
	static const char *DefinitionName( jkx::weapon_t weapon );
	static const idDict *Definition( jkx::weapon_t weapon );
	static int AmmoMaximumSP( const idEntity &owner, const char *reserve, int fallback );
	static jkx::weaponFireProfile_t Profile( const idEntity &wielder, jkx::weapon_t weapon, bool altFire,
											 int heldMsec = 0, int availableAmmo = -1 );
	static bool AutoSelectSP( idPlayer &player, int held, int picked );
	static int RetailWeaponSlotSP( idPlayer &player, int number );
	static int CycleWeaponSP( idPlayer &player, int originalSlot, bool next );
	static int DirectedWeaponSP( idPlayer &player, int originalSlot, int requestedSlot, bool cycleReady );
	static void OutOfAmmoChange( idPlayer &player, jkx::weapon_t empty );
	static bool HoldCharge( idPlayer &player, int start );
	static bool Charges( jkx::weapon_t weapon, bool altFire );
	static idVec3 CalcMuzzlePointMP( jkx::weapon_t weapon, bool academy, const idVec3 &eye, const idMat3 &aim );
	static idVec3 BowcasterShot( const idEntity &shooter, const idMat3 &aim, bool altFire, int bolt, int count,
								 float npcSpread, float &speed );
	static idVec3 BowcasterDirection( const idMat3 &aim, bool altFire, int bolt, int count, float npcSpread,
									  bool predictFan = false );
	static idVec3 Direction( const idMat3 &aim, float spread, bool flechette, bool grenade, int pellet );
	static void PrepareProjectile( idProjectile &projectile, jkx::weapon_t weapon, float impactCharge, bool alternate );
	static void FinishProjectile( idProjectile &projectile, jkx::weapon_t weapon, int heldMsec = 0 );
	static void PrepareHitscan( idDict &attack, jkx::weapon_t weapon, bool altFire, int charge );
	static bool GuideRocket( idProjectile &projectile, idEntity *target, int lockMsec );
	static void ShotShaderParms( idEntity &model, float diversity );
	static bool FireStunBaton( idEntity &owner, const idVec3 &origin, const idVec3 &direction );
	static bool FireStunBatonMP( idEntity &owner, const idVec3 &eye, const idMat3 &axis, const idVec3 &direction );
	static idEntity *TraceMeleeMP( idEntity &owner, const idVec3 &eye, const idMat3 &axis, trace_t &trace );
	static void ConcussionImpactJK3MP( idEntity &owner, idEntity &victim, const idVec3 &direction );
};
