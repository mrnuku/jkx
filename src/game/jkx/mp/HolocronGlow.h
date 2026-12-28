// Copyright (C) 2026 JKX
#pragma once

#include "Orbit.h"

namespace jkx {

inline void PresentHolocronGlowMP( int &handle, int power, bool carried, const char *root, const renderEntity_t &model,
								   const renderView_t *view ) {
	const int	   channels		 = OrbitGlowMP( power );
	const float	   pulse		 = idMath::Sin( gameLocal.time * HolocronGlowRateMP( carried ) ) * 0.08f + 0.1f;
	renderEntity_t glow			 = { };
	glow.hModel					 = renderModelManager->FindModel( "_sprite" );
	glow.customShader			 = declManager->FindMaterial( va( "%s/deployables/orbit", root ) );
	glow.entityNum				 = model.entityNum;
	glow.suppressSurfaceInViewID = model.suppressSurfaceInViewID;
	glow.noShadow				 = true;
	glow.axis					 = view ? view->viewaxis : mat3_identity;
	// CG_Player offsets along the half-sized model's up axis by 18.
	// CG_General uses one scaled shell unit plus 18 in world space.
	glow.origin = model.origin + model.axis[ 2 ] * ( carried ? 9.0f : 1.0f );
	if ( !carried ) {
		glow.origin.z += 18.0f;
	}
	for ( int i = 0; i < 3; ++i ) {
		glow.shaderParms[ i ] = ( channels & ( 1 << i ) ) ? 1 : 0;
	}
	// FX_USE_ALPHA writes alpha independently of the additive RGB layers.
	glow.shaderParms[ SHADERPARM_ALPHA ]		 = HolocronGlowAlphaMP( channels, pulse );
	glow.shaderParms[ SHADERPARM_SPRITE_WIDTH ]	 = pulse * 120;
	glow.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = pulse * 120;
	glow.bounds									 = glow.hModel->Bounds( &glow );
	if ( handle < 0 ) {
		handle = gameRenderWorld->AddEntityDef( &glow );
	} else {
		gameRenderWorld->UpdateEntityDef( handle, &glow );
	}
}

} // namespace jkx
