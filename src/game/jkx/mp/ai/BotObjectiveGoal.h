// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
enum class botObjectiveAction_t {
	none,
	shoot,
	touch
};

constexpr bool BotChaseObjectiveWeaponMP( int weapon, int age, bool weighted ) {
	return weapon == 0 && age >= 1000 && age < 15000 && weighted;
}

constexpr bool BotObjectivePointMP( int flags, int requested, bool usable ) {
	return ( flags & requested ) != 0 && usable;
}

// The melee veto comes after selecting the interaction. A vetoed shot
// doesn't become a touch, even when the waypoint is within 128 units.
constexpr botObjectiveAction_t BotObjectiveActionMP( float distance, bool damageable, bool visible, bool melee ) {
	if ( damageable && distance < 1024 && visible ) {
		return melee ? botObjectiveAction_t::none : botObjectiveAction_t::shoot;
	}
	return distance < 128 ? botObjectiveAction_t::touch : botObjectiveAction_t::none;
}

constexpr int BotObjectiveDeadlineMP( int deadline, int now, bool reacting ) {
	return reacting && deadline > now + 100 ? now + 100 : deadline;
}
}
