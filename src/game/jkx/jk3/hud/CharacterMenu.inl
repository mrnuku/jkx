// Copyright (C) 2026 JKX
#include "CharacterPreview.h"

static void CharacterListPaintJK3( const jkx::playerSetupMP_t &setup, const jkx::forceMenu_t &menu, const idStr &item,
								   int list, bool focused ) {
	const idVec4					 rect	= setup.Rect( item );
	const jkx::characterMenuJK3_t	&draft	= setup.character;
	const jkx::setupScrollMP_t		 scroll = setup.CharacterScroll( list );
	const idVec4 border = focused ? colorRed : setup.page->GetVec4( item + "_bordercolor", ".5 .5 .5 1" );
	const float	 height = setup.page->GetFloat( item + "_elementheight" );
	const int	 thumb =
		scroll.DrawThumb( int( menu.mouseX - rect.x ), setup.dragging && draft.capture == list && !setup.repeat.step );
	SetupListBar( setup, draft.Group( list ), rect, thumb );
	for ( int i = 0; i < scroll.MaxPage( ) && scroll.first + i < scroll.count; ++i ) {
		const int	index = scroll.first + i;
		const float x	  = rect.x + i * scroll.cell;
		if ( index == draft.selected[ list ] ) {
			SetupPanelMP( setup, x + 1, rect.y + 1, scroll.cell - 1, height - 1, border );
		}
		const idVec4 cell( x + 2, rect.y + 2, scroll.cell - 2, height - 2 );
		if ( list == 3 ) {
			const char *swatch = setup.page->GetString( va( "swatch_%s_%d", draft.family.c_str( ), index ) );
			SetupPictureMP( setup, swatch, cell, colorWhite );
		} else {
			const idStr	 icon  = "jk3/portraits/" + draft.family + "/" + draft.Choice( list, index );
			const idVec3 color = draft.color / 255.f;
			SetupPictureMP( setup, icon, cell, idVec4( color.x, color.y, color.z, 1 ) );
		}
	}
}
