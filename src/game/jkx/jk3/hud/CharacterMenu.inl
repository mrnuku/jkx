// Copyright (C) 2026 JKX
#include "CharacterPreview.h"

static void CharacterListPaintJK3( const jkx::playerSetupMP_t &setup, const jkx::forceMenu_t &menu, const idStr &item,
								   int list, bool focused ) {
	const idVec4					 rect	= setup.Rect( item );
	const jkx::characterMenuJK3_t	&draft	= setup.character;
	const jkx::setupScrollMP_t		 scroll = setup.CharacterScroll( list );
	const int						 thumb =
		scroll.DrawThumb( int( menu.mouseX - rect.x ), setup.dragging && draft.capture == list && !setup.repeat.step );
	const int	count = idMath::ClampInt( 0, scroll.MaxPage( ), scroll.count - scroll.first );
	const char *role  = draft.Group( list );
	SetupListBar( setup, role, thumb, scroll.first, count, draft.selected[ list ], focused );
	if ( list != 3 ) {
		for ( int c = 0; c < 3; ++c ) {
			setup.document->SetStateFloat( va( "partTint%d", c ), draft.color[ c ] / 255.f );
		}
	}
	for ( int i = 0; i < count; ++i ) {
		const int index = scroll.first + i;
		idStr	  material;
		if ( list == 3 ) {
			material = setup.page->GetString( va( "swatch_%s_%d", draft.family.c_str( ), index ) );
			setup.document->SetStateBool( va( "tint_white%d", i ), material == "_white" );
		} else {
			material = "jk3/portraits/" + draft.family + "/" + draft.Choice( list, index );
		}
		const idStr source = SetupPictureMP( material );
		setup.document->SetStateString( va( "%s_icon%d", role, i ), source );
	}
}
