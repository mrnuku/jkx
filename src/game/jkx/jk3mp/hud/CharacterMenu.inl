#include "CharacterPreview.h"

static void CharacterListPaintJK3MP( const jkx::playerSetupMP_t &setup, const jkx::forceMenu_t &menu, const idStr &item,
									 int list, bool focused ) {
	const idVec4					 rect	= setup.Rect( item );
	const jkx::characterMenuJK3MP_t &draft	= setup.character;
	const jkx::setupScrollMP_t		 scroll = setup.CharacterScroll( list );
	const idVec4 border = focused ? colorRed : setup.page->GetVec4( item + "_bordercolor", ".5 .5 .5 1" );
	const float	 height = setup.page->GetFloat( item + "_elementheight" );
	const float	 y		= rect.y + rect.w - 17;
	const int	 thumb =
		scroll.DrawThumb( int( menu.mouseX - rect.x ), setup.dragging && draft.capture == list && !setup.repeat.step );
	SetupPictureMP( setup, "jk3/player_setup/scrollbar_arrow_left", idVec4( rect.x + 1, y, 16, 16 ), colorWhite );
	SetupPictureMP( setup, "jk3/saber_menu/scrollbar", idVec4( rect.x + 16, y, rect.z - 31, 16 ), colorWhite );
	SetupPictureMP( setup, "jk3/player_setup/scrollbar_arrow_right", idVec4( rect.x + rect.z - 17, y, 16, 16 ),
					colorWhite );
	SetupPictureMP( setup, "jk3/saber_menu/scrollbar_thumb", idVec4( rect.x + thumb, y, 16, 16 ), colorWhite );
	for ( int i = 0; i < scroll.MaxPage( ) && scroll.first + i < scroll.count; ++i ) {
		const int	index = scroll.first + i;
		const float x	  = rect.x + i * scroll.cell;
		if ( index == draft.selected[ list ] ) {
			SetupPanelMP( setup, x + 1, rect.y + 1, scroll.cell - 1, height - 1, border );
		}
		const idVec4 cell( x + 2, rect.y + 2, scroll.cell - 2, height - 2 );
		if ( list == 3 ) {
			const idVec3 color = draft.profile->GetVector( va( "tint_%d", index ) ) / 255.f;
			SetupPanelMP( setup, cell.x, cell.y, cell.z, cell.w, idVec4( color.x, color.y, color.z, 1 ) );
		} else {
			const idStr	 icon  = "jk3/portraits/" + draft.family + "/" + draft.Choice( list, index );
			const idVec3 color = draft.color / 255.f;
			SetupPictureMP( setup, icon, cell, idVec4( color.x, color.y, color.z, 1 ) );
		}
	}
}
