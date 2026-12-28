// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/NameField.h"

namespace {
constexpr bool TestSetupNameMP( ) {
	jkx::nameFieldMP_t field;
	field.Begin( "Jan", 4 );
	field.Type( 8 );
	if ( field.changed || field.PublishOnClose( true ) ) {
		return false;
	}
	field.Type( 'X' );
	field.Type( 'Z' );
	if ( field.cursor != 1 || field.Length( ) != 4 || field.value[ 1 ] != 'J' || !field.PublishOnClose( true ) ||
		 field.PublishOnClose( false ) ) {
		return false;
	}
	field.Type( 8 );
	field.Remove( false );
	field.overstrike = true;
	field.Type( 'i' );
	field.Type( 9 );
	field.Type( 256 );
	field.Type( '\\' );
	if ( field.Length( ) != 2 || field.value[ 0 ] != 'i' || field.value[ 1 ] != 'n' || field.cursor != 1 ) {
		return false;
	}
	field.Begin( "J", 4 );
	field.Remove( false );
	if ( field.PublishOnClose( true ) ) {
		return false;
	}
	field.Begin( "Kyle", 2 );
	return field.Length( ) == 2 && !field.changed && field.cursor == 0;
}

static_assert( TestSetupNameMP( ) );
}
