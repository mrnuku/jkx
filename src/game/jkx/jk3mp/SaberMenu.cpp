#include "../../Game_local.h"
#include "SaberMenu.h"
#include "SaberHilts.h"
#include "../mp/SaberLoadout.h"
#include "../weapon/SaberMoveController.h"
#include "../weapon/SaberEquipment.h"

namespace jkx {
namespace {
constexpr int hiltCount = sizeof( hiltNames ) / sizeof( hiltNames[ 0 ] );

bool MenuHiltAllowed( int index ) {
	if ( index <= 0 || index >= hiltCount ) {
		return false;
	}
	const idDict *profile = SaberDefinition( hiltNames[ index ] );
	return ValidHilt( profile ) && !profile->GetBool( "notInMP" ) &&
		   profile->GetBool( "twoHanded" ) == ( SaberPairStyleJK3MP( index, 0 ) == 7 );
}

int ReadMenuHilt( const char *name, bool offhand, int available ) {
	if ( offhand && ( !*name || !idStr::Icmp( name, "none" ) || !idStr::Icmp( name, "remove" ) ) ) {
		return 0;
	}
	for ( int i = 1; i < hiltCount; ++i ) {
		if ( ( available & ( 1 << i ) ) && !idStr::Icmp( name, hiltNames[ i ] ) ) {
			return offhand && SaberPairStyleJK3MP( i, 0 ) == 7 ? 0 : i;
		}
	}
	return 1;
}
}

// UI_GetSaberCvars edits a copy. Cancel just discards it on the next open.
void saberMenu_t::Open( ) {
	available = 0;
	for ( int i = 1; i < hiltCount; ++i ) {
		if ( MenuHiltAllowed( i ) ) {
			available |= 1 << i;
		}
	}
	primary		= ReadMenuHilt( cvarSystem->GetCVarString( "saber1" ), false, available );
	secondary	= SaberPairStyleJK3MP( primary, 0 ) == 7
					  ? 0
					  : ReadMenuHilt( cvarSystem->GetCVarString( "saber2" ), true, available );
	colors[ 0 ] = SaberColorMP( cvarSystem->GetCVarInteger( "color1" ), false, -1, false );
	colors[ 1 ] = SaberColorMP( cvarSystem->GetCVarInteger( "color2" ), false, -1, false );
}

int saberMenu_t::Category( ) const {
	const int style = SaberPairStyleJK3MP( primary, secondary );
	return style == 7 ? 5 : style == 6 ? 4 : 2;
}

int saberMenu_t::HiltIndex( int row, int offset, bool wrap ) const {
	const int current = row == 1 ? primary : row == 2 ? secondary : 0;
	if ( !current ) {
		return 0;
	}
	const bool staff = Category( ) == 5;
	const int  step	 = offset < 0 ? -1 : 1;
	if ( !offset ) {
		return ( available & ( 1 << current ) ) ? current : 0;
	}
	int i = current;
	for ( int visited = 1; visited < hiltCount; ++visited ) {
		i += step;
		if ( i == 0 || i == hiltCount ) {
			if ( !wrap ) {
				break;
			}
			i = step > 0 ? 1 : hiltCount - 1;
		}
		if ( !( available & ( 1 << i ) ) || ( SaberPairStyleJK3MP( i, 0 ) == 7 ) != staff ) {
			continue;
		}
		offset -= step;
		if ( !offset ) {
			return i;
		}
	}
	return 0;
}

const char *saberMenu_t::Hilt( int row, int offset ) const {
	const int index = HiltIndex( row, offset, false );
	return index ? hiltNames[ index ] : nullptr;
}

const char *saberMenu_t::Value( int row ) const {
	switch ( row ) {
		case 0:
			return Category( ) == 5 ? "staff" : secondary ? "dual" : "single";
		case 1:
			return hiltNames[ primary ];
		case 2:
			return secondary ? hiltNames[ secondary ] : "none";
		case 3:
		case 4:
			return bladeColors[ colors[ row - 3 ] ];
		default:
			return "";
	}
}

void saberMenu_t::Cycle( int row, int direction ) {
	if ( !primary || !direction || ( !secondary && ( row == 2 || row == 4 ) ) ) {
		return;
	}
	const int step = direction < 0 ? -1 : 1;
	if ( row == 0 ) {
		// ui/jamp/ingame_saber.menu resets the hilts on type changes.
		const int type = Category( ) == 5 ? 2 : secondary ? 1 : 0;
		const int next = ( type + step + 3 ) % 3;
		primary		   = next == 2 ? 11 : 2;
		secondary	   = next == 1 ? 2 : 0;
	} else if ( row == 1 || row == 2 ) {
		const int next = HiltIndex( row, step, true );
		if ( next ) {
			if ( row == 1 ) {
				primary = next;
			} else {
				secondary = next;
			}
		}
	} else if ( row == 3 || row == 4 ) {
		// The color buttons run left to right in a different order from userinfo.
		static const int swatches[] = { 4, 3, 1, 5, 2, 0 };
		int				&color		= colors[ row - 3 ];
		for ( int i = 0; i < 6; ++i ) {
			if ( color == swatches[ i ] ) {
				color = swatches[ ( i + step + 6 ) % 6 ];
				break;
			}
		}
	}
}

bool saberMenu_t::Apply( ) {
	// UI_UpdateSaberCvars commits only a complete request. The server still
	// owns the spawn gate, class equipment and team color overrides.
	if ( !MenuHiltAllowed( primary ) ||
		 ( secondary &&
		   ( !MenuHiltAllowed( secondary ) || Category( ) != 4 || SaberPairStyleJK3MP( secondary, 0 ) == 7 ) ) ||
		 colors[ 0 ] < 0 || colors[ 0 ] >= 6 || colors[ 1 ] < 0 || colors[ 1 ] >= 6 ) {
		return false;
	}
	cvarSystem->SetCVarString( "saber1", Value( 1 ) );
	cvarSystem->SetCVarString( "saber2", Value( 2 ) );
	cvarSystem->SetCVarInteger( "color1", colors[ 0 ] );
	cvarSystem->SetCVarInteger( "color2", colors[ 1 ] );
	return true;
}
} // namespace jkx
