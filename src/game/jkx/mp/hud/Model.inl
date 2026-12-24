#include "../../hud/Layers.h"
#include "../../../Item.h"

static idCVar cg_drawIcons( "cg_drawIcons", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL, "Draw multiplayer HUD icons" );
static idCVar cg_draw3DIcons( "cg_draw3DIcons", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							  "Draw multiplayer HUD icons as models" );

static idRenderWorld *iconWorld;
static int			  iconHandle = -1;

void jkxClassicMatchHud::ClearModels( ) {
	if ( iconWorld ) {
		renderSystem->FreeRenderWorld( iconWorld );
		iconWorld  = NULL;
		iconHandle = -1;
	}
}

// CG_Draw3DModel uses a separate scene. Do not copy the world's visibility
// masks, shadow state, callbacks or weapon depth hack into the HUD view.
static bool Draw3DModelMP( idEntity &source, float x, float y, float side, float yaw ) {
	const renderEntity_t &model = *source.GetRenderEntity( );
	if ( !model.hModel || model.hModel->IsDefaultModel( ) ) {
		return false;
	}
	renderEntity_t icon = { };
	icon.hModel			= model.hModel;
	icon.customSkin		= model.customSkin;
	icon.noShadow		= true;
	icon.axis			= idAngles( 0, yaw, 0 ).ToMat3( );
	icon.bounds			= icon.hModel->Bounds( &icon );
	if ( icon.bounds.IsCleared( ) || icon.bounds[ 1 ].z <= icon.bounds[ 0 ].z ) {
		return false;
	}
	if ( !iconWorld ) {
		iconWorld = renderSystem->AllocRenderWorld( );
		iconWorld->InitFromMap( NULL );
		idDict args;
		args.Set( "classname", "light" );
		args.Set( "origin", "-55 20 55" );
		args.Set( "light_radius", "260 260 260" );
		renderLight_t light = { };
		gameEdit->ParseSpawnArgsToRenderLight( &args, &light );
		iconWorld->AddLightDef( &light );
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
	const idVec3 center = icon.bounds.GetCenter( );
	view.vieworg.Set( -( icon.bounds[ 1 ].z - center.z ) / 0.268f, -center.y, center.z );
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
	// Pickup clears GetFlagEntity precisely while the scoreboard needs
	// the model. The authored stand remains hidden, with its converted mesh.
	const int team = flags & jkx::SCORE_RED_FLAG ? TEAM_MARINE : TEAM_STROGG;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( !ent->IsType( rvItemCTFFlag::Type ) ) {
			continue;
		}
		rvItemCTFFlag &flag = *static_cast<rvItemCTFFlag *>( ent );
		if ( !flag.IsDroppedFlag( ) && flag.GetFlagTeam( ) == team ) {
			return Draw3DModelMP( flag, 64 + side * .5f, y + side * .5f, side,
								  60 * idMath::Sin( gameLocal.time / 2000.0f ) );
		}
	}
	return false;
}

static void DrawSiegeHUDItemJK3MP( idPlayer &player ) {
	if ( !cg_drawIcons.GetBool( ) || !cg_draw3DIcons.GetBool( ) || !jkx::SiegeJK3MP( ) || !player.GetRenderView( ) ||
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
		Draw3DModelMP( *ent, 40 * scale, 40 * scale, 64 * scale, jkx::SiegeItemYaw( gameLocal.time ) );
		break;
	}
}
