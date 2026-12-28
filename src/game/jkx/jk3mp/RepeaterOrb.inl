// Copyright (C) 2026 JKX
#include "Refraction.h"

static idCVar cg_repeaterOrb( "cg_repeaterOrb", "0", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT,
							  "Show the Academy repeater alternate projectile distortion" );
static idCVar cg_renderToTextureFX( "cg_renderToTextureFX", "1", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT | CVAR_ARCHIVE,
									"Enable Academy render-to-texture effects" );

void jkxBoltProjectile::presentation_t::DistortionOrbJK3MP( int number, const idVec3 &origin,
															const renderView_t *view ) {
	const idVec3 offset = view ? origin - view->vieworg : vec3_origin;
	const int	 radius =
		jkx::RepeaterCaptureJK3MP( cg_repeaterOrb.GetBool( ), cg_renderToTextureFX.GetBool( ), offset.Length( ) );
	renderEntity_t entity = { };
	entity.origin		  = origin;
	if ( !view || !jkx::RefractionCropJK3MP( entity, *view, radius ) ) {
		if ( orb != -1 ) {
			gameRenderWorld->FreeEntityDef( orb );
			orb = -1;
		}
		return;
	}

	entity.hModel		  = renderModelManager->CheckModel( "models/jk3/repeater_orb.lwo" );
	if ( !entity.hModel ) {
		return;
	}
	entity.entityNum = number;
	entity.noShadow = entity.noSelfShadow = true;
	entity.bounds						  = entity.hModel->Bounds( &entity );
	// Raven spins the half-sphere 16 degrees per submission. Replayed
	// commands can update the same visual more than once in a frame.
	if ( gameLocal.isNewFrame && orbFrame != gameLocal.framenum ) {
		if ( orbFrame >= 0 ) {
			orbRoll = ( orbRoll + 16 ) % 360;
		}
		orbFrame = gameLocal.framenum;
	}
	idAngles angles = offset.ToAngles( );
	angles.roll		= orbRoll;
	entity.axis		= angles.ToMat3( );

	if ( orb == -1 ) {
		orb = gameRenderWorld->AddEntityDef( &entity );
	} else {
		gameRenderWorld->UpdateEntityDef( orb, &entity );
	}
}
