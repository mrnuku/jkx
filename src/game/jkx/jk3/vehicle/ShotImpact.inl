// Copyright (C) 2026 JKX
#include "../../weapon/ThermalCylinder.h"
#include "../../weapon/ThermalShockwave.h"

namespace jkx {
static float VehicleSample( const idVec2 &bounds, idRandom &sample ) {
	return bounds.x + ( bounds.y - bounds.x ) * sample.RandomFloat( );
}

// Run at the accepted client burst. Both predicted impacts and server
// broadcasts carry the contact normal here, even after the missile is gone.
static void VehicleShotImpactJK3( idPlayer &viewer, const char *effect, const idVec3 &point, const idMat3 &axis,
								  int number ) {
	if ( idStr::Icmpn( effect, "effects/jk3/ships/", 18 ) && idStr::Icmpn( effect, "effects/jk3/atst/", 17 ) ) {
		return;
	}
	const idStr	  key	  = idStr( "vehicle_contact/" ) + ( effect + 12 );
	const idDict *profile = gameLocal.FindEntityDefDict( key, false );
	if ( !profile ) {
		return;
	}
	const renderView_t *view	 = viewer.GetRenderView( );
	const float			distance = view ? ( point - view->vieworg ).LengthSqr( ) : 0.0f;
	idRandom			sample( gameLocal.time ^ ( number * 137 ) );
	if ( profile->GetInt( "rings" ) ) {
		jkxThermalShockwave::Detonate( viewer, point, &axis[ 0 ], key );
	}
	const char *mark = profile->GetString( "mtr_mark" );
	if ( *mark && ImpactVisibleJK3( profile->GetFloat( "markRange" ), distance, gameLocal.isMultiplayer ) ) {
		const int count =
			idMath::ClampInt( 0, 3, int( VehicleSample( profile->GetVec2( "markCount" ), sample ) + 0.5f ) );
		for ( int i = 0; i < count; ++i ) {
			const float radius = VehicleSample( profile->GetVec2( "markRadius" ), sample );
			const float angle  = VehicleSample( profile->GetVec2( "markRotation" ), sample );
			// ProjectDecal takes a diameter and treats zero as a request
			// for a gameplay random angle. A full turn preserves zero.
			gameLocal.ProjectDecal( point, -axis[ 0 ], 8.0f, true, radius * 2.0f, mark,
									angle ? DEG2RAD( angle ) : idMath::TWO_PI );
		}
	}
	if ( !profile->FindKey( "smokeCount" ) ) {
		return;
	}
	const int count = idMath::ClampInt( 0, 2, int( VehicleSample( profile->GetVec2( "smokeCount" ), sample ) + 0.5f ) );
	for ( int i = 0; i < count; ++i ) {
		const int	delay	 = int( VehicleSample( profile->GetVec2( "smokeDelay" ), sample ) );
		const char *smokeKey = sample.RandomInt( 2 ) ? "fx_smoke1" : "fx_smoke0";
		const char *smoke	 = profile->GetString( smokeKey );
		if ( idStr::Icmp( smoke, "effects/jk3/ships/smoke" ) &&
			 idStr::Icmp( smoke, "effects/jk3/ships/black_smoke" ) ) {
			continue;
		}
		if ( rvClientEffect *child = gameLocal.PlayEffect( *profile, smokeKey, point, axis ) ) {
			child->GetRenderEffect( )->startTime += MS2SEC( delay );
		}
	}
}
} // namespace jkx
