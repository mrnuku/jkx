// Copyright (C) 2026 JKX
#include "../../weapon/Terminal.h"

namespace jkx {
static const idDecl *PelletWallEffect( idProjectile &missile, const trace_t &trace, const idDecl *fallback ) {
	if ( missile.GetGameTitle( ) == TITLE_UNSET || !missile.spawnArgs.GetBool( "flechette_pellet" ) ) {
		return fallback;
	}
	const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/flechette_wall", false );
	if ( !effect ) {
		return fallback;
	}
	// The SDK already chose the predicting or confirming client. The
	// wall_impact sound stage has count 0..1 and a 600-unit cull range.
	idPlayer		   *viewer = gameLocal.GetLocalPlayer( );
	const renderView_t *view   = viewer ? viewer->GetRenderView( ) : NULL;
	if ( view ) {
		const float distanceSquared = ( view->vieworg - trace.endpos ).LengthSqr( );
		if ( PelletSoundInRange( distanceSquared ) && gameLocal.random.RandomInt( 2 ) ) {
			missile.StartSoundShader( declManager->FindSound( "flechette_explode", false ), SND_CHANNEL_ANY, 0, false,
									  NULL );
		}
		// SP already projects the pellet mark in WeaponImpactEffect.
		if ( PelletMarkMP( gameLocal.isMultiplayer, distanceSquared ) ) {
			gameLocal.ProjectDecal( trace.endpos, -trace.c.normal, 20.0f, true,
									11.0f + 3.0f * gameLocal.random.RandomFloat( ), "jkx/impact/burn", idMath::TWO_PI );
		}
	}
	return effect;
}

static bool PlayRocketBlast( idProjectile &missile, const idVec3 &origin, const idMat3 &axis ) {
	const char *name = missile.GetEntityDefName( );
	if ( missile.GetGameTitle( ) == TITLE_UNSET ||
		 ( idStr::Icmp( name, "rocket_projectile" ) && idStr::Icmp( name, "rocket_guided" ) ) ) {
		return false;
	}
	const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/rocket_wall", false );
	if ( !effect ) {
		return false;
	}
	// RocketHitPlayer and RocketHitWall share rocket/explosion in both
	// campaigns and arenas. Retain the native detonation broadcast and prediction bit.
	gameLocal.PlayEffect( effect, origin, axis, false, vec3_origin, true, true );
	return true;
}
}
