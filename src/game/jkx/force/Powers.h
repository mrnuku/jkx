// Copyright (C) 2026 JKX
#pragma once
#include "../jk3sp/force/Policy.h"

namespace jkx {
inline bool AcademyForce( const idEntity &actor ) {
	return GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK3SP;
}

inline int ActiveRank( const idEntity &actor, campaignPower_t power ) {
	const campaignPowerDef_t &def	= campaignPowers[ int( power ) ];
	const int				  until = actor.spawnArgs.GetInt( def.until );
	return until && until >= gameLocal.time && AcademyForce( actor )
			   ? idMath::ClampInt( 0, 3, actor.spawnArgs.GetInt( def.level ) )
			   : 0;
}

inline bool RageRecoveryActive( const idEntity &actor ) {
	return actor.spawnArgs.GetInt( "force_rage_recovery" ) > gameLocal.time && AcademyForce( actor );
}

inline bool UsingCampaignPower( const idActor &actor ) {
	for ( const campaignPowerDef_t &def : campaignPowers ) {
		if ( actor.spawnArgs.GetInt( def.until ) > 0 ) {
			return true;
		}
	}
	return false;
}

inline void ForcePowerDrain( idActor &actor, int amount ) {
	if ( actor.IsType( idPlayer::Type ) && amount > 0 ) {
		actor.spawnArgs.SetInt( "forcePower", Max( 0, actor.spawnArgs.GetInt( "forcePower", "100" ) - amount ) );
	}
}

inline bool ForceClass( const idEntity &target, const char *name ) {
	return !idStr::Icmp( target.spawnArgs.GetString( "npc_class", target.GetEntityDefName( ) ), name );
}

inline bool LongShockClassSP( const idEntity &target ) {
	static const char *const classes[] = { "atst",	   "gonk",	"r2d2",	  "r5d2",	"mark1",  "mark2",		 "mouse",
										   "protocol", "probe", "seeker", "remote", "sentry", "interrogator" };
	for ( const char *name : classes ) {
		if ( ForceClass( target, name ) ) {
			return true;
		}
	}
	return false;
}

inline bool MechanicalForceTargetSP( const idEntity &target ) {
	return target.spawnArgs.GetBool( "droid" ) || ForceClass( target, "galakmech" ) ||
		   ForceClass( target, "galak_mech" ) || ForceClass( target, "saber_droid" ) ||
		   ForceClass( target, "assassin_droid" ) || LongShockClassSP( target );
}

inline bool CanHoldJK3( const idEntity &target, bool drain ) {
	if ( MechanicalForceTargetSP( target ) || ForceClass( target, "vehicle" ) ||
		 ForceClass( target, "sand_creature" ) || target.spawnArgs.GetBool( "emplaced" ) ||
		 ForceClass( target, "hazard_trooper" ) || ForceClass( target, "rancor" ) || ForceClass( target, "wampa" ) ) {
		return false;
	}
	return !drain ||
		   !( ForceClass( target, "minemonster" ) || ForceClass( target, "rockettrooper" ) ||
			  ForceClass( target, "lizard" ) || ForceClass( target, "murjj" ) || ForceClass( target, "swamp" ) );
}

bool ForceDrainJK3( idActor &actor, const idVec3 &forward, bool held );
bool ForcePowerStartJK3( idActor &actor, campaignPower_t power );
void ForcePowerStopJK3( idActor &actor, campaignPower_t power );

inline void StopForceDefenses( idActor &actor ) {
	if ( AcademyForce( actor ) ) {
		ForcePowerStopJK3( actor, campaignPower_t::Protect );
		ForcePowerStopJK3( actor, campaignPower_t::Absorb );
	}
}
void ForcePowersUpdateJK3( idActor &actor, bool allowed );
int AbsorbConversion( idEntity &target, int level, int spent );
int ForceDamage( idActor &actor, const idEntity *attacker, const idDict &def, int damage );
} // namespace jkx
