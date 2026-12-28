// Copyright (C) 2026 JKX
#pragma once

#include "Death.h"
#include "Pain.h"
#include "LedgeDive.h"

namespace jkx {
struct deathReaction_t {
	ledgeDive_t launch;
};

// The live animator still owns the interrupted pose here. Killed may clear
// the channels and replace the physics object before the impulse is applied.
inline deathReaction_t DeathReaction( idActor &actor, hitLoc_t hit, int damage, const char *damageDefName ) {
	deathReaction_t result;
	if ( actor.spawnArgs.GetBool( "saber_hand_finisher" ) || actor.spawnArgs.GetBool( "guiltDeath" ) ) {
		return result;
	}
	const bool humanoid =
		actor.GetAnimator( )->GetAnim( "BOTH_DEATH1" ) && actor.GetAnimator( )->GetAnim( "BOTH_PAIN12" );
	deathMotion_t motion;
	const char	 *clip = NULL;
	if ( humanoid && !FallingDeath( actor, damageDefName ) ) {
		clip = CheckSpecialDeathAnim( actor, &motion );
	}
	if ( !clip ) {
		if ( !gameLocal.isMultiplayer ) {
			result.launch = DeathLedgeDive( actor, true, damageDefName );
		}
		if ( humanoid ) {
			clip = PickDeathAnim( actor, hit, damage, damageDefName, result.launch.level,
								  result.launch.level ? &result.launch.velocity : NULL, &motion );
		}
	}
	if ( clip ) {
		actor.spawnArgs.SetInt( "death_pose", DeathPoseId( clip ) );
		if ( ( motion.thrown || motion.lift ) && !result.launch.level ) {
			result.launch.level	   = 1;
			result.launch.velocity = actor.GetPhysics( )->GetLinearVelocity( );
		}
		if ( motion.lift && result.launch.level && result.launch.velocity.z > 0 && result.launch.velocity.z < 100 ) {
			result.launch.velocity.z = 100;
		}
	}
	if ( g_debugDamage.GetBool( ) ) {
		gameLocal.Printf( "JKX_DEATH_REACTION actor=%s hit=%d pose=%d clip=%s launch=%d\n", actor.GetName( ), hit,
						  actor.SelectedDeathPose( ), clip ? clip : "native", result.launch.level );
	}
	return result;
}

inline void ApplyDeathReaction( idActor &actor, const deathReaction_t &reaction ) {
	ApplyLedgeDive( actor, reaction.launch );
}
}
