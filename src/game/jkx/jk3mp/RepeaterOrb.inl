#include "RepeaterOrb.h"

static idCVar cg_repeaterOrb( "cg_repeaterOrb", "0", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT,
							  "Show the Academy repeater alternate projectile distortion" );
static idCVar cg_renderToTextureFX( "cg_renderToTextureFX", "1", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT | CVAR_ARCHIVE,
									"Enable Academy render-to-texture effects" );

void jkxBoltProjectile::presentation_t::DistortionOrbJK3MP( int number, const idVec3 &origin,
															const renderView_t *view ) {
	const idVec3 offset = view ? origin - view->vieworg : vec3_origin;
	const int	 radius =
		jkx::RepeaterCaptureJK3MP( cg_repeaterOrb.GetBool( ), cg_renderToTextureFX.GetBool( ), offset.Length( ) );
	const float depth  = view ? offset * view->viewaxis[ 0 ] : 0.0f;
	const int	width  = radius ? renderSystem->GetScreenWidth( ) : 0;
	const int	height = radius ? renderSystem->GetScreenHeight( ) : 0;
	if ( !radius || depth < 0.01f || width < radius || height < radius || view->fov_x <= 0 || view->fov_y <= 0 ) {
		if ( orb != -1 ) {
			gameRenderWorld->FreeEntityDef( orb );
			orb = -1;
		}
		return;
	}

	renderEntity_t entity = { };
	entity.hModel		  = renderModelManager->CheckModel( "models/jk3/repeater_orb.lwo" );
	if ( !entity.hModel ) {
		return;
	}
	entity.entityNum = number;
	entity.origin	 = origin;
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

	// RB_RenderDrawSurfList copies this exact square from the bottom-up
	// framebuffer. Select it directly on Q4's existing _currentRender copy.
	const int	x			= width / 2;
	const int	y			= height / 2;
	const float screenX		= x + ( offset * view->viewaxis[ 1 ] ) * ( x / depth * ( 90.0f / view->fov_x ) );
	const float screenY		= y - ( offset * view->viewaxis[ 2 ] ) * ( y / depth * ( 90.0f / view->fov_y ) );
	entity.shaderParms[ 4 ] = float( jkx::RepeaterCornerJK3MP( width, radius, screenX ) ) / width;
	entity.shaderParms[ 5 ] = float( jkx::RepeaterCornerJK3MP( height, radius, screenY ) ) / height;
	entity.shaderParms[ 6 ] = float( radius ) / width;
	entity.shaderParms[ 7 ] = float( radius ) / height;
	if ( orb == -1 ) {
		orb = gameRenderWorld->AddEntityDef( &entity );
	} else {
		gameRenderWorld->UpdateEntityDef( orb, &entity );
	}
}
