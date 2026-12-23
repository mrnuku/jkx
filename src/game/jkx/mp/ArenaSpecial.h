#pragma once

#include "../GameVariant.h"

class idPlayer;

namespace jkx {
enum arenaSpecial_t {
	NORMAL_DM,
	HOLOCRON_DM,
	MASTER_DM
};

constexpr arenaSpecial_t SpecialRulesMP( gameVariant_t variant, bool deathmatch, bool managed, bool campaign,
										 int rules ) {
	if ( !deathmatch || managed || campaign ||
		 ( variant != gameVariant_t::JK2MP && variant != gameVariant_t::JK3MP ) ) {
		return NORMAL_DM;
	}
	return rules == HOLOCRON_DM ? HOLOCRON_DM : rules == MASTER_DM ? MASTER_DM : NORMAL_DM;
}

bool HolocronMP( );
bool JediMasterMP( );
idPlayer *FindMasterMP( int instance );
idPlayer *MasterCreditMP( idPlayer &dead, idPlayer &killer );
bool MasterProtectionMP( const idPlayer &victim, const idPlayer &attacker );

// Two ordinary players can still fight while the saber is unclaimed.
// With friendly fire on, their frags benefit the current Master.
constexpr bool MasterProtectsMP( bool self, bool friendlyFire, bool victimMaster, bool attackerMaster, bool claimed ) {
	return !self && !friendlyFire && !victimMaster && !attackerMaster && claimed;
}

constexpr int MasterFragMP( int victim, int killer, int master ) {
	return victim == master || killer == master ? killer : master;
}

constexpr int MasterBladeDamageMP( int damage, bool academy, bool master ) {
	return master && damage > ( academy ? 1 : 5 ) ? damage * 2 : damage;
}
}
