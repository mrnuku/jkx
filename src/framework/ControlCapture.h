// Copyright (C) 2026 JKX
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
	// Force taps enter Cmd_ForceBinding_f or Cmd_ForceTeamPower_f.
	// Selected Force and the three sustained powers need both key edges.
	{ "force_throw", "force_throw" },
	{ "force_pull", "force_pull" },
	{ "force_speed", "force_speed" },
	{ "force_heal", "force_heal" },
	{ "+force_grip", "_forceGrip" },
	{ "force_distract", "force_distract" },
	{ "+force_lightning", "_forceLightning" },
	{ "+useforce", "_force" },
	{ "forcenext", "forceNext" },
	{ "forceprev", "forcePrev" },
	{ "force_sight", "force_sight" },
	{ "force_seeing", "force_seeing" },
	{ "force_absorb", "force_absorb" },
	{ "force_protect", "force_protect" },
	{ "+force_drain", "_forceDrain" },
	{ "force_rage", "force_rage" },
	{ "force_healother", "force_healother" },
	{ "force_forcepowerother", "force_forcepowerother" },
	// Outcast's zoom toggles binoculars. Its arena field is HI_SHIELD.
	{ "zoom", "zoom" },
	{ "use_bacta", "use_bacta" },
	{ "use_seeker", "use_seeker" },
	{ "use_lightamp_goggles", "use_lightamp_goggles" },
	{ "use_sentry", "use_sentry" },
	{ "invuse", "invuse" },
	{ "use_field", "use_shield" },
	// Both campaigns use the native objective toggle and quick slot.
	// Keep Outcast's literal quik* spelling for menu lookup.
	{ "datapad", "_impulse19" },
	{ "uimenu ingamesavemenu", "uimenu ingamesavemenu" },
	{ "uimenu ingameloadmenu", "uimenu ingameloadmenu" },
	{ "save quik*", "savegame quick" },
	{ "load quik", "loadgame quick" },
	{ "save quick", "savegame quick" },
	{ "load quick", "loadgame quick" },
	{ "messagemode", "clientMessageMode" },
	{ "messagemode2", "clientMessageMode 1" },
	{ "+scores", "_showScores" },
	{ "engage_duel", "engage_duel" },
	{ "voicechat", "voicechat" },
	{ "automap_toggle", "toggle cg_drawRadar" },
	{ "taunt", "taunt" },
	{ "bow", "bow" },
	{ "meditate", "meditate" },
	{ "flourish", "flourish" },
	{ "gloat", "gloat" },
};
constexpr int ControlRows  = 10;
constexpr int ControlSlots = int( sizeof( controlCommands ) / sizeof( controlCommands[ 0 ] ) );

constexpr const char *ControlRetail( int row ) {
	return row >= 0 && row < ControlSlots ? controlCommands[ row ].retail : nullptr;
}

constexpr const char *ControlCommand( int row ) {
	return row >= 0 && row < ControlSlots ? controlCommands[ row ].native : nullptr;
}

// Raven's Controls_GetKeyAssignment stops after two matches. Backspace
// and replacement own that same pair, never unrelated profile binds.
struct controlPair_t {
	int keys[ 2 ] = { -1, -1 };
	int count	  = 0;

	constexpr void Add( int key ) {
		if ( count < 2 ) {
			keys[ count++ ] = key;
		}
	}

	constexpr bool Replace( int key ) const {
		return count == 2 && key != keys[ 0 ] && key != keys[ 1 ];
	}
};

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
