#pragma once

namespace jkx {

inline void PlayForceCue( idEntity &caster, const char *key ) {
	if ( !gameLocal.isNewFrame ) {
		return;
	}
	const idDict *assets = gameLocal.FindEntityDefDict( "force_assets", false );
	const char	 *name	 = assets != NULL ? assets->GetString( key ) : "";
	if ( *name != '\0' ) {
		const idSoundShader *shader = declManager->FindSound( name, false );
		if ( shader != NULL ) {
			caster.StartSoundShader( shader, SND_CHANNEL_BODY3, 0, false, NULL );
		}
	}
}

inline void ClearForceArc( qhandle_t &lightHandle ) {
	if ( lightHandle != -1 ) {
		gameRenderWorld->FreeLightDef( lightHandle );
		lightHandle = -1;
	}
}

inline void PresentForceArc( qhandle_t &lightHandle, idActor &caster, const idVec3 &start, const idVec3 &end ) {
	idVec3		direction = end - start;
	const float distance  = direction.Normalize( );
	if ( distance < 1.0f || g_perfTest_weaponNoFX.GetBool( ) ) {
		ClearForceArc( lightHandle );
		return;
	}
	const bool wide		= caster.spawnArgs.GetInt( "force_lightning_level" ) >= 3;
	const int  interval = wide ? 55 : 75;
	const int  pulse	= gameLocal.time / interval;
	if ( gameLocal.isNewFrame && ( lightHandle == -1 || pulse != gameLocal.previousTime / interval ) ) {
		const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/jk2/force_arc", false );
		if ( effect ) {
			idRandom	 random( pulse + caster.entityNumber * 137 );
			const idMat3 axis  = direction.ToMat3( );
			const int	 count = wide ? 2 + random.RandomInt( 3 ) : 1;
			for ( int i = 0; i < count; ++i ) {
				idVec3 tip = end;
				if ( i > 0 ) {
					const float spread = Min( distance, 512.0f ) * 0.75f;
					tip += axis[ 1 ] * ( spread * random.CRandomFloat( ) );
					tip += axis[ 2 ] * ( spread * 0.12f * random.CRandomFloat( ) );
					trace_t hit;
					gameLocal.TracePoint( &caster, hit, start, tip, MASK_SHOT_BOUNDINGBOX, &caster );
					tip = hit.endpos;
				}
				gameLocal.PlayEffect( effect, start, ( tip - start ).ToNormal( ).ToMat3( ), false, tip );
			}
		}
	}
	// The arc lights the hand and nearby surfaces, surging between a dim blue and a bright blue-white.
	const float	  t			 = MS2SEC( gameLocal.time ) + caster.entityNumber;
	const float	  surge		 = 0.5f + 0.5f * idMath::Sin( t * 32.0f + 1.6f * idMath::Sin( t * 17.0f ) );
	const float	  brightness = 0.09f + 1.25f * surge * surge;
	renderLight_t light		 = { };
	light.origin			 = start;
	light.axis				 = mat3_identity;
	light.pointLight		 = true;
	light.detailLevel		 = DEFAULT_LIGHT_DETAIL_LEVEL;
	light.lightRadius.Set( 300, 300, 300 );
	light.shader							  = declManager->FindMaterial( "lights/charge" );
	light.shaderParms[ SHADERPARM_RED ]		  = brightness * 0.28f;
	light.shaderParms[ SHADERPARM_GREEN ]	  = brightness * 0.48f;
	light.shaderParms[ SHADERPARM_BLUE ]	  = brightness;
	light.shaderParms[ SHADERPARM_TIMESCALE ] = 1.0f;
	if ( lightHandle == -1 ) {
		lightHandle = gameRenderWorld->AddLightDef( &light );
	} else {
		gameRenderWorld->UpdateLightDef( lightHandle, &light );
	}
}

} // namespace jkx
