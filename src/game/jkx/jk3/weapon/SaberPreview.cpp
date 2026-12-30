// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "SaberPreview.h"
#include "../../jk3sp/weapon/SaberMenu.h"
#include "../../jk3sp/hud/Moves.h"
#include "../../weapon/SaberMoveController.h"
#include "SaberEquipment.h"
#include "../../weapon/SaberBlade.h"
#include "SaberMenuBlade.h"
#include "../../weapon/SaberPickup.h"
#include "../../weapon/SaberWrist.h"

static idCVar g_showSaberPreview( "g_showSaberPreview", "0", CVAR_GAME | CVAR_INTEGER,
								  "Academy Moves preview category (1-5)", 0, 5 );

namespace {
struct previewSlot_t {
	idAnimator *pose   = NULL;
	int			handle = -1;
	idStr		name;
	qhandle_t	beams[ 8 ][ jkx::SABER_BLADE_PARTS ];
};

idRenderWorld	  *scene;
previewSlot_t	   actor;
previewSlot_t	   hilts[ 2 ];
idStr			   clip;
int				   started;
float			   cameraHeight;
bool			   testing;
bool			   drewMenu;
int				   previewCategory = -1;
jkx::movePreview_t demonstration;

// UI_GetSaberForMenu substitutes only for the demonstration. Never write a
// replacement into the actor's loadout or the server's pending userinfo.
const char *MenuHilt( const char *name, bool mp, int category, bool character ) {
	const idDict *profile = jkx::SaberDefinition( name );
	if ( mp && ( !profile || profile->GetBool( "notInMP" ) ) ) {
		name	= "kyle";
		profile = jkx::SaberDefinition( name );
	}
	const char				*type	= profile ? profile->GetString( "saberType" ) : "";
	const bool				 single = !idStr::Icmp( type, "SABER_SINGLE" );
	const bool				 none	= !*type || !idStr::Icmp( type, "SABER_NONE" );
	const jkx::previewHilt_t choice = jkx::PreviewHilt( character, category, single, none );
	if ( choice == jkx::previewHilt_t::STAFF ) {
		return "dual_1";
	}
	if ( choice == jkx::previewHilt_t::SINGLE ) {
		return mp ? "kyle" : "single_1";
	}
	return name;
}

void SetupScene( ) {
	scene = renderSystem->AllocRenderWorld( );
	scene->InitFromMap( NULL );
	idDict args;
	args.Set( "classname", "light" );
	args.Set( "origin", "-80 50 90" );
	args.Set( "light_radius", "260 260 260" );
	args.Set( "_color", "0.85 0.85 0.85" );
	renderLight_t light = { };
	gameEdit->ParseSpawnArgsToRenderLight( &args, &light );
	scene->AddLightDef( &light );
}

bool SetupModel( previewSlot_t &slot, const char *name, const char *model ) {
	slot.name = name;
	slot.pose = new idAnimator;
	for ( qhandle_t( &handles )[ jkx::SABER_BLADE_PARTS ] : slot.beams ) {
		for ( qhandle_t &handle : handles ) {
			handle = -1;
		}
	}
	return slot.pose->SetModel( model ) != NULL;
}

void Submit( previewSlot_t &slot, const idVec3 &position, const idMat3 &basis, int time, idPlayer *source ) {
	// idVec4's default constructor leaves the optional visibility colors
	// uninitialized. Preview models must not inherit world highlights.
	renderEntity_t model;
	memset( &model, 0, sizeof( model ) );
	model.hModel		 = slot.pose->ModelHandle( );
	model.origin		 = position;
	model.axis			 = basis;
	model.noShadow		 = true;
	if ( source ) {
		model.customSkin = source->GetSkin( );
	}
	for ( int i = 0; i < 4; ++i ) {
		model.shaderParms[ i ] = source ? source->GetRenderEntity( )->shaderParms[ i ] : 1;
	}
	slot.pose->CreateFrame( time, true );
	slot.pose->GetJoints( &model.numJoints, &model.joints );
	slot.pose->GetBounds( time, model.bounds );
	if ( slot.handle < 0 ) {
		slot.handle = scene->AddEntityDef( &model );
	} else {
		scene->UpdateEntityDef( slot.handle, &model );
	}
}

bool DrawHiltPose( const renderView_t &view, previewSlot_t &slot, const idDict &profile, const idVec3 &position,
				   const idMat3 &basis, const idVec3 &tint, int &count, bool retained ) {
	Submit( slot, position, basis, view.time, NULL );
	const int blades = profile.GetInt( "numBlades", "1" );
	if ( blades < 1 || blades > 8 ) {
		return false;
	}
	const idMaterial *gradient =
		declManager->FindMaterial( retained ? "jkx/saber/preview_gradient" : "jkx/saber/blade_gradient" );
	for ( int i = 0; i < blades; ++i ) {
		const idStr key = va( "menuBlade%d_", i + 1 );
		if ( !profile.FindKey( key + "visible" ) ) {
			return false;
		}
		const float length = profile.GetFloat( key + "length" );
		const float radius = profile.GetFloat( key + "radius" );
		if ( !profile.GetBool( key + "visible" ) || length < 0.5f || radius <= 0 ) {
			continue;
		}
		idVec3 offset;
		idMat3 socket;
		if ( !jkx::SaberPoseSocket( *slot.pose, profile, offset, socket, i + 1 ) ) {
			return false;
		}
		idVec3 origin = position + offset * basis;
		socket *= basis;
		idVec3 direction;
		if ( !jkx::SaberMenuBlade( profile.GetString( "saberType" ), i,
								   i == 0 && profile.GetBool( "blade1_legacyFlash" ), gameLocal.isMultiplayer,
								   socket[ 0 ], socket[ 1 ], socket[ 2 ], origin, direction,
								   renderSystem->GetScreenWidth( ) / 640.0f ) ) {
			continue;
		}
		const jkx::saberPulse_t pulse = { 1, 1, 0 };
		jkx::PresentSaberBlade( slot.beams[ i ], 0, 0, origin, origin + direction * length, tint, gradient, &view,
								pulse, radius / 3.0f, scene );
		++count;
	}
	return true;
}

bool DrawHilt( const renderView_t &view, idPlayer &player, int hand, const idMat3 &orientation, int &count ) {
	previewSlot_t &slot	   = hilts[ hand ];
	const idDict  *profile = jkx::SaberDefinition( slot.name );
	idVec3		   position;
	idMat3		   basis;
	if ( !profile || !jkx::SaberPreviewHandPose( *actor.pose, view.time, hand, position, basis ) ) {
		return false;
	}
	position *= orientation;
	basis *= orientation;
	// UI_SaberDrawBlade selects one color per hilt, including both staff ends.
	const char	*color = player.spawnArgs.GetString( va( "sab_color%d_1", hand + 1 ), "default" );
	const idVec3 tint  = jkx::SaberNameTint(
		!idStr::Icmp( color, "default" ) ? player.spawnArgs.GetString( "saber_color", "blue" ) : color );
	return DrawHiltPose( view, slot, *profile, position, basis, tint, count, false );
}
}

