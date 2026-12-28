// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/NameField.h"

constexpr bool NameEditXL( bool academy ) {
	jkx::nameFieldMP_t field;
	field.Begin( "Kyle", 4, 2 );
	field.StartEdit( academy );
	field.Type( 'R' );
	// A full field only admits replacement. Preserve the unedited suffix.
	if ( !field.editing || field.cursor != ( academy ? 0 : 1 ) || field.value[ 0 ] != ( academy ? 'K' : 'R' ) ||
		 field.value[ 1 ] != 'y' || field.Length( ) != 4 ) {
		return false;
	}
	field.MoveCursor( field.Length( ) );
	field.overstrike = true;
	if ( field.FinishEdit( academy, false, true ) != academy || field.editing || field.paintOffset ||
		 field.overstrike == academy ) {
		return false;
	}
	field.StartEdit( academy );
	field.overstrike = academy;
	if ( field.FinishEdit( academy, false, false ) ) {
		return false;
	}
	field.StartEdit( academy );
	return field.cursor == 0 && field.overstrike && field.FinishEdit( academy, true, false ) &&
		   field.overstrike != academy && !field.editing;
}

static_assert( NameEditXL( false ) );
static_assert( NameEditXL( true ) );
