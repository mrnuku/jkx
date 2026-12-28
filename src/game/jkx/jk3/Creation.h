// Copyright (C) 2026 JKX
#pragma once
#include "../jk3mp/CharacterMenu.h"

namespace jkx {
inline void PublishCreation( idUserInterface &gui, const idDict &page, const characterMenuJK3MP_t &draft, int first ) {
	gui.SetStateInt( "jk.family", draft.species );
	gui.SetStateInt( "jk.tab", draft.tab );
	gui.SetStateInt( "jk.first", first );
	// Item_ListBox_Paint reserves the two arrow widths, the thumb and
	// the border. A four-cell row has no scroll controls until it overflows.
	const int overflow = draft.count[ draft.tab ] - 4;
	gui.SetStateBool( "jk.scrollable", overflow > 0 );
	gui.SetStateInt( "jk.thumb", overflow > 0 ? Min( 288, 47 + 242 * first / overflow ) : 47 );
	gui.SetStateString( "jk.skin", draft.Skin( ) );
	gui.SetStateString( "jk.body", draft.family + "_model" );
	gui.SetStateString( "jk.species",
						common->GetLocalizedString( page.GetString( va( "species%d_text", draft.species ) ) ) );
	for ( int i = 0; i < 4; ++i ) {
		gui.SetStateInt( va( "jk.chosen%d", i ), draft.selected[ i ] );
		const char *choice = draft.Choice( draft.tab, first + i );
		const idStr image  = *choice ? "q4-decl/jk3/portraits/" + draft.family + "/" + choice : idStr( );
		gui.SetStateString( va( "jk.part%d", i ), image );
	}
	for ( int i = 0; i < 3; ++i ) {
		gui.SetStateFloat( va( "jk.tint%d", i ), draft.color[ i ] / 255.0f );
	}
	for ( int i = 0; i < 9; ++i ) {
		const idStr material = page.GetString( va( "swatch_%s_%d", draft.family.c_str( ), i ) );
		gui.SetStateString( va( "jk.swatch%d", i ), material.IsEmpty( ) ? "" : va( "q4-decl/%s", material.c_str( ) ) );
	}
}

// Both character menus have independent drafts. Only the displayed feeder
// is scrolled. A species change discards indices from the old part lists.
inline bool EditCreationJK3( const idDict &state, characterMenuJK3MP_t &draft, bool opening, bool cycle, int &first ) {
	const int	stage  = state.GetInt( "jk.stage" );
	const idStr action = state.GetString( "jk.action" );
	const int	option = state.GetInt( "jk.option" );
	draft.tab		   = opening ? 1 : state.GetInt( "jk.tab" );
	if ( stage == 1 && action == "tab" ) {
		draft.tab = option;
	}
	if ( draft.tab < 0 || draft.tab > 2 ) {
		return false;
	}
	first = opening || cycle || action == "tab" ? 0 : state.GetInt( "jk.first" );
	if ( !opening && !cycle ) {
		for ( int i = 0; i < 4; ++i ) {
			const int selected = state.GetInt( va( "jk.chosen%d", i ) );
			if ( selected < 0 || selected >= draft.count[ i ] ) {
				return false;
			}
			draft.selected[ i ] = selected;
		}
		// Keep a custom playerTint even when no palette swatch matches it.
		for ( int i = 0; i < 3; ++i ) {
			draft.color[ i ] =
				idMath::ClampInt( 0, 255, idMath::Ftoi( state.GetFloat( va( "jk.tint%d", i ) ) * 255.0f + .5f ) );
		}
	}
	if ( opening || action == "tab" ) {
		first = Max( 0, draft.selected[ draft.tab ] - 3 );
	}
	if ( stage == 1 && action == "scroll" ) {
		first += option;
	}
	first = idMath::ClampInt( 0, Max( 0, draft.count[ draft.tab ] - 4 ), first );
	if ( stage == 1 && action == "part" && option >= 0 && option < 4 && first + option < draft.count[ draft.tab ] ) {
		draft.selected[ draft.tab ] = first + option;
	}
	if ( stage == 1 && action == "tint" && option >= 0 && option < draft.count[ 3 ] ) {
		draft.selected[ 3 ] = option;
		draft.color			= draft.profile->GetVector( va( "tint_%d", option ) );
	}
	if ( !declManager->FindSkin( draft.Skin( ), false ) ) {
		return false;
	}
	return true;
}
}
