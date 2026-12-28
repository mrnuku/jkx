// Copyright (C) 2026 JKX
#pragma once

class idPlayer;

int BotObjectiveRoleMP( idPlayer &self );
int BotObjectiveFlagMP( const idPlayer &self );

namespace jkx {
// Saga and Siege use the same order numbers and waypoint bits.
constexpr int botObjectiveAttack = 1;
constexpr int botObjectiveDefend = 2;

constexpr int BotAttackFlagMP( int side ) {
	return side == 1 ? 0x00100000 : side == 2 ? 0x00080000 : 0;
}

constexpr int BotChooseObjectiveMP( bool attacking, int teammates, int defenders, int forced ) {
	if ( forced ) {
		return forced;
	}
	// On the defending team, spare bots can pursue side objectives.
	// The defender count already includes the bot making this decision.
	return attacking || ( teammates > 1 && defenders > teammates / 3 ) ? botObjectiveAttack : botObjectiveDefend;
}

constexpr bool BotDefendObjectiveMP( int role, bool objectiveFound ) {
	return role == botObjectiveDefend || ( role == botObjectiveAttack && !objectiveFound );
}

constexpr bool BotIssueObjectiveMP( int teammates, int commanded ) {
	// Both commanders stop only after crossing half the roster.
	return commanded <= teammates / 2;
}
}
