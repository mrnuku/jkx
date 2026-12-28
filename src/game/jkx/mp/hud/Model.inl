// Copyright (C) 2026 JKX
#include "../../hud/Layers.h"
#include "Model.h"
#include "../ArenaGear.h"

static idCVar cg_drawIcons( "cg_drawIcons", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL, "Draw multiplayer HUD icons" );
static idCVar cg_draw3DIcons( "cg_draw3DIcons", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							  "Draw multiplayer HUD icons as models" );

static idRenderWorld *iconWorld;
static int			  iconHandle = -1;

void jkxClassicMatchHud::ClearModels( ) {
	if ( hackingDocumentJK3MP ) {
		uiManager->DeAlloc( hackingDocumentJK3MP );
		hackingDocumentJK3MP = NULL;
	}
	if ( networkDocumentMP ) {
		uiManager->DeAlloc( networkDocumentMP );
		networkDocumentMP = NULL;
	}
	if ( iconWorld ) {
		renderSystem->FreeRenderWorld( iconWorld );
		iconWorld  = NULL;
		iconHandle = -1;
	}
}

static bool AddHudLightMP( bool sun ) {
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
		light.shaderParms[ i ] = jkx::HudModelLightMP( sun );
	}
	return iconWorld->AddLightDef( &light ) >= 0;
}

// CG_Draw3DModel uses a separate scene. Both live callers request the
// default skin. World visibility flags and callbacks do not belong here.
static bool Draw3DModelMP( idRenderModel *model, idRenderModel *framing, float x, float y, float side, float yaw ) {
	if ( !model || model->IsDefaultModel( ) || !framing || framing->IsDefaultModel( ) ) {
		return false;
	}
	renderEntity_t icon = { };
	icon.hModel			= model;
	icon.noShadow		= true;
	icon.axis			= idAngles( 0, yaw, 0 ).ToMat3( );
	icon.bounds			= icon.hModel->Bounds( &icon );
	if ( icon.bounds.IsCleared( ) || icon.bounds[ 1 ].z <= icon.bounds[ 0 ].z ) {
		return false;
	}
	const idBounds bounds = framing == model ? icon.bounds : framing->Bounds( &icon );
	if ( bounds.IsCleared( ) || bounds[ 1 ].z <= bounds[ 0 ].z ) {
		return false;
	}
	if ( !iconWorld ) {
		iconWorld = renderSystem->AllocRenderWorld( );
		iconWorld->InitFromMap( NULL );
		if ( !AddHudLightMP( false ) || !AddHudLightMP( true ) ) {
			jkxClassicMatchHud::ClearModels( );
			return false;
		}
	}
	renderView_t view = { };
	for ( int i = 0; i < 4; ++i ) {
		icon.shaderParms[ i ] = 1;
		view.shaderParms[ i ] = 1;
	}
	if ( iconHandle < 0 ) {
		iconHandle = iconWorld->AddEntityDef( &icon );
	} else {
		iconWorld->UpdateEntityDef( iconHandle, &icon );
	}
	// CG_DrawFlagModel fits half the height against tan(15 degrees).
	const idVec3 center = bounds.GetCenter( );
	view.vieworg.Set( -jkx::HudModelDistanceMP( bounds[ 1 ].z - bounds[ 0 ].z ), -center.y, center.z );
	view.viewaxis.Identity( );
	view.time		  = gameLocal.time;
	view.fov_x		  = 30;
	view.fov_y		  = 30;
	const float ratio = SCREEN_WIDTH * float( Max( 1, renderSystem->GetScreenHeight( ) ) ) /
						( SCREEN_HEIGHT * float( Max( 1, renderSystem->GetScreenWidth( ) ) ) );
	view.width		  = Max( 1, int( side * ratio + 0.5f ) );
	view.height		  = Max( 1, int( side + 0.5f ) );
	view.x			  = int( x - 0.5f * view.width );
	view.y			  = int( y - 0.5f * view.height );
	iconWorld->PushMarkedDefs( );
	iconWorld->RenderScene( &view, RF_NO_GUI | RF_INDEPENDENT_VIEW );
	return true;
}

static bool DrawFlagModelMP( int flags, int y, float side ) {
	if ( !cg_draw3DIcons.GetBool( ) || ( flags & jkx::SCORE_NEUTRAL_FLAG ) ) {
		return false;
	}
	// CG_RegisterGraphics registers both meshes before play. Never depend
	// on a replicated stand remaining in the PVS while the flag is away.
	// The carried MD3s are uniformly half size, cancelled by the fit.
	const bool	   academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const bool	   capture = jkx::CaptureYsalamiriMP( );
	idRenderModel *red	   = renderModelManager->CheckModel( jkx::FlagModelMP( academy, capture, true ) );
	idRenderModel *model   = flags & jkx::SCORE_RED_FLAG
								 ? red
								 : renderModelManager->CheckModel( jkx::FlagModelMP( academy, capture, false ) );
	// Both titles measure the red model even when painting blue.
	return Draw3DModelMP( model, red, jkx::FLAG_X_MP + side * .5f, y + side * .5f, side,
						  60 * idMath::Sin( gameLocal.time / 2000.0f ) );
}

static void DrawSiegeHUDItemJK3MP( idPlayer &player ) {
	const bool playing =
		gameLocal.mpGame.GetGameState( ) && gameLocal.mpGame.GetGameState( )->GetMPGameState( ) == GAMEON;
	if ( !jkx::SiegeHudModelJK3MP( playing, cg_drawIcons.GetBool( ), cg_draw3DIcons.GetBool( ) ) ||
		 !jkx::SiegeJK3MP( ) || !player.GetRenderView( ) ||
		 !jkx::ShowSiegeItem( gameLocal.GetLocalPlayer( ) == &player, player.spectating,
							  player.GetRenderView( )->viewID, player.entityNumber ) ) {
		return;
	}
	// The client receives the carrier on the item. The player's objective
	// pointer belongs to the server and can already refer to a replacement.
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent->GetInstance( ) != player.GetInstance( ) || ent->fl.networkStale || ent->IsHidden( ) ||
			 !ent->IsType( jkxSiegeItem::Type ) || !static_cast<jkxSiegeItem *>( ent )->CarriedBy( player ) ) {
			continue;
		}
		const float scale = idMath::ClampFloat( 0.5f, 2.0f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
		idRenderModel *model = ent->GetRenderEntity( )->hModel;
		Draw3DModelMP( model, model, 40 * scale, 40 * scale, 64 * scale, jkx::SiegeItemYaw( gameLocal.time ) );
		break;
	}
}
