// Copyright (C) 2026 JKX
#include "ModelLight.h"

namespace jkx {

// Item_Model_Paint uses RDF_NOWORLDMODEL. Light each scene independently of the map.
static bool AddHudLight( idRenderWorld &world, bool sun ) {
	idDict args;
	args.Set( "texture", sun ? "lights/jkx/hud_sun" : "lights/jkx/hud_ambient" );
	args.SetBool( "noshadows", true );
	args.SetBool( "nospecular", true );
	if ( sun ) {
		// Default tr_bsp sun direction. The native icon scene is separate
		// from the map, so the sky material cannot change this direction.
		args.SetBool( "parallel", true );
		args.Set( "light_center", "0.45 0.3 0.9" );
	}
	renderLight_t light = { };
	if ( !gameEdit->ParseSpawnArgsToRenderLight( &args, &light ) || !light.shader ) {
		return false;
	}
	for ( int i = 0; i < 3; ++i ) {
		light.shaderParms[ i ] = jkx::HudModelLight( sun );
	}
	return world.AddLightDef( &light ) >= 0;
}

} // namespace jkx
