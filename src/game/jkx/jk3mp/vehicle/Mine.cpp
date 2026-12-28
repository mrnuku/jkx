// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../Projectile.h"
#include "../../vehicle/Mount.h"
#include "Mine.h"
#include "MinePolicy.h"

static const idEventDef EV_ArmVehicleMine( "<armVehicleMine>" );

CLASS_DECLARATION( idProjectile, jkxVehicleMine )
EVENT( EV_ArmVehicleMine, jkxVehicleMine::Event_Arm )
EVENT( EV_Touch, jkxVehicleMine::Event_TouchMine )
END_CLASS

void jkxVehicleMine::Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity, float timeSinceFire,
							 float dmgPower ) {
	idProjectile::Launch( start, dir, pushVelocity, timeSinceFire, dmgPower );
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	// G_SetOrigin replaces flight with a stationary trajectory. A normal
	// launch snapshot already describes this at speed zero, even on late join.
	physicsObj.PutToRest( );
	if ( gameLocal.isClient ) {
		return;
	}
	carrier = physicsObj.GetClipModel( )->GetOwner( );
	armed	= false;
	CancelEvents( &EV_Explode );
	CancelEvents( idEventDef::FindEvent( "<fizzle>" ) );
	PostEventMS( &EV_ArmVehicleMine, jkx::vehicleMineGraceMS );
	BecomeActive( TH_THINK );
}

void jkxVehicleMine::Event_Arm( ) {
	if ( state != LAUNCHED ) {
		return;
	}
	// SVF_OWNERNOTSHARED restores collision without forfeiting kill credit.
	physicsObj.GetClipModel( )->SetOwner( NULL );
	physicsObj.extraPassEntity = NULL;
	armed					   = true;
	const int lifetime		   = spawnArgs.GetInt( "veh_lifetime" );
	if ( lifetime > 0 ) {
		PostEventMS( spawnArgs.GetBool( "detonate_on_fuse" ) ? &EV_Explode : idEventDef::FindEvent( "<fizzle>" ),
					 lifetime );
	}
}

void jkxVehicleMine::Think( ) {
	idProjectile::Think( );
	if ( gameLocal.isClient || state != LAUNCHED || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	// A stationary Q4 particle has no SlideMove contacts, and bound pilots
	// don't touch triggers. Check the actual moving hull against the mine.
	idEntity *nearby[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( this, physicsObj.GetAbsBounds( ), MASK_SHOT_BOUNDINGBOX, nearby,
														MAX_GENTITIES );
	for ( int i = 0; i < count && state == LAUNCHED; ++i ) {
		idEntity *other = nearby[ i ];
		if ( ( other->IsType( idActor::Type ) || other->IsType( jkxMount::Type ) ) &&
			 other->GetPhysics( )->ClipContents( physicsObj.GetClipModel( ) ) ) {
			Event_TouchMine( other, NULL );
		}
	}
}

void jkxVehicleMine::Event_TouchMine( idEntity *other, trace_t *trace ) {
	if ( gameLocal.isClient || state != LAUNCHED || !other || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	if ( !jkx::VehicleMineContactMP( armed, other == GetOwner( ), other == carrier.GetEntity( ) ) ) {
		return;
	}
	// G_MissileImpact uses up for a stationary hit and excludes the direct
	// victim from radius damage. The native moving-shot path rejects the
	// owner unconditionally, which would defeat the delayed release.
	fl.takedamage = false;
	if ( other->fl.takedamage ) {
		other->Damage( this, GetOwner( ), idVec3( 0, 0, 1 ), spawnArgs.GetString( "def_damage" ), damagePower,
					   INVALID_JOINT );
	}
	Explode( NULL, true, other );
}
