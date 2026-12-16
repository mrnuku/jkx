#include "../../Game_local.h"
#include "../../Weapon.h"
#include "ClassicHud.h"
#include "../sp/hud/Datapad.h"
static idCVar cg_hudStyle( "cg_hudStyle", "classic", CVAR_GAME | CVAR_ARCHIVE, "Jedi gameplay HUD: classic or stock" );

static idCVar cg_missionInfoFlashTime( "cg_missionInfoFlashTime", "10000", CVAR_GAME | CVAR_INTEGER,
									   "Datapad update duration in milliseconds" );

int jkxClassicHud::MissionInfoFlashTime( ) {
	return Max( 0, cg_missionInfoFlashTime.GetInteger( ) );
}

void jkxClassicHud::ClassicPic( float x, float y, float width, float height, const char *material, bool centered,
								bool datapad, bool topAligned ) {
	const float hudScale	= idMath::ClampFloat( 0.5f, 2.0f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
	const float scale		= hudScale * float( SCREEN_WIDTH ) * Max( 1, renderSystem->GetScreenHeight( ) ) /
							  ( float( SCREEN_HEIGHT ) * Max( 1, renderSystem->GetScreenWidth( ) ) );
	const float anchor		= centered ? SCREEN_WIDTH * 0.5f : ( x >= SCREEN_WIDTH * 0.5f ? SCREEN_WIDTH : 0.0f );
	const float screenX		= datapad ? x + ( x < 320 ? 34 : -34 ) : anchor + ( x - anchor ) * scale;
	const float widthScale	= datapad ? 1.0f : scale;
	const float heightScale = datapad ? 1.0f : hudScale;
	const float screenY =
		datapad ? y - 114 : ( topAligned ? y * hudScale : SCREEN_HEIGHT + ( y - SCREEN_HEIGHT ) * hudScale );
	renderSystem->DrawStretchPic( screenX + Min( width, 0.0f ) * widthScale,
								  screenY + Min( height, 0.0f ) * heightScale, idMath::Fabs( width ) * widthScale,
								  idMath::Fabs( height ) * heightScale, width < 0 ? 1 : 0, height < 0 ? 1 : 0,
								  width < 0 ? 0 : 1, height < 0 ? 0 : 1, declManager->FindMaterial( material ) );
}

const char *jkxClassicHud::WeaponHudIcon( const idDict &definition ) {
	const char *name = definition.GetString( "classname" );
	if ( idStr::Icmp( name, "weapon_blaster" ) == 0 || idStr::Icmp( name, "weapon_e11" ) == 0 ) {
		return "textures/jk2/e11_icon";
	}
	if ( idStr::Icmp( name, "weapon_saber" ) == 0 ) {
		return "textures/jk2/saber_icon";
	}
	if ( idStr::Icmp( name, "weapon_baton" ) == 0 ) {
		return "textures/jk2/baton_icon";
	}
	return definition.GetString( "inv_icon" );
}

bool jkxClassicHud::ClassicHudActive( ) {
	return ( gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET || gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP ||
			 gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) &&
		   idStr::Icmp( cg_hudStyle.GetString( ), "classic" ) == 0;
}

bool jkxClassicHud::MultiplayerActive( ) {
	return gameLocal.isMultiplayer && ClassicHudActive( );
}

void jkxClassicHud::DrawClassicHud( idPlayer &player, int selected, int switchTime, bool datapad,
									const idEntity *boss ) {
	if ( !ClassicHudActive( ) ) {
		return;
	}
	if ( MultiplayerActive( ) ) {
		if ( datapad ) {
			return;
		}
		if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
			DrawHUDJK3( player, selected, switchTime, NULL );
		} else {
			DrawHUDJK2( player, selected, switchTime, false, NULL );
		}
		return;
	}
	if ( !datapad && player.objectiveSystem && player.spawnArgs.GetBool( "pending_objective_notice" ) ) {
		player.objectiveSystem->SetStateBool(
			gameLocal.CampaignTitle( ) == jkx::GAME_JK3 ? "mission_notice_jk3" : "mission_notice_jk2", true );
	}
	if ( gameLocal.CampaignTitle( ) == jkx::GAME_JK3 ) {
		if ( datapad ) {
			jkxDatapad::DrawJK3( player );
			return;
		}
		DrawHUDJK3( player, selected, switchTime, boss );
	} else {
		DrawHUDJK2( player, selected, switchTime, datapad, boss );
	}
}

void jkxClassicHud::DrawClassicHealthMeter( int health, int maximum, bool topCenter ) {
	const float x		 = topCenter ? ( SCREEN_WIDTH - 128 ) * 0.5f : 2.0f;
	const float y		 = topCenter ? 0.0f : SCREEN_HEIGHT - 64.0f;
	const float fraction = idMath::ClampFloat( 0, 1, float( health ) / Max( 1, maximum ) );
	renderSystem->SetColor4( 0, 0, 0, 0.3f );
	jkxClassicHud::ClassicPic( x + ( topCenter ? 22 : 12 ), y + ( topCenter ? 18 : 14 ), 94, 32, "_white", topCenter,
							   false, topCenter );
	renderSystem->SetColor4( 1, 0, 0, 0.5f );
	jkxClassicHud::ClassicPic( x + ( topCenter ? 25 : 16 ), y + ( topCenter ? 22 : 23 ), 87 * fraction, 19, "_white",
							   topCenter, false, topCenter );
	renderSystem->SetColor( colorWhite );
	if ( topCenter ) {
		jkxClassicHud::ClassicPic( x + 128, y + 64, -128, -64, "jk2/classic/atst_health_frame", true, false, true );
	} else {
		jkxClassicHud::ClassicPic( x, y, 128, 64, "jk2/classic/atst_health_frame" );
	}
}
