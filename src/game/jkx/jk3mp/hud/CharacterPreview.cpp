#include "../../../Game_local.h"
#include "CharacterPreview.h"
#include "../../weapon/SaberPreview.h"
#include "../../mp/hud/Model.h"

namespace {
// UI_UpdateCharacter reads this preview-only choice from the SP UI.
idCVar ui_char_anim( "ui_char_anim", "BOTH_WALK1", CVAR_GAME, "Academy campaign character preview animation" );

struct characterPreview_t {
	idRenderWorld *world	= NULL;
	idAnimator	  *pose		= NULL;
	int			   handle	= -1;
	int			   start	= 0;
	int			   duration = 0;
	bool		   loop		= false;
	idStr		   family;
	idStr		   animation;
	idStr		   authored;
};

characterPreview_t preview;

// Item_Model_Paint uses RDF_NOWORLDMODEL. Match the arena icons' ambient
// and directional lighting and keep the preview independent of the map.
bool PreviewLight( bool sun ) {
	idDict args;
	args.Set( "texture", sun ? "lights/jkx/hud_sun" : "lights/jkx/hud_ambient" );
	args.SetBool( "noshadows", true );
	args.SetBool( "nospecular", true );
	if ( sun ) {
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
	return preview.world->AddLightDef( &light ) >= 0;
}

void PreviewFamily( const idStr &family, const char *animation, int now, const char *campaignClip ) {
	jkx::ClearCharacterPreviewJK3MP( );
	preview.family	  = family;
	preview.animation = animation;
	preview.authored  = campaignClip ? campaignClip : "";
	preview.pose	  = new idAnimator;
	if ( !preview.pose->SetModel( family + "_model" ) ) {
		gameLocal.Warning( "Missing character preview model %s", family.c_str( ) );
		return;
	}
	int clip = preview.pose->ModelDef( )->GetSpecificAnim( animation );
	// ItemParse_model_g2anim_go leaves the authored clip intact if a
	// ui_char_anim override does not name a known animation.
	if ( !clip && campaignClip && idStr::Icmp( animation, campaignClip ) ) {
		gameLocal.Warning( "Unknown campaign preview animation %s", animation );
		clip = preview.pose->ModelDef( )->GetSpecificAnim( campaignClip );
	}
	if ( !clip || preview.pose->AnimLength( clip ) <= 0 ) {
		gameLocal.Warning( "Missing character preview animation %s on %s", animation, family.c_str( ) );
		return;
	}
	preview.duration = preview.pose->AnimLength( clip );
	preview.start	 = now;
	preview.loop	 = !campaignClip || !preview.pose->GetAnim( clip )->IsAuthoredOneShot( );
	if ( preview.loop ) {
		preview.pose->CycleAnim( ANIMCHANNEL_ALL, clip, 0, 0 );
	} else {
		preview.pose->PlayAnim( ANIMCHANNEL_ALL, clip, 0, 0 );
	}
	preview.world = renderSystem->AllocRenderWorld( );
	preview.world->InitFromMap( NULL );
	if ( !PreviewLight( false ) || !PreviewLight( true ) ) {
		renderSystem->FreeRenderWorld( preview.world );
		preview.world = NULL;
		gameLocal.Warning( "Missing character preview lighting" );
	}
}
}

void jkx::ClearCharacterPreviewJK3MP( ) {
	if ( preview.world ) {
		renderSystem->FreeRenderWorld( preview.world );
	}
	delete preview.pose;
	preview = characterPreview_t( );
}

void jkx::DrawCharacterPreviewJK3MP( const idDict &page, const idStr &family, const idStr &skinName,
									 const idVec3 &tint ) {
	const idVec4 rect = page.GetVec4( "character_rect" );
	if ( family.IsEmpty( ) || skinName.IsEmpty( ) || rect.z <= 2 || rect.w <= 2 ) {
		return;
	}
	const bool	campaign  = !gameLocal.isMultiplayer && page.GetBool( "campaign" );
	const int	now		  = campaign ? Sys_Milliseconds( ) : gameLocal.realClientTime;
	const char *authored  = page.GetString( "character_model_g2anim", "BOTH_WALK1" );
	const char *animation = campaign && *ui_char_anim.GetString( ) ? ui_char_anim.GetString( ) : authored;
	if ( preview.family != family || preview.animation.Icmp( animation ) ||
		 preview.authored.Icmp( campaign ? authored : "" ) ) {
		PreviewFamily( family, animation, now, campaign ? authored : NULL );
	}
	if ( !preview.world ) {
		return;
	}
	renderEntity_t actor = { };
	actor.customSkin	 = declManager->FindSkin( skinName, false );
	if ( !actor.customSkin ) {
		return;
	}

	// codemp Item_Model_Paint frames the authored G2 bounds with the
	// original fixed distance factor, even when the menu specifies its FOV.
	const idVec3 mins = page.GetVector( "character_model_g2mins", "-16 -16 -24" );
	const idVec3 maxs = page.GetVector( "character_model_g2maxs", "16 16 32" );
	actor.origin.Set( HudModelDistanceMP( maxs.z - mins.z ), .5f * ( mins.y + maxs.y ), -.5f * ( mins.z + maxs.z ) );
	const int	rotation = page.GetInt( "character_model_rotation" );
	const float yaw		 = PreviewYawJK3( page.GetFloat( "character_model_angle" ), now, rotation );
	actor.axis			 = idAngles( 0, yaw, 0 ).ToMat3( );
	actor.hModel		 = preview.pose->ModelHandle( );
	actor.noShadow		 = true;
	// Keep the converted root height and wrap locally, without applying
	// accumulated walk displacement or running gameplay frame commands.
	const int time = PreviewFrameJK3( now - preview.start, preview.duration, preview.loop );
	if ( campaign ) {
		const idPlayer *player = gameLocal.GetLocalPlayer( );
		if ( player ) {
			PreviewTalkingHeadJK3SP( *player, *preview.pose, time );
		}
	}
	preview.pose->CreateFrame( time, true );
	preview.pose->GetJoints( &actor.numJoints, &actor.joints );
	preview.pose->GetBounds( time, actor.bounds );
	renderView_t view = { };
	for ( int i = 0; i < 4; ++i ) {
		view.shaderParms[ i ]  = 1;
		actor.shaderParms[ i ] = i == 3 ? 1 : tint[ i ];
	}
	if ( preview.handle < 0 ) {
		preview.handle = preview.world->AddEntityDef( &actor );
	} else {
		preview.world->UpdateEntityDef( preview.handle, &actor );
	}
	view.x		= rect.x + 1;
	view.y		= rect.y + 1;
	view.width	= rect.z - 2;
	view.height = rect.w - 2;
	view.fov_x	= page.GetFloat( "character_model_fovx", "50" );
	view.fov_y	= page.GetFloat( "character_model_fovy", "50" );
	view.viewaxis.Identity( );
	view.time = now;
	renderSystem->FlushGui( );
	preview.world->PushMarkedDefs( );
	preview.world->RenderScene( &view, RF_NO_GUI | RF_INDEPENDENT_VIEW );
}
