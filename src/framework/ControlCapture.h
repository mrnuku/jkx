#pragma once

namespace jkx {
// Keep the movement page's authored order and cvars separate from the
// native commands accepted by idUsercmdGenLocal::CommandStringUsercmdData.
struct controlCommand_t {
	const char *retail;
	const char *native;
};

inline constexpr controlCommand_t movementControls[] = {
	{ "+forward", "_forward" }, { "+back", "_back" },		  { "+left", "_left" },			  { "+right", "_right" },
	{ "+speed", "_speed" },		{ "+moveleft", "_moveLeft" }, { "+moveright", "_moveRight" }, { "+strafe", "_strafe" },
	{ "+moveup", "_moveUp" },	{ "+movedown", "_moveDown" } };
constexpr int ControlRows = int( sizeof( movementControls ) / sizeof( movementControls[ 0 ] ) );

constexpr const char *ControlRetail( int row ) {
	return row >= 0 && row < ControlRows ? movementControls[ row ].retail : nullptr;
}

constexpr const char *ControlCommand( int row ) {
	return row >= 0 && row < ControlRows ? movementControls[ row ].native : nullptr;
}

enum class controlKey_t {
	CLICK,
	ENTER,
	ESC,
	BACKSPACE,
	DEL,
	CONSOLE,
	CHARACTER,
	OTHER
};
enum class controlAction_t {
	SKIP,
	CAPTURE,
	CANCEL,
	CLEAR,
	BIND
};

constexpr controlAction_t ControlBinding( bool capturing, controlKey_t key, bool inside = true, bool down = true ) {
	using action = controlAction_t;
	using input	 = controlKey_t;
	if ( !down ) {
		return action::SKIP;
	}
	if ( !capturing ) {
		return key == input::ENTER || ( key == input::CLICK && inside ) ? action::CAPTURE : action::SKIP;
	}
	// Once waiting, the next physical key belongs to the original item
	// even if the pointer has left it. Delete remains a bindable key.
	switch ( key ) {
		case input::CHARACTER:
		case input::CONSOLE:
			return action::SKIP;
		case input::ESC:
			return action::CANCEL;
		case input::BACKSPACE:
			return action::CLEAR;
		default:
			return action::BIND;
	}
}

} // namespace jkx
