#include "../../Game_local.h"
#include "../../Weapon.h"
#include "ClassicHud.h"
static idCVar cg_hudStyle( "cg_hudStyle", "classic", CVAR_GAME | CVAR_ARCHIVE, "Jedi gameplay HUD: classic or stock" );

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
	return gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET && idStr::Icmp( cg_hudStyle.GetString( ), "classic" ) == 0;
}

void jkxClassicHud::DrawClassicHud( idPlayer &player, int selected, int switchTime, bool datapad,
									const idEntity *boss ) {
	if ( ClassicHudActive( ) ) {
		DrawHUDJK2( player, selected, switchTime, datapad, boss );
	}
}
