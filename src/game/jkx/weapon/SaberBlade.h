#pragma once

namespace jkx {

inline idVec3 OutcastActorOrigin( const idActor &actor ) {
	idVec3 origin = actor.GetPhysics( )->GetOrigin( );
	origin.z += actor.GetPhysics( )->GetBounds( )[ 0 ].z + 24.0f;
	return origin;
}

inline idActor *ThrownSaberEnemy( idActor &owner, idEntity *enemy, const idVec3 &hand, const idVec3 &position,
								  bool traceTargets ) {
	const idVec3 origin = OutcastActorOrigin( owner );
	idVec3		 eye;
	idMat3		 view;
	owner.GetViewPos( eye, view );
	const idVec3 forward = idAngles( 0.0f, view[ 0 ].ToYaw( ), 0.0f ).ToForward( );
	idEntity	*entities[ MAX_GENTITIES ];
	const int	 count = gameLocal.EntitiesTouchingBounds( &owner, idBounds( position ).Expand( 400.0f ), CONTENTS_BODY,
														   entities, MAX_GENTITIES );
	const pvsHandle_t pvs		 = gameLocal.pvs.SetupCurrentPVS( owner.GetPVSAreas( ), owner.GetNumPVSAreas( ) );
	idActor			 *best		 = NULL;
	float			  bestRating = 0.0f;
	for ( int i = -1; i < count; ++i ) {
		idEntity *entity = i < 0 ? enemy : entities[ i ];
		if ( entity == NULL || entity == best || !entity->IsType( idActor::Type ) || entity->health <= 0 ||
			 entity->IsHidden( ) || entity->fl.notarget ) {
			continue;
		}
		idActor		*candidate = static_cast<idActor *>( entity );
		const idVec3 target	   = OutcastActorOrigin( *candidate );
		if ( candidate->team == owner.team || ( target - hand ).LengthSqr( ) > Square( 400.0f ) ) {
			continue;
		}
		const idVec3 offset = target - origin;
		if ( i >= 0 && !gameLocal.pvs.InCurrentPVS( pvs, candidate->GetPVSAreas( ), candidate->GetNumPVSAreas( ) ) ) {
			continue;
		}
		const bool distant =
			offset.x * offset.x + offset.y * offset.y > Square( 256.0f ) || idMath::Fabs( offset.z ) > 384.0f;
		if ( distant && offset * view[ 0 ] <= 0.0f ) {
			continue;
		}
		// G_ClearLOS tests SPOT_ORIGIN first and falls back to the target's head.
		if ( i >= 0 || distant ) {
			const bool originVisible = owner.CanSeeFrom( eye, target, false );
			const bool headVisible	 = ( !originVisible || traceTargets ) && owner.CanSeeFrom( eye, candidate, false );
			if ( traceTargets && i >= 0 ) {
				gameLocal.Printf( "DUEL_THROW_SIGHT t=%d actor=%s designated=%s candidate=%s origin=%d head=%d\n",
								  gameLocal.time, owner.GetName( ), enemy ? enemy->GetName( ) : "",
								  candidate->GetName( ), int( originVisible ), int( headVisible ) );
			}
			if ( !originVisible && !headVisible ) {
				continue;
			}
		}
		idVec3		direction = target - position;
		const float distance  = direction.Normalize( );
		const float rating	  = ( 1.0f - distance / 400.0f ) * ( forward * direction );
		if ( i < 0 || rating > bestRating ) {
			best	   = candidate;
			bestRating = rating;
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	return best;
}

inline bool HasEquippedSaber( const idEntity &actor ) {
	if ( actor.IsType( idPlayer::Type ) ) {
		const int slot = static_cast<const idPlayer &>( actor ).GetCurrentWeapon( );
		return idStr::Icmp( actor.spawnArgs.GetString( va( "def_weapon%d", slot ) ), "weapon_saber" ) == 0;
	}
	return actor.spawnArgs.GetBool( "saber_equipped" );
}

inline bool HasActiveSaber( const idEntity &actor ) {
	return actor.spawnArgs.GetBool( "saber_active" ) && HasEquippedSaber( actor );
}

// Place the authored socket at the flight origin. The blade extends along its negative X axis.
inline bool SaberFlightModel( idAnimatedEntity &hilt, const idDict &definition, const idVec3 &position,
							  const idAngles &angles, renderEntity_t &model, idVec3 &base, idMat3 &bladeAxis ) {
	const jointHandle_t joint = hilt.GetAnimator( )->GetJointHandle( definition.GetString( "saber_flash_joint" ) );
	idVec3				local;
	idMat3				localAxis;
	if ( joint == INVALID_JOINT ||
		 !hilt.GetAnimator( )->GetJointTransform( joint, gameLocal.time, local, localAxis ) ) {
		return false;
	}
	idMat3 flash;
	definition.GetMatrix( "saber_flash_axis", NULL, flash );
	const idMat3 socket			  = flash * localAxis;
	bladeAxis					  = angles.ToMat3( );
	model						  = *hilt.GetRenderEntity( );
	model.axis					  = socket.Transpose( ) * bladeAxis;
	const idVec3 socketOffset	  = local + definition.GetVector( "saber_flash_origin" ) * localAxis;
	model.origin				  = position - socketOffset * model.axis;
	model.suppressSurfaceInViewID = 0;
	model.allowSurfaceInViewID	  = 0;
	model.weaponDepthHackInViewID = 0;
	base						  = position;
	return true;
}

// Player and NPC blades share the same local illumination, including throws.
inline void ClearSaberLight( qhandle_t &handle ) {
	if ( handle != -1 ) {
		gameRenderWorld->FreeLightDef( handle );
		handle = -1;
	}
}

inline void PresentSaberLight( qhandle_t &handle, const idVec3 &base, const idVec3 &tip, float extension,
							   const idVec3 &tint, int viewID = 0 ) {
	const float		  amount = idMath::ClampFloat( 0.0f, 1.0f, extension );
	const idMaterial *shader = declManager->FindMaterial( "lights/saber", false );
	if ( g_perfTest_weaponNoFX.GetBool( ) || amount <= 0.0f || ( tip - base ).LengthSqr( ) < 0.0001f ||
		 shader == NULL || shader->TestMaterialFlag( MF_DEFAULTED ) ) {
		ClearSaberLight( handle );
		return;
	}
	const float	  radius = 32.0f + 368.0f * amount;
	const idVec3  rgb	 = tint * ( 0.65f * amount );
	renderLight_t light	 = { };
	light.origin		 = ( base + tip ) * 0.5f;
	light.axis			 = mat3_identity;
	light.pointLight	 = true;
	light.detailLevel	 = DEFAULT_LIGHT_DETAIL_LEVEL;
	light.shader		 = shader;
	light.lightRadius.Set( radius, radius, radius );
	light.allowLightInViewID				  = viewID;
	light.shaderParms[ SHADERPARM_RED ]		  = rgb.x;
	light.shaderParms[ SHADERPARM_GREEN ]	  = rgb.y;
	light.shaderParms[ SHADERPARM_BLUE ]	  = rgb.z;
	light.shaderParms[ SHADERPARM_TIMESCALE ] = 1.0f;
	// Only the blue blade has a pale crest in the shared hum cycle.
	light.shaderParms[ SHADERPARM_DIVERSITY ] = tint == idVec3( 0.20f, 0.50f, 1.0f ) ? 0.25f : 0.0f;
	if ( handle == -1 ) {
		handle = gameRenderWorld->AddLightDef( &light );
		if ( developer.GetBool( ) ) {
			gameLocal.Printf( "SABER_LIGHT handle=%d origin=%s radius=%.1f tint=%s view=%d\n", handle,
							  light.origin.ToString( ), double( radius ), tint.ToString( ), viewID );
		}
	} else {
		gameRenderWorld->UpdateLightDef( handle, &light );
	}
}

constexpr float SABER_CORE_TINT	  = 0.20f;
constexpr int	SABER_BLADE_PARTS = 4;
const idVec3	SABER_RED_TINT( 1.0f, 0.25f, 0.20f );

inline void ClearSaberBlade( qhandle_t ( &handles )[ SABER_BLADE_PARTS ] ) {
	for ( qhandle_t &handle : handles ) {
		if ( handle != -1 ) {
			gameRenderWorld->FreeEntityDef( handle );
			handle = -1;
		}
	}
}

inline void PresentSaberBlade( qhandle_t ( &bladeHandles )[ SABER_BLADE_PARTS ], int entityNumber, int viewID,
							   const idVec3 &base, const idVec3 &tip, const idVec3 &tint, const idMaterial *gradient,
							   const renderView_t *view ) {
	const idVec3 white( 1.0f, 1.0f, 1.0f );
	const idVec3 core	  = white + ( tint - white ) * SABER_CORE_TINT;
	const float	 widths[] = { 7.0f, 4.0f, 2.2f };
	const idVec3 colors[] = { tint * 0.18f, tint * 0.65f, core };
	for ( int i = 0; i < 3; ++i ) {
		renderEntity_t beam			 = { };
		beam.allowSurfaceInViewID	 = viewID;
		beam.weaponDepthHackInViewID = viewID;
		beam.entityNum				 = entityNumber;
		beam.origin					 = base;
		beam.axis					 = mat3_identity;
		beam.hModel					 = renderModelManager->FindModel( "_beam" );
		beam.customShader			 = gradient;
		beam.noShadow				 = true;
		beam.noSelfShadow			 = true;
		beam.bounds					 = idBounds( vec3_origin );
		beam.bounds.AddPoint( tip - base );
		beam.bounds.ExpandSelf( 4.0f );
		for ( int component = 0; component < 3; ++component ) {
			beam.shaderParms[ component ]						  = colors[ i ][ component ];
			beam.shaderParms[ SHADERPARM_BEAM_END_X + component ] = tip[ component ];
		}
		beam.shaderParms[ SHADERPARM_ALPHA ]	  = 1.0f;
		beam.shaderParms[ SHADERPARM_BEAM_WIDTH ] = widths[ i ];
		if ( bladeHandles[ i ] == -1 ) {
			bladeHandles[ i ] = gameRenderWorld->AddEntityDef( &beam );
		} else {
			gameRenderWorld->UpdateEntityDef( bladeHandles[ i ], &beam );
		}
	}
	const idMaterial *tipMaterial = declManager->FindMaterial( "jkx/saber/hot_tip", false );
	if ( tipMaterial != NULL && view != NULL ) {
		renderEntity_t cap							= { };
		cap.allowSurfaceInViewID					= viewID;
		cap.weaponDepthHackInViewID					= viewID;
		cap.entityNum								= entityNumber;
		cap.origin									= tip;
		cap.axis									= view->viewaxis;
		cap.hModel									= renderModelManager->FindModel( "_sprite" );
		cap.customShader							= tipMaterial;
		cap.noShadow								= true;
		cap.bounds									= idBounds( vec3_origin ).Expand( 2.0f );
		cap.shaderParms[ SHADERPARM_SPRITE_WIDTH ]	= 1.7f;
		cap.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = 1.7f;
		cap.shaderParms[ SHADERPARM_RED ]			= core.x;
		cap.shaderParms[ SHADERPARM_GREEN ]			= core.y;
		cap.shaderParms[ SHADERPARM_BLUE ]			= core.z;
		if ( bladeHandles[ 3 ] == -1 ) {
			bladeHandles[ 3 ] = gameRenderWorld->AddEntityDef( &cap );
		} else {
			gameRenderWorld->UpdateEntityDef( bladeHandles[ 3 ], &cap );
		}
	} else if ( bladeHandles[ 3 ] != -1 ) {
		gameRenderWorld->FreeEntityDef( bladeHandles[ 3 ] );
		bladeHandles[ 3 ] = -1;
	}
}

} // namespace jkx
