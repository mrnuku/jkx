// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../mp/match/MatchDeadline.h"
#include "../../vehicle/Mount.h"
#include "FlightBoundary.h"
#include "Hyperspace.h"

CLASS_DECLARATION( idTrigger, jkxFlightBoundary )
END_CLASS

void jkxFlightBoundary::Spawn( ) {
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	const bool boundary = !idStr::Icmp( spawnArgs.GetString( "source_class" ), "trigger_shipboundary" );
	if ( !*spawnArgs.GetString( "source_target" ) ||
		 ( boundary ? !spawnArgs.GetInt( "traveltime" ) : !*spawnArgs.GetString( "source_target2" ) ) ) {
		gameLocal.Error( "%s has incomplete flight trigger settings", GetName( ) );
		return;
	}
	if ( boundary ) {
		nextScan = mpMatchAddMillisecondsClamped( gameLocal.time, 500 );
		BecomeActive( TH_THINK );
	}
}

void jkxFlightBoundary::Refresh( ) {
	activeUntil = mpMatchAddMillisecondsClamped( gameLocal.time, 2000 );
}

void jkxFlightBoundary::ThinkMatchPaused( int deltaMsec ) {
	idTrigger::ThinkMatchPaused( deltaMsec );
	mpMatchShiftOptionalDeadline( nextScan, deltaMsec );
	mpMatchShiftOptionalDeadline( activeUntil, deltaMsec );
}

void jkxFlightBoundary::Think( ) {
	idTrigger::Think( );
	if ( !nextScan || gameLocal.time < nextScan ) {
		return;
	}
	nextScan = mpMatchAddMillisecondsClamped( gameLocal.time, 100 );
	if ( !jkx::BoundaryScanJK3MP( gameLocal.time, activeUntil ) || !GetPhysics( )->GetContents( ) ) {
		return;
	}
	// shipboundary_think uses the enclosing box, unlike the initial
	// brush touch. A piloted fighter in a corner can refresh the sweep.
	idEntity *nearby[ MAX_GENTITIES ];
	const int count =
		gameLocal.EntitiesTouchingBounds( this, GetPhysics( )->GetAbsBounds( ), MASK_ALL, nearby, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		if ( !nearby[ i ]->IsType( jkxMount::Type ) ) {
			continue;
		}
		jkxMount &ship = *static_cast<jkxMount *>( nearby[ i ] );
		if ( ship.health > 0 && ship.Fighter( ) && ship.GetNumPositions( ) > 0 &&
			 ship.GetPosition( 0 )->GetDriver( ) ) {
			ship.FlightTriggerJK3MP( *this, false );
		}
	}
}
