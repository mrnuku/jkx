#pragma once

namespace jkx {
// The first ten slots retain the movement page's original row IDs.
// Other pages select slots by cvar, since their order varies by title.
struct controlCommand_t {
	const char *retail;
	const char *native;
};

inline constexpr controlCommand_t controlCommands[] = {
	{ "+forward", "_forward" },
	{ "+back", "_back" },
	{ "+left", "_left" },
	{ "+right", "_right" },
	{ "+speed", "_speed" },
	{ "+moveleft", "_moveLeft" },
	{ "+moveright", "_moveRight" },
	{ "+strafe", "_strafe" },
	{ "+moveup", "_moveUp" },
	{ "+movedown", "_moveDown" },
	// Both _zoom and _altattack feed UB_ZOOM. Use the native default binding.
	{ "+attack", "_attack" },
	{ "+altattack", "_zoom" },
	{ "saberAttackCycle", "saberAttackCycle" },
	{ "+use", "_use" },
	{ "+button2", "_useItem" },
	{ "invnext", "invnext" },
	{ "invprev", "invprev" },
	{ "+lookup", "_lookUp" },
	{ "+lookdown", "_lookDown" },
	{ "+mlook", "_mlook" },
	{ "centerview", "centerview" },
	{ "cg_thirdperson !", "toggle pm_thirdPerson" },
	{ "exitview", nullptr }, // Outcast's exit-view command has no native binding.
	// SelectRetailWeapon translates the authored number for this player.
	// A fixed impulse would bypass saber toggling and grouped explosives.
	{ "weapon 1", "weapon 1" },
	{ "weapon 2", "weapon 2" },
	{ "weapon 3", "weapon 3" },
	{ "weapon 4", "weapon 4" },
	{ "weapon 5", "weapon 5" },
	{ "weapon 6", "weapon 6" },
	{ "weapon 7", "weapon 7" },
	{ "weapon 8", "weapon 8" },
	{ "weapon 9", "weapon 9" },
	{ "weapon 10", "weapon 10" },
	{ "weapon 13", "weapon 13" },
	{ "weapnext", "weapnext" },
	{ "weapprev", "weapprev" },
};
constexpr int ControlRows  = 10;
constexpr int ControlSlots = int( sizeof( controlCommands ) / sizeof( controlCommands[ 0 ] ) );

constexpr const char *ControlRetail( int row ) {
	return row >= 0 && row < ControlSlots ? controlCommands[ row ].retail : nullptr;
}

constexpr const char *ControlCommand( int row ) {
	return row >= 0 && row < ControlSlots ? controlCommands[ row ].native : nullptr;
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
