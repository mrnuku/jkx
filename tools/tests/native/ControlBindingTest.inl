#include "../../../src/game/jkx/hud/ControlBinding.h"

namespace {
constexpr bool MovementBindings( ) {
	constexpr const char *names[] = { "_forward",  "_back",		 "_left",	"_right",  "_speed",
									  "_moveLeft", "_moveRight", "_strafe", "_moveUp", "_moveDown" };
	static_assert( jkx::ControlRows == 10 );
	for ( int i = 0; i < jkx::ControlRows; ++i ) {
		if ( jkx::ControlRow( jkx::ControlRetail( i ) ) != i ||
			 !jkx::MenuEqual( jkx::ControlCommand( i ), names[ i ] ) ) {
			return false;
		}
	}
	return jkx::ControlRow( "+moveLEFT" ) == 5 && jkx::ControlRow( "+attack" ) == 10 &&
		   jkx::ControlRow( nullptr ) == -1 && !jkx::ControlCommand( -1 ) && !jkx::ControlRetail( jkx::ControlSlots );
}

constexpr bool CombatBindings( ) {
	using namespace jkx;
	static_assert( ControlSlots == 36 );
	for ( int i = ControlRows; i < ControlSlots; ++i ) {
		if ( ControlRow( ControlRetail( i ) ) != i || ( !ControlCommand( i ) && i != 22 ) ) {
			return false;
		}
		if ( i >= 23 && !MenuEqual( ControlRetail( i ), ControlCommand( i ) ) ) {
			return false;
		}
	}
	return MenuEqual( ControlCommand( ControlRow( "+attack" ) ), "_attack" ) &&
		   MenuEqual( ControlCommand( ControlRow( "+altattack" ) ), "_zoom" ) &&
		   MenuEqual( ControlCommand( ControlRow( "+button2" ) ), "_useItem" ) &&
		   MenuEqual( ControlCommand( ControlRow( "+use" ) ), "_use" ) &&
		   MenuEqual( ControlCommand( ControlRow( "cg_thirdperson !" ) ), "toggle pm_thirdPerson" ) &&
		   ControlRow( "exitview" ) == 22 && !ControlCommand( 22 ) && ControlRow( "weapon 1" ) == 23 &&
		   ControlRow( "weapon 10" ) == 32 && ControlRow( "weapon 13" ) == 33 && ControlRow( "weapon 11" ) == -1 &&
		   ControlRow( "weapnext" ) == 34 && ControlRow( "weapprev" ) == 35;
}

static_assert( CombatBindings( ) );
static_assert( jkx::ControlTab( -1 ) == 0 && jkx::ControlTab( -6 ) == 1 && jkx::ControlTab( -7 ) == 2 );
static_assert( jkx::ControlTab( -2 ) < 0 && jkx::ControlTab( 0 ) < 0 );
static_assert( jkx::StepControl( 0, -1, jkx::ControlCount( 1, true, true ) ) == 10 );
static_assert( jkx::StepControl( 7, 1, jkx::ControlCount( 1, false, true ) ) == 0 );
static_assert( jkx::StepControl( 0, -1, jkx::ControlCount( 2, true, false ) ) == 12 );
static_assert( jkx::StepControl( 11, 1, jkx::ControlCount( 2, false, false ) ) == 0 );

constexpr bool CaptureMovementBinding( ) {
	using key	 = jkx::controlKey_t;
	using result = jkx::controlAction_t;
	using jkx::ControlBinding;
	return ControlBinding( false, key::CLICK, false ) == result::SKIP &&
		   ControlBinding( false, key::CLICK ) == result::CAPTURE &&
		   ControlBinding( false, key::ENTER, false ) == result::CAPTURE &&
		   ControlBinding( false, key::BACKSPACE ) == result::SKIP &&
		   ControlBinding( true, key::ENTER, true, false ) == result::SKIP &&
		   ControlBinding( true, key::CHARACTER ) == result::SKIP &&
		   ControlBinding( true, key::CONSOLE ) == result::SKIP && ControlBinding( true, key::ESC ) == result::CANCEL &&
		   ControlBinding( true, key::BACKSPACE ) == result::CLEAR &&
		   ControlBinding( true, key::DEL ) == result::BIND &&
		   ControlBinding( true, key::CLICK, false ) == result::BIND &&
		   ControlBinding( true, key::ENTER ) == result::BIND && ControlBinding( true, key::OTHER ) == result::BIND;
}

static_assert( MovementBindings( ) && CaptureMovementBinding( ) );
static_assert( jkx::StepControl( -1, 1 ) == 0 && jkx::StepControl( -1, -1 ) == 9 );
static_assert( jkx::StepControl( 9, 1 ) == 0 && jkx::StepControl( 0, -1 ) == 9 && jkx::StepControl( 5, 0 ) == 5 );
static_assert( jkx::ControlInactive( false, true, false ) && !jkx::ControlInactive( true, true, false ) );
static_assert( !jkx::ControlInactive( false, true, true ) && !jkx::ControlInactive( false, false, false ) );
} // namespace
