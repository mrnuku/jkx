// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
inline void AttachBrushModel( idEntity &brush ) {
	const char *model = brush.spawnArgs.GetString( "model2" );
	if ( !*model || ( gameLocal.isMultiplayer && !gameLocal.isClient && !gameLocal.isListenServer ) ||
		 !renderModelManager->CheckModel( model ) ) {
		return;
	}
	// CG_Mover draws model2 in addition to the brush. Only the imported
	// mesh has model2scale baked in. Bind to the interpolated brush so
	// it shares the visual pose and lifetime without changing collision.
	idDict args;
	args.Set( "classname", "brush_attachment" );
	args.Set( "model", model );
	args.SetBool( "noshadows", true );
	rvClientEntity *attachment = NULL;
	if ( gameLocal.SpawnClientEntityDef( args, &attachment ) && attachment && attachment->entityNumber >= 0 ) {
		attachment->Bind( &brush, INVALID_JOINT, true );
	}
}
} // namespace jkx
