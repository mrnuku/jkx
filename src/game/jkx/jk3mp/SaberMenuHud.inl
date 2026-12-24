#include "SaberMenu.h"
#include "../weapon/SaberPreview.h"
#include "SaberHilts.h"

namespace {
const char *SaberLabel( int index ) {
	return common->GetLocalizedString( va( "#str_%d", 91200500 + index ) );
}

void SaberArt( const char *name, float x, float y, float width, float height ) {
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
	const bool dual	 = menu->Category( ) == 4;
	const int  type	 = dual ? 1 : menu->Category( ) == 5 ? 2 : 0;
	int		   over	 = -1;
	const int  hover = menu->pointer ? menu->Hit( over ) : -1;
	for ( int i = 0; i < 3; ++i ) {
		const bool focus = menu->pointer ? hover == 0 && over == i : !row && type == i;
		SaberChoice( SaberLabel( 2 + i ), 120, 112 + i * 16, 160, type == i, focus );
	}
	for ( int hand = 0; hand < ( dual ? 2 : 1 ); ++hand ) {
		const int				 slot = hand + 1;
		const jkx::saberListMP_t list = menu->List( slot );
		const int				 top  = list.top;
		jkxClassicMatchHud::Text( SaberLabel( 5 + hand ), 385, top - 8, 160, blue, 1.15f );
		// Item_ListBox_Paint reserves the right edge for the 16-unit scrollbar.
		ForcePanelMP( 305, top, 160, list.height, idVec4( 0, 0, .5f, .25f ) );
		SaberArt( "scrollbar_arrow_up_a", 448, top + 1, 16, 16 );
		SaberArt( "scrollbar", 448, top + 16, 16, list.height - 31 );
		SaberArt( "scrollbar_arrow_dwn_a", 448, top + list.height - 17, 16, 16 );
		SaberArt( "scrollbar_thumb", 448, list.Thumb( ), 16, 16 );
		for ( int i = 0; i < list.Rows( ) && list.first + i < list.count; ++i ) {
			const int	index = list.first + i;
			const char *hilt  = menu->Hilt( slot, index - list.selected );
			if ( hilt ) {
				const bool selected = index == list.selected;
				const bool focus	= menu->pointer ? hover == slot && over == index : row == slot && selected;
				SaberChoice( HiltLabel( hilt ), 306, top + 2 + i * 16, 142, selected, focus );
			}
		}
		const int x = hand ? 375 : 120;
		jkxClassicMatchHud::Text( SaberLabel( 7 + hand ), x + 75, 227, 155, blue, 1.15f );
		static const char *const colors[] = { "blue", "green", "orange", "purple", "yellow", "red" };
		for ( int i = 0; i < 6; ++i ) {
			const int  left		= x + 25 * i;
			const bool selected = !idStr::Icmp( colors[ i ], menu->Value( 3 + hand ) );
			const bool focus	= menu->pointer ? hover == 3 + hand && over == i : row == 3 + hand && selected;
			if ( selected ) {
				ForcePanelMP( left, 261, 24, focus ? 3 : 1, focus ? colorWhite : blue );
			}
			if ( focus ) {
				SaberArt( "menu_buttonback", left - 6, 236, 36, 24 );
			}
			SaberArt( va( "saber_icon_%s", colors[ i ] ), left, 237, 24, 24 );
		}
	}
	const int  now	 = Sys_Milliseconds( );
	const bool ready = jkxSaberPreview::DrawLoadout(
		*player, idVec4( 105, 260, 430, 128 ), menu->Category( ), menu->Value( 1 ), menu->Value( 2 ), menu->Value( 3 ),
		menu->Value( 4 ), 180 + ( now / 20 ) % 360, menu->motion.PrimaryY( now, true, dual ) );
	const bool apply = menu->pointer ? hover == 5 : row == 5;
	if ( apply ) {
		SaberArt( "menu_buttonback", 265, 400, 110, 32 );
	}
	jkxClassicMatchHud::Text( SaberLabel( 9 ), 320, 416, 148, apply ? colorWhite : idVec4( 1, .68f, 0, 1 ), 1.2f );
	if ( !ready || rejected ) {
		jkxClassicMatchHud::Text( SaberLabel( 24 ), 320, 441, 380, colorWhite );
	}
	if ( menu->pointer ) {
		ForcePanelMP( menu->mouseX - 2, menu->mouseY - 2, 4, 4, colorWhite );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
	return true;
}
}
