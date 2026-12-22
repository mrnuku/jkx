#include "SaberMenu.h"
#include "../weapon/SaberPreview.h"
#include "SaberHilts.h"

namespace {
const char *SaberLabel( int index ) {
	return common->GetLocalizedString( va( "#str_%d", 91200500 + index ) );
}

void SaberArt( const char *name, int x, int y, int width, int height ) {
	renderSystem->SetColor( colorWhite );
	renderSystem->DrawStretchPic( x, y, width, height, 0, 0, 1, 1,
								  declManager->FindMaterial( va( "jk3/saber_menu/%s", name ) ) );
}

const char *HiltLabel( const char *name ) {
	// The catalog has nine single and five staff labels. Kyle has a
	// literal proper name in the profile, outside the two feeders.
	for ( int i = 2; i < 16; ++i ) {
		if ( !idStr::Icmp( name, jkx::hiltNames[ i ] ) ) {
			return SaberLabel( 10 + i - 2 );
		}
	}
	const idDict *profile = gameLocal.FindEntityDefDict( va( "jk3_saber_%s", name ), false );
	return profile ? profile->GetString( "name" ) : SaberLabel( 24 );
}

void SaberChoice( const char *label, int x, int y, int width, bool selected, bool focused ) {
	if ( focused ) {
		SaberArt( "menu_buttonback", x, y, width, 16 );
	}
	jkxClassicMatchHud::Text( label, x + width / 2, y + 8, width - 6,
							  focused	 ? colorWhite
							  : selected ? idVec4( 1, .68f, 0, 1 )
										 : idVec4( .61f, .61f, .96f, 1 ),
							  1.1f );
}

// ui/jamp/ingame_saber.menu positions are relative to (105,40).
bool DrawSaberMenuMP( ) {
	int						row;
	bool					rejected;
	const jkx::saberMenu_t *menu   = jkx::CurrentSaberMenuMP( row, rejected );
	idPlayer			   *player = gameLocal.GetLocalPlayer( );
	if ( !menu || !player || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return false;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const idVec4 blue( .55f, .85f, 1, 1 );
	SaberArt( "menu_box_dark", 105, 40, 430, 425 );
	SaberArt( "menu_blendbox", 125, 45, 390, 28 );
	jkxClassicMatchHud::Text( SaberLabel( 0 ), 320, 59, 380, blue, 1.6f );
	jkxClassicMatchHud::Text( SaberLabel( 1 ), 200, 89, 160, blue, 1.25f );
	const bool dual = menu->Category( ) == 4;
	const int  type = dual ? 1 : menu->Category( ) == 5 ? 2 : 0;
	for ( int i = 0; i < 3; ++i ) {
		SaberChoice( SaberLabel( 2 + i ), 120, 112 + i * 16, 160, type == i, !row && type == i );
	}
	for ( int hand = 0; hand < ( dual ? 2 : 1 ); ++hand ) {
		const int slot = hand + 1;
		const int top  = dual ? 90 + hand * 70 : 96;
		jkxClassicMatchHud::Text( SaberLabel( 5 + hand ), 385, top - 8, 160, blue, 1.15f );
		const int rows	= dual ? 3 : 7;
		int		  first = 0;
		while ( -first < rows / 2 && menu->Hilt( slot, first - 1 ) ) {
			--first;
		}
		while ( menu->Hilt( slot, first - 1 ) && !menu->Hilt( slot, first + rows - 1 ) ) {
			--first;
		}
		for ( int i = 0; i < rows; ++i ) {
			const char *hilt = menu->Hilt( slot, first + i );
			if ( hilt ) {
				const bool selected = first + i == 0;
				SaberChoice( HiltLabel( hilt ), 305, top + i * 16, 160, selected, row == slot && selected );
			}
		}
		const int x = hand ? 375 : 120;
		jkxClassicMatchHud::Text( SaberLabel( 7 + hand ), x + 75, 227, 155, blue, 1.15f );
		static const char *const colors[] = { "blue", "green", "orange", "purple", "yellow", "red" };
		for ( int i = 0; i < 6; ++i ) {
			const int left = x + 25 * i;
			if ( !idStr::Icmp( colors[ i ], menu->Value( 3 + hand ) ) ) {
				const bool focus = row == 3 + hand;
				ForcePanelMP( left, 261, 24, focus ? 3 : 1, focus ? colorWhite : blue );
				if ( focus ) {
					SaberArt( "menu_buttonback", left - 6, 236, 36, 24 );
				}
			}
			SaberArt( va( "saber_icon_%s", colors[ i ] ), left, 237, 24, 24 );
		}
	}
	const bool ready = jkxSaberPreview::DrawLoadout( *player, idVec4( 105, 260, 430, 128 ), menu->Category( ),
													 menu->Value( 1 ), menu->Value( 2 ), menu->Value( 3 ),
													 menu->Value( 4 ), 180 + ( Sys_Milliseconds( ) / 20 ) % 360 );
	if ( row == 5 ) {
		SaberArt( "menu_buttonback", 245, 400, 150, 32 );
	}
	jkxClassicMatchHud::Text( SaberLabel( 9 ), 320, 416, 148, row == 5 ? colorWhite : idVec4( 1, .68f, 0, 1 ), 1.2f );
	if ( !ready || rejected ) {
		jkxClassicMatchHud::Text( SaberLabel( 24 ), 320, 441, 380, colorWhite );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
	return true;
}
}