void jkxSaberPreview::Clear( ) {
	if ( scene ) {
		renderSystem->FreeRenderWorld( scene );
		scene = NULL;
	}
	for ( previewSlot_t &slot : hilts ) {
		delete slot.pose;
		slot = previewSlot_t( );
	}
	delete actor.pose;
	actor = previewSlot_t( );
	clip.Clear( );
	testing			= false;
	drewMenu		= false;
	previewCategory = -1;
	demonstration	= jkx::movePreview_t( );
}

bool jkxSaberPreview::Draw( idPlayer &player, const idVec4 &rect, int category, const char *primary,
							const char *secondary, const char *animation, float yaw, int move, bool replay ) {
	const bool			  moves = move >= -1;
	const idDeclModelDef *model = player.GetAnimator( )->ModelDef( );
	if ( !model || player.GetGameTitle( ) != jkx::GAME_JK3 || category < 0 || category > 5 || rect.z <= 0 ||
		 rect.w <= 0 ) {
		Clear( );
		return false;
	}
	const idStr right	= MenuHilt( primary, gameLocal.isMultiplayer, category, true );
	const idStr left	= category == 4 ? MenuHilt( secondary, gameLocal.isMultiplayer, category, true ) : "";
	const bool	replace = !scene || previewCategory != ( moves ? category : -1 ) || actor.name != model->GetName( ) ||
						  clip != animation || hilts[ 0 ].name != right || hilts[ 1 ].name != left;
	if ( replace ) {
		Clear( );
		if ( !SetupModel( actor, model->GetName( ), model->GetName( ) ) || !actor.pose->GetAnim( animation ) ) {
			Clear( );
			return false;
		}
		previewCategory = moves ? category : -1;
		clip			= animation;
		started			= Sys_Milliseconds( );
		actor.pose->CycleAnim( ANIMCHANNEL_ALL, actor.pose->GetAnim( animation ), 0, 0 );
		// Frame the initial pelvis once. Following it throughout a move
		// would cancel the motion of the demonstration itself.
		idVec3				center;
		idMat3				axis;
		const jointHandle_t pelvis = actor.pose->GetJointHandle( "pelvis" );
		if ( pelvis == INVALID_JOINT || !actor.pose->GetJointTransform( pelvis, 0, center, axis ) ) {
			Clear( );
			return false;
		}
		cameraHeight = center.z;
		for ( int hand = 0; hand < ( left.Length( ) ? 2 : 1 ); ++hand ) {
			const char	 *name	  = hand ? left.c_str( ) : right.c_str( );
			const idDict *profile = jkx::SaberDefinition( name );
			if ( !profile || !profile->FindKey( "hilt" ) ||
				 !SetupModel( hilts[ hand ], name, profile->GetString( "hilt" ) ) ) {
				Clear( );
				return false;
			}
		}
		SetupScene( );
	}
	renderView_t view  = { };
	const float	 ratio = ( 640.0f * Max( 1, renderSystem->GetScreenHeight( ) ) ) /
						 ( 480.0f * Max( 1, renderSystem->GetScreenWidth( ) ) );
	view.x			   = 320 + ( rect.x - 320 ) * Min( 1.0f, ratio );
	view.y			   = 240 + ( rect.y - 240 ) * Min( 1.0f, 1.0f / ratio );
	view.width		   = rect.z * Min( 1.0f, ratio );
	view.height		   = rect.w * Min( 1.0f, 1.0f / ratio );
	view.fov_y		   = 40;
	view.fov_x		   = RAD2DEG( 2 * idMath::ATan( idMath::Tan( DEG2RAD( 20.0f ) ) * rect.z / rect.w ) );
	view.vieworg.Set( -188, 0, cameraHeight );
	view.viewaxis.Identity( );
	view.time = Sys_Milliseconds( ) - started;
	for ( int i = 0; i < 4; ++i ) {
		view.shaderParms[ i ] = 1;
	}
	if ( moves ) {
		// Crop the Moves panel's negative top symmetrically in menu space,
		// preserving the optical center on the same canvas as the datapad.
		const float top	   = Max( 0.f, rect.y );
		const float height = rect.w - 2 * ( top - rect.y );
		view.y			   = 240 + ( top - 240 ) * Min( 1.f, 1.f / ratio );
		view.height		   = height * Min( 1.f, 1.f / ratio );
		view.fov_x	= 50;
		view.fov_y		   = RAD2DEG( 2 * idMath::ATan( idMath::Tan( DEG2RAD( 25.0f ) ) * height / rect.w ) );
		view.vieworg.Set( -27.5f / 0.268f, 0, 17.5f );
		if ( replace || replay ) {
			const int selected = jkx::PreviewMoveSelection( move, replay );
			if ( !demonstration.Select( player, *actor.pose, category, selected, view.time ) ) {
				Clear( );
				return false;
			}
			gameLocal.DPrintf( "Academy Moves category=%d index=%d\n", category, selected );
		}
		demonstration.Update( player, *actor.pose, view.time );
		if ( !gameLocal.isMultiplayer ) {
			jkx::PreviewTalkingHeadJK3SP( player, *actor.pose, view.time );
		}
		drewMenu = true;
	}
	const idMat3 orientation = idAngles( 0, yaw, 0 ).ToMat3( );
	Submit( actor, vec3_origin, orientation, view.time, &player );
	int count = 0;
	for ( int hand = 0; hand < ( left.Length( ) ? 2 : 1 ); ++hand ) {
		if ( !DrawHilt( view, player, hand, orientation, count ) ) {
			Clear( );
			return false;
		}
	}
	scene->PushMarkedDefs( );
	scene->RenderScene( &view, RF_NO_GUI | RF_INDEPENDENT_VIEW );
	if ( replace ) {
		gameLocal.DPrintf( "Saber preview %s [%s] [%s] blades=%d anim=%s\n", actor.name.c_str( ), right.c_str( ),
						   left.c_str( ), count, clip.c_str( ) );
	}
	return true;
}

