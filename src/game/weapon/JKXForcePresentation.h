#pragma once

namespace jkx {

inline void PlayForceCue( idEntity &caster, const char *key ) {
	if ( !gameLocal.isNewFrame ) {
		return;
	}
	const idDict *assets = gameLocal.FindEntityDefDict( "jkx_force_assets", false );
	const char	 *name	 = assets != NULL ? assets->GetString( key ) : "";
	if ( *name != '\0' ) {
		const idSoundShader *shader = declManager->FindSound( name, false );
		if ( shader != NULL ) {
			caster.StartSoundShader( shader, SND_CHANNEL_BODY3, 0, false, NULL );
		}
	}
}

inline void ClearForceArc( qhandle_t &handle ) {
	if ( handle != -1 ) {
		gameRenderWorld->FreeEntityDef( handle );
		handle = -1;
	}
}

inline void PresentForceArc( qhandle_t &handle, int entityNumber, const idVec3 &start, const idVec3 &end ) {
	const idMaterial *material = declManager->FindMaterial( "jkx/force/lightning", false );
	if ( material == NULL || material->TestMaterialFlag( MF_DEFAULTED ) || ( end - start ).LengthSqr( ) < 1.0f ) {
		ClearForceArc( handle );
		return;
	}
	renderEntity_t beam = { };
	beam.entityNum		= entityNumber;
	beam.origin			= start;
	beam.axis			= mat3_identity;
	beam.hModel			= renderModelManager->FindModel( "_beam" );
	beam.customShader	= material;
	beam.noShadow		= true;
	beam.noSelfShadow	= true;
	beam.bounds			= idBounds( vec3_origin );
	beam.bounds.AddPoint( end - start );
	beam.bounds.ExpandSelf( 8.0f );
	for ( int component = 0; component < 4; ++component ) {
		beam.shaderParms[ component ] = 1.0f;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		beam.shaderParms[ SHADERPARM_BEAM_END_X + axis ] = end[ axis ];
	}
	beam.shaderParms[ SHADERPARM_BEAM_WIDTH ] = 6.0f;
	if ( handle == -1 ) {
		handle = gameRenderWorld->AddEntityDef( &beam );
	} else {
		gameRenderWorld->UpdateEntityDef( handle, &beam );
	}
}

} // namespace jkx
