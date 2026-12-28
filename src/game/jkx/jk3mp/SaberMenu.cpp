// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "SaberMenu.h"
#include "Profile.h"
#include "../jk3/Creation.h"
#include "../jk3/weapon/HiltLabel.h"
#include "../mp/PlayerSetup.h"
#include "../jk3/weapon/SaberPreview.h"
#include "SaberHilts.h"
#include "../mp/SaberLoadout.h"
#include "../weapon/SaberMoveController.h"
#include "../jk3/weapon/SaberEquipment.h"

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
	*this = saberMenu_t( );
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
	first[ 0 ]	= List( 1 ).Reveal( );
	first[ 1 ]	= List( 2 ).Reveal( );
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

saberListMP_t saberMenu_t::List( int row ) const {
	if ( row != 1 && row != 2 ) {
		return SaberHiltListMP( false, 0, 0 );
	}
	const bool	  dual	  = Category( ) == 4;
	const int	  current = row == 1 ? primary : secondary;
	saberListMP_t list	  = SaberHiltListMP( dual, row - 1, first[ row - 1 ] );
	if ( !current ) {
		return list;
	}
	// UI_FeederCount groups the legal MP hilts by handedness, retaining
	// their source order (including Kyle before the numbered single hilts).
	for ( int i = 1; i < hiltCount; i++ ) {
		if ( !( available & ( 1 << i ) ) || ( SaberPairStyleJK3MP( i, 0 ) == 7 ) != ( Category( ) == 5 ) ) {
			continue;
		}
		if ( i == current ) {
			list.selected = list.count;
		}
		list.count++;
	}
	return list;
}

void saberMenu_t::Scroll( int row, int delta ) {
	if ( row == 1 || row == 2 ) {
		const saberListMP_t list = List( row );
		first[ row - 1 ]		 = list.Clamp( list.first + delta );
	}
}

bool saberMenu_t::NavigateHilt( int row, saberListKey_t key ) {
	if ( row != 1 && ( row != 2 || Category( ) != 4 ) ) {
		return false;
	}
	// Raven uses the focused list. OpenJK also checks cursor containment
	// and takes the hovered feeder row as its starting position.
	int cursor = -1;
	if ( pointer && Hit( cursor ) != row ) {
		return false;
	}
	saberListMP_t list = List( row );
	if ( !list.Navigate( key, cursor ) ) {
		return false;
	}
	if ( key != saberListKey_t::Home && key != saberListKey_t::End && !Select( row, list.selected ) ) {
		return false;
	}
	first[ row - 1 ] = list.first;
	return true;
}

void saberMenu_t::Move( int dx, int dy ) {
	pointer = true;
	mouseX	= jkx::MenuCursor( mouseX, dx, 640 );
	mouseY	= jkx::MenuCursor( mouseY, dy, 480 );
	if ( dragging && dy ) {
		first[ dragging - 1 ] = List( dragging ).Drag( mouseY );
	}
}

int saberMenu_t::Hit( int &index ) const {
	index = SaberTypeHitMP( mouseX, mouseY );
	if ( index >= 0 ) {
		return 0;
	}
	for ( int hand = 0; hand < ( Category( ) == 4 ? 2 : 1 ); ++hand ) {
		index = SaberColorHitMP( hand, mouseX, mouseY );
		if ( index >= 0 ) {
			return 3 + hand;
		}
		const saberListMP_t list = List( hand + 1 );
		if ( MenuRect( mouseX, mouseY, list.left, list.top, list.width, list.height ) ) {
			index = mouseX < list.scrollbarX ? list.Index( mouseY ) : -1;
			return 1 + hand;
		}
	}
	return SaberApplyHitMP( mouseX, mouseY ) ? 5 : -1;
}

bool saberMenu_t::Select( int row, int index, bool popup ) {
	if ( index < 0 || ( !secondary && ( row == 2 || row == 4 ) ) ) {
		return false;
	}
	if ( row == 0 && index < 3 ) {
		// Even reselecting the same type runs the menu's hilt reset script.
		// Full-screen saber.menu starts at the last painted hilt position.
		// Only ingame_saber adds its popup origin and border.
		motion.Select( popup, index );
		primary	   = index == 2 ? 11 : 2;
		secondary  = index == 1 ? 2 : 0;
		first[ 0 ] = 0;
		first[ 1 ] = 0;
		return true;
	}
	if ( row == 1 || row == 2 ) {
		const saberListMP_t list = List( row );
		if ( list.selected < 0 || index >= list.count ) {
			return false;
		}
		const int hilt = HiltIndex( row, index - list.selected, false );
		if ( !hilt ) {
			return false;
		}
		( row == 1 ? primary : secondary ) = hilt;
		return true;
	}
	if ( ( row == 3 || row == 4 ) && index < 6 ) {
		colors[ row - 3 ] = SaberSwatchMP( index );
		return true;
	}
	return false;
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
		Select( row, ( type + step + 3 ) % 3 );
	} else if ( row == 1 || row == 2 ) {
		const int next = HiltIndex( row, step, true );
		if ( next ) {
			if ( row == 1 ) {
				primary = next;
			} else {
				secondary = next;
			}
			first[ row - 1 ] = List( row ).Reveal( );
		}
	} else if ( row == 3 || row == 4 ) {
		// The color buttons run left to right in a different order from userinfo.
		for ( int i = 0; i < 6; ++i ) {
			if ( colors[ row - 3 ] == SaberSwatchMP( i ) ) {
				Select( row, ( i + step + 6 ) % 6 );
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

#include "Profile.inl"