bool jkxSaberPreview::DrawLoadout( idPlayer &player, const idVec4 &rect, int category, const char *primary,
								   const char *secondary, const char *rightColor, const char *leftColor, float yaw,
								   float primaryY, float primaryX ) {
	if ( player.GetGameTitle( ) != jkx::GAME_JK3 ) {
		Clear( );
		return false;
	}
	return RenderLoadout( rect, category, primary, secondary, rightColor, leftColor, yaw, primaryY, primaryX, false );
}

bool jkxSaberPreview::DrawCreation( const char *model, int color, int time ) {
	if ( gameLocal.IsMultiplayerMode( ) || !model || !*model || color < 0 || color >= 5 ) {
		return false;
	}
	jkx::campaignSaberMenu_t menu = { };
	menu.color[ 0 ]				  = color;
	// The creation menu precedes the player. Resolve only the authored single hilts.
	for ( int i = 0; i < 9; ++i ) {
		menu.hilt[ 0 ]		  = i;
		const idStr	  name	  = menu.Hilt( 0 );
		const idDict *profile = jkx::SaberDefinition( name );
		if ( profile && !idStr::Icmp( profile->GetString( "hilt" ), model ) ) {
			return RenderLoadout( idVec4( 12, 240, 615, 170 ), 2, name, "", menu.Color( 0 ), "",
								  jkx::PreviewYawJK3( 180, time, 20 ), menu.motion.PrimaryY( time ), 0, true );
		}
	}
	return false;
}

