// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "GasTank.h"
#include "Hazards.h"

static const idEventDef EV_GasRandomJet( "<gasRandomJet>", NULL );

CLASS_DECLARATION( idDamagable, jkxGasTank )
EVENT( EV_GasRandomJet, jkxGasTank::Event_RandomJet )
EVENT( EV_Activate, jkxGasTank::Event_Activate )
END_CLASS

void jkxGasTank::Spawn( ) {
	if ( jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	fl.takedamage = true;
	PostEventMS( &EV_GasRandomJet, jkx::GasJetDelay( true, gameLocal.random.RandomFloat( ) ) );
}

void jkxGasTank::Event_RandomJet( ) {
	if ( spawnArgs.GetBool( "broken" ) ) {
		return;
	}
	idVec3 point = GetPhysics( )->GetOrigin( );
	point.z += 50;
	gameLocal.PlayEffect( spawnArgs, "fx_gas", point, idVec3( 0, 0, 1 ).ToMat3( ) );
	const int delay = jkx::GasJetDelay( false, gameLocal.random.RandomFloat( ) );
	PostEventMS( &EV_GasRandomJet, delay );
	if ( jkx::LogEnabled( d_world, 3 ) ) {
		gameLocal.Printf( "JKX_GAS_JET name=%s delay=%d\n", GetName( ), delay );
	}
}

bool jkxGasTank::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( spawnArgs.GetBool( "gas_burst" ) || spawnArgs.GetBool( "broken" ) ) {
		return false;
	}
	// Raven GasBurst burns anyone standing on top once. Ambient jets continue until destruction.
	spawnArgs.SetBool( "gas_burst", true );
	idVec3 point = GetPhysics( )->GetOrigin( );
	point.z += 46;
	gameLocal.PlayEffect( spawnArgs, "fx_flame", point, idVec3( 0, 0, 1 ).ToMat3( ) );
	point.z += 32;
	if ( jkx::LogEnabled( d_world, 2 ) ) {
		gameLocal.Printf( "JKX_GAS_BURST name=%s at=%s\n", GetName( ), point.ToString( ) );
	}
	gameLocal.RadiusDamage( point, this, this, this, this, "damage_gas_burst" );
	return true;
}

void jkxGasTank::BreakTank( idEntity *activator ) {
	if ( spawnArgs.GetBool( "broken" ) ) {
		return;
	}
	CancelEvents( &EV_GasRandomJet );
	if ( jkx::LogEnabled( d_world, 2 ) ) {
		gameLocal.Printf( "JKX_GAS_BREAK name=%s\n", GetName( ) );
	}
	const idVec3		  origin = GetPhysics( )->GetAbsBounds( ).GetCenter( );
	idEntityPtr<idEntity> self( this );
	BecomeBroken( activator );
	if ( self.GetEntity( ) ) {
		gameLocal.ExplosionDamage( *this, this, this, "damage_gas_tank", origin );
	}
}

void jkxGasTank::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	BreakTank( attacker );
}

void jkxGasTank::Event_Activate( idEntity *activator ) {
	if ( spawnArgs.GetString( "source_targetname" )[ 0 ] && !IsUseInactive( ) ) {
		BreakTank( activator );
	}
}
