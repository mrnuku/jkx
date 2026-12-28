// Copyright (C) 2026 JKX
#pragma once

#include "AlertSenses.h"

namespace jkx {

enum class dangerReaction_t {
	Ignore,
	Duck,
	SHORT_FLEE,
	LONG_FLEE
};

constexpr bool HostileDanger( alertLevel_t level, bool client, bool self, bool sameTeam ) {
	return level >= alertLevel_t::DANGER && ( !client || ( !self && !sameTeam ) );
}

constexpr dangerReaction_t DangerResponse( gameVariant_t variant, alertLevel_t level, bool dontFlee, bool ranged,
										   int roll ) {
	if ( dontFlee || level < alertLevel_t::DANGER || variant == gameVariant_t::JK2MP ||
		 variant == gameVariant_t::NONE ) {
		return dangerReaction_t::Ignore;
	}
	if ( variant != gameVariant_t::JK3SP || level == alertLevel_t::DANGER_GREAT || !ranged ) {
		return dangerReaction_t::LONG_FLEE;
	}
	// Raven's "25%" comment disagrees with the inclusive Q_irand( 0, 10 ).
	return roll == 0 ? dangerReaction_t::SHORT_FLEE : dangerReaction_t::Duck;
}

constexpr bool SeekHiddenCover( alertLevel_t level, bool unarmed, int squadSize, int health ) {
	return level > alertLevel_t::DANGER || unarmed || ( squadSize <= 1 && health <= 10 );
}

constexpr bool PatrolDangerCheck( gameVariant_t variant, bool investigating ) {
	return variant == gameVariant_t::JK3SP ||
		   ( investigating && ( variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3MP ) );
}

constexpr int InvestigationCount( int count, bool searching ) {
	return count >= ( searching ? 2 : 3 ) ? 4 : count + ( searching ? 2 : 1 );
}

constexpr int InvestigationQuarter( int elapsed, int duration ) {
	const float progress = float( elapsed ) / float( duration );
	return progress < 0.25f ? 0 : ( progress < 0.5f ? 1 : ( progress < 0.75f ? 2 : 3 ) );
}

constexpr int InvestigationYaw( int quarter ) {
	return quarter == 2 ? 45 : ( quarter == 3 ? -45 : 0 );
}

} // namespace jkx