bool jkxSaberPreview::RenderLoadout( const idVec4 &rect, int category, const char *primary, const char *secondary,
									 const char *rightColor, const char *leftColor, float yaw, float primaryY,
									 float primaryX, bool retained ) {
	const bool mp	= !retained && gameLocal.isMultiplayer;
	const bool dual = category == 4;
	if ( ( category != 2 && !dual && category != 5 ) || rect.z <= 0 || rect.w <= 0 || !primary || !rightColor ||
		 ( dual && ( !secondary || !leftColor ) ) ) {
		Clear( );
		return false;
	}
	const idStr right = MenuHilt( primary, mp, category, false );
	const idStr left  = dual ? MenuHilt( secondary, mp, category, false ) : "";
	const bool	replace =
		!scene || actor.pose || previewCategory != category || hilts[ 0 ].name != right || hilts[ 1 ].name != left;
	if ( replace ) {
		Clear( );
		SetupScene( );
		previewCategory = category;
		started			= Sys_Milliseconds( );
	}
	// Both menus crop square model items. Preserve their projection and
	// Item_Model_Paint's depth derived from the 0..20 G2 bounds.
	renderView_t view = { };
	view.x			  = rect.x;
	view.y			  = rect.y;
	view.width		  = Min( 640.0f - rect.x, rect.z + idMath::Ceil( primaryX ) );
	view.height		  = rect.w;
	// Item_Model_Paint insets each square by one unit on each side.
	// Extend the shared view during the popup's horizontal transition
	// without moving the second hilt or changing either model's scale.
	const float side		  = rect.z - 2;
	const float tangent		  = idMath::Tan( DEG2RAD( 37.5f ) );
	view.fov_x				  = RAD2DEG( 2 * idMath::ATan( tangent * view.width / side ) );
	view.fov_y				  = RAD2DEG( 2 * idMath::ATan( tangent * rect.w / side ) );
	const float viewportWidth = view.width;
	if ( retained ) {
		// The RmlUi node already crops the square retail item to its visible strip.
		view.x		= 0;
		view.y		= 0;
		view.width	= 640;
		view.height = 480;
	} else if ( !mp ) {
		// In-game saber.menu shares the centered campaign canvas. Only
		// fit the viewport here, keeping the authored crop and projection.
		const float ratio = ( 640.f * Max( 1, renderSystem->GetScreenHeight( ) ) ) /
							( 480.f * Max( 1, renderSystem->GetScreenWidth( ) ) );
		const float sx	  = Min( 1.f, ratio );
		const float sy	  = Min( 1.f, 1.f / ratio );
		view.x			  = 320 + ( view.x - 320 ) * sx;
		view.y			  = 240 + ( view.y - 240 ) * sy;
		view.width *= sx;
		view.height *= sy;
	}
	view.viewaxis.Identity( );
	view.time = Sys_Milliseconds( ) - started;
	for ( int i = 0; i < 4; ++i ) {
		view.shaderParms[ i ] = 1;
	}
	// OpenJK restores the sideways spin for standalone Ghoul2 hilts.
	const idMat3 orientation = idAngles( yaw, 0, 90 ).ToMat3( );
	const float	 depth		 = 10.0f / 0.268f;
	const float	 units		 = 2.0f * depth * tangent / side;
	// idVec3 has a non-initializing default constructor. Place the camera
	// explicitly, as in the animated character preview.
	view.vieworg.Set( -depth, 0, 0 );
	int count = 0;
	for ( int hand = 0; hand < ( dual ? 2 : 1 ); ++hand ) {
		const idStr	  &name	   = hand ? left : right;
		const idDict  *profile = jkx::SaberDefinition( name );
		previewSlot_t &slot	   = hilts[ hand ];
		if ( !profile || !profile->FindKey( "hilt" ) ||
			 ( replace && !SetupModel( slot, name, profile->GetString( "hilt" ) ) ) ) {
			Clear( );
			return false;
		}
		// ingame_saber.menu positions the 430-square items 60 units apart.
		// Campaign saber.menu moves the first 615-square item up 50 units
		// for dual sabers and leaves the second at its authored y of -50.
		const float center =
			rect.z * 0.5f - rect.y + ( mp ? 41.0f : 0.0f ) + ( hand ? ( mp ? 40.0f : -50.0f ) : primaryY );
		const float	 horizontal = ( viewportWidth - rect.z ) * 0.5f - ( hand ? 0.0f : primaryX );
		const idVec3 position( 0, 10.0f + horizontal * units, -10.0f + ( rect.w * 0.5f - center ) * units );
		const idVec3 tint = jkx::SaberNameTint( hand ? leftColor : rightColor );
		if ( !DrawHiltPose( view, slot, *profile, position, orientation, tint, count, retained ) ) {
			Clear( );
			return false;
		}
	}
	scene->PushMarkedDefs( );
	scene->RenderScene( &view, RF_NO_GUI | RF_INDEPENDENT_VIEW );
	if ( replace ) {
		gameLocal.DPrintf( "Saber loadout [%s] [%s] blades=%d colors=%s/%s\n", right.c_str( ), left.c_str( ), count,
						   rightColor, dual ? leftColor : "none" );
	}
	drewMenu = true;
	return true;
}

void jkxSaberPreview::DrawTest( idPlayer &player ) {
	// The datapad or loadout already rendered during the HUD pass. Release its private
	// world on the first frame after a tab change or close.
	if ( drewMenu ) {
		drewMenu = false;
		return;
	}
	if ( previewCategory >= 0 ) {
		Clear( );
	}
	const int category = g_showSaberPreview.GetInteger( );
	if ( !category ) {
		if ( testing ) {
			Clear( );
		}
		return;
	}
	const char *animations[] = { "",
								 "BOTH_SABERFAST_STANCE",
								 "BOTH_STAND2",
								 "BOTH_SABERSLOW_STANCE",
								 "BOTH_SABERDUAL_STANCE",
								 "BOTH_SABERSTAFF_STANCE" };
	if ( !Draw( player, idVec4( 110, 30, 420, 420 ), category, player.spawnArgs.GetString( "sab_primary", "single_1" ),
				player.spawnArgs.GetString( "sab_secondary" ), animations[ category ], 150 ) ) {
		gameLocal.Warning( "Saber preview unavailable for category %d", category );
		g_showSaberPreview.SetInteger( 0 );
		return;
	}
	testing = true;
}
