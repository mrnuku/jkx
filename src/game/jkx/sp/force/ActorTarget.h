// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/GalakMech.h"
#include "../../ai/GroundDroid.h"
#include "../../ai/ImperialProbe.h"
#include "../../ai/Interrogator.h"
#include "../../ai/Sentry.h"
#include "../../ai/Stormtrooper.h"
#include "../../force/Powers.h"
#include "../../jk3sp/force/ThrowDefense.h"
#include "../../vehicle/Mount.h"
#include "Channels.h"
#include "ForceTarget.h"
#include "../LookEnemy.h"

namespace jkx {

// Converted subclasses can have a character-specific name in place of
// the class token. Check both the actual receiver and its class metadata.
inline bool MechanicalActorSP( const idEntity &target ) {
	return target.IsType( jkxGroundDroid::Type ) || target.IsType( jkxImperialProbe::Type ) ||
		   target.IsType( jkxInterrogator::Type ) || target.IsType( jkxSentry::Type ) ||
		   target.IsType( jkxGalakMech::Type ) || MechanicalForceTargetSP( target );
}

// Academy ForceGrip redirects a vehicle hit to its pilot. A rider inside
// the hull (EF_NODRAW) is protected even when the hull is in reach.
inline idActor *GripPilotSP( const idActor &caster, jkxMount &mount ) {
	if ( !mount.GetNumPositions( ) ) {
		return NULL;
	}
	const rvVehiclePosition *seat  = mount.GetPosition( 0 );
	idActor					*pilot = seat->GetDriver( );
	return GripPilotJK3( AcademyForce( caster ), pilot != NULL, seat->fl.driverVisible, pilot && pilot->IsHidden( ) )
			   ? pilot
			   : NULL;
}

inline bool GripActorEligibleSP( const idActor &caster, const idEntity &target ) {
	return target.health > 0 && target.fl.takedamage && !target.IsHidden( ) && !MechanicalActorSP( target ) &&
		   !target.spawnArgs.GetBool( "emplaced" ) && !target.spawnArgs.GetBool( "force_immune" ) &&
		   !target.spawnArgs.GetBool( "no_force" ) && ( !AcademyForce( caster ) || CanHoldJK3( target, false ) );
}

// Only acquisition can detach an exposed pilot. A later mount must end
// the original hold, including when restoring a saved channel.
inline bool GripVictimSP( const idActor &caster, const idEntity &target ) {
	return !target.GetBindMaster( ) &&
		   ( !AcademyForce( caster ) || !target.IsType( idActor::Type ) ||
			 !static_cast<const idActor &>( target ).IsInVehicle( ) ) &&
		   GripActorEligibleSP( caster, target );
}

inline bool CanStartGripSP( const idActor &caster, idActor &target ) {
	if ( !AcademyForce( caster ) || !target.IsInVehicle( ) ) {
		return GripVictimSP( caster, target );
	}
	rvVehicle *vehicle = target.GetVehicleController( ).GetVehicle( );
	return vehicle && vehicle->IsType( jkxMount::Type ) &&
		   ( !target.GetBindMaster( ) || target.GetBindMaster( ) == vehicle ) &&
		   GripPilotSP( caster, *static_cast<jkxMount *>( vehicle ) ) == &target &&
		   GripActorEligibleSP( caster, target );
}

inline bool EjectGripPilotSP( idActor &target ) {
	if ( !target.IsInVehicle( ) ) {
		return true;
	}
	// Eject only after resistance, Absorb and cast admission. A delayed
	// normal exit would leave the choke anchored to the moving seat.
	rvVehicle *vehicle = target.GetVehicleController( ).GetVehicle( );
	target.CancelEvents( &AI_PostExitVehicle );
	target.ProcessEvent( &AI_PostExitVehicle, true );
	if ( target.IsInVehicle( ) || target.GetBindMaster( ) ) {
		return false;
	}
	if ( vehicle->spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "gripEject %s driver %s\n", vehicle->GetName( ), target.GetName( ) );
	}
	return true;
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
