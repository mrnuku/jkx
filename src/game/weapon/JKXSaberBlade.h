#pragma once

namespace jkx {

// Spin the authored blade socket in the horizontal plane. The raw hilt mesh
// may store its blade along any model axis.
inline bool SaberFlightModel( idAnimatedEntity &hilt, const idDict &definition, const idVec3 &position, float angle,
							  renderEntity_t &model, idVec3 &base, idMat3 &bladeAxis ) {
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
	bladeAxis					  = idAngles( 0.0f, angle, 0.0f ).ToMat3( );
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
