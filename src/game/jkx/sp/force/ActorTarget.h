#pragma once

#include "../../ai/GalakMech.h"
#include "../../ai/GroundDroid.h"
#include "../../ai/ImperialProbe.h"
#include "../../ai/Interrogator.h"
#include "../../ai/Sentry.h"
#include "../../ai/Stormtrooper.h"
#include "../../force/Powers.h"
#include "../../jk3sp/force/ThrowDefense.h"
#include "Channels.h"
#include "../LookEnemy.h"

namespace jkx {

// Converted subclasses can have a character-specific name in place of
// the class token. Check both the actual receiver and its class metadata.
inline bool MechanicalActorSP( const idEntity &target ) {
	return target.IsType( jkxGroundDroid::Type ) || target.IsType( jkxImperialProbe::Type ) ||
		   target.IsType( jkxInterrogator::Type ) || target.IsType( jkxSentry::Type ) ||
		   target.IsType( jkxGalakMech::Type ) || MechanicalForceTargetSP( target );
}

// Recheck on every held tick. A new mount or script restriction must
// release the original victim even if the caster still has energy.
inline bool GripVictimSP( const idActor &caster, const idEntity &target ) {
	return target.health > 0 && target.fl.takedamage && !target.IsHidden( ) && !target.GetBindMaster( ) &&
		   !MechanicalActorSP( target ) && !target.spawnArgs.GetBool( "emplaced" ) &&
		   !target.spawnArgs.GetBool( "force_immune" ) && !target.spawnArgs.GetBool( "no_force" ) &&
		   ( !AcademyForce( caster ) || CanHoldJK3( target, false ) );
}

// Like ForceThrow, both grabs index forcePowerNeeded by attack rank.
// Grip rejects any conversion on acquisition. Once held, only complete
// absorption ends the channel and a partial conversion reduces damage.
inline int GrabConversionJK3( const idActor &caster, idEntity &target, int rank ) {
	if ( !AcademyForce( caster ) || !ActiveRank( target, campaignPower_t::Absorb ) ) {
		return -1;
	}
	return AbsorbConversion( target, rank, ThrowAbsorbCostJK3( rank ) );
}

inline bool JetEscapeJK3( const idActor &caster, idEntity &target, bool drain, int due ) {
	if ( !AcademyForce( caster ) || !AcademyForce( target ) || !target.IsType( jkxStormtrooper::Type ) ) {
		return false;
	}
	const bool boba = ForceClass( target, "bobafett" );
	if ( !boba && !ForceClass( target, "rockettrooper" ) ) {
		return false;
	}
	idPhysics &physics	= *target.GetPhysics( );
	idVec3	   velocity = physics.GetLinearVelocity( );
	if ( target.spawnArgs.GetInt( "jetPackTime" ) && velocity.LengthSqr( ) > 300 * 300 ) {
		return true;
	}
	const int choices = JetEscapeChoicesJK3( drain, gameLocal.time, due );
	if ( !choices || gameLocal.random.RandomInt( choices ) ) {
		return false;
	}
	// The jump still breaks the hold when jet recharge blocks ignition.
	// Preserve the authored launch speed through the native takeoff.
	target.spawnArgs.SetBool( "duelJumping", true );
	target.spawnArgs.SetFloat( "jumpStartHeight", physics.GetOrigin( ).z );
	target.StartSound( "snd_jump", SND_CHANNEL_BODY, 0, false, NULL );
	static_cast<jkxStormtrooper &>( target ).FlyStartJK3( boba ? 3000 + gameLocal.random.RandomInt( 7001 ) : 0 );
	velocity.z = 250.0f;
	physics.SetLinearVelocity( velocity );
	return true;
}

inline idEntity *ForceEnemySP( idActor &caster ) {
	if ( caster.IsType( idPlayer::Type ) ) {
		return PlayerLookEnemy( static_cast<idPlayer &>( caster ) );
	}
	return caster.IsType( idAI::Type ) ? static_cast<idAI &>( caster ).GetEnemy( ) : NULL;
}

} // namespace jkx
