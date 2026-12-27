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
	return jkx::ControlRow( "+moveLEFT" ) == 5 && jkx::ControlRow( "+attack" ) == -1 &&
		   jkx::ControlRow( nullptr ) == -1 && !jkx::ControlCommand( -1 ) && !jkx::ControlRetail( 10 );
}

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
