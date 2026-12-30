// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/NPCLoadout.h"
#include "../../../src/game/jkx/sp/ai/EncounterChoices.h"

namespace {
static_assert( jkx::EncounterArmor( 0, 0, 0 ) == 0 && jkx::EncounterArmor( 1, 34, 0 ) == 15 &&
			   jkx::EncounterArmor( 1, 35, 0 ) == 0 && jkx::EncounterArmor( 2, 30, 0 ) == 25 &&
			   jkx::EncounterArmor( 2, 29, 10 ) == 50 && jkx::EncounterArmor( 2, 0, 80 ) == 80 );
static_assert( jkx::EncounterWeapon( 0, 0 ) == 0 && jkx::EncounterWeapon( 1, 8 ) == 2 &&
			   jkx::EncounterWeapon( 2, 19 ) == 1 && jkx::EncounterWeapon( 2, 40 ) == 0 );
static_assert( jkx::EncounterDraw( 123, "jk2/pit", 12, 1, 0 ) == jkx::EncounterDraw( 123, "JK2\\Pit", 12, 1, 0 ) &&
			   jkx::EncounterDraw( 123, "jk2/pit", 12, 1, 1 ) != jkx::EncounterDraw( 123, "jk2/pit", 12, 1, 0 ) &&
			   jkx::EncounterDraw( 123, "jk2/pit", 12, 2, 0 ) != jkx::EncounterDraw( 123, "jk2/pit", 12, 1, 0 ) );
constexpr bool InitialNPCWeapons( ) {
	using V = jkx::gameVariant_t;
	using W = jkx::weapon_t;
	using jkx::NPCWeaponsForTeam;
	const jkx::npcLoadout_t gran	  = NPCWeaponsForTeam( V::JK2SP, "TEAM_ENEMY", 0, "gran2" );
	const jkx::npcLoadout_t arenaGran = NPCWeaponsForTeam( V::JK3MP, "NPCTEAM_ENEMY", 0, "gran2" );
	return gran.equipped == W::WP_THERMAL &&
		   gran.weapons == ( jkx::NPCWeaponBit( W::WP_MELEE ) | jkx::NPCWeaponBit( W::WP_THERMAL ) ) &&
		   arenaGran.weapons == jkx::NPCWeaponBit( W::WP_THERMAL ) &&
		   NPCWeaponsForTeam( V::JK3MP, "enemy", 0, "granboxer" ).weapons == 0 &&
		   NPCWeaponsForTeam( V::JK3SP, "enemy", 0, "granshooter" ).equipped == W::WP_BLASTER &&
		   NPCWeaponsForTeam( V::JK3SP, "enemy", 0, "RebornBoss" ).equipped == W::WP_SABER &&
		   NPCWeaponsForTeam( V::JK2SP, "enemy", 0, "RebornBoss" ).equipped == W::WP_BLASTER &&
		   NPCWeaponsForTeam( V::JK3MP, "enemy", 0, "RebornBoss" ).equipped == W::WP_BLASTER &&
		   NPCWeaponsForTeam( V::JK2SP, "player", 6, "luke" ).equipped == W::WP_REPEATER &&
		   NPCWeaponsForTeam( V::JK3SP, "player", 4, "luke" ).equipped == W::WP_BLASTER_PISTOL &&
		   NPCWeaponsForTeam( V::JK3MP, "player", 4, "luke" ).equipped == W::WP_BLASTER &&
		   NPCWeaponsForTeam( V::JK3SP, "player", 0, "elder2" ).weapons == 0 &&
		   NPCWeaponsForTeam( V::JK3MP, "player", 0, "elder2" ).equipped == W::WP_BLASTER &&
		   NPCWeaponsForTeam( V::JK3SP, "enemy", 0, "remote2" ).equipped == W::WP_BOT_LASER &&
		   NPCWeaponsForTeam( V::JK2SP, "enemy", 0, "remote2" ).equipped == W::WP_BLASTER &&
		   NPCWeaponsForTeam( V::JK3MP, "enemy", 0, "remote" ).weapons == 0 &&
		   NPCWeaponsForTeam( V::JK2MP, "enemy", 0, "rodian" ).weapons == 0 &&
		   NPCWeaponsForTeam( V::JK3SP, "neutral", 0, "rodian" ).weapons == 0 &&
		   !jkx::NPCProfileWeapon( V::JK2SP, W::WP_ROCKET_LAUNCHER ) &&
		   !jkx::NPCProfileWeapon( V::JK3SP, W::WP_NONE ) && jkx::NPCProfileWeapon( V::JK3MP, W::WP_STUN_BATON ) &&
		   jkx::NPCWeaponForName( V::JK3SP, "WP_BRYAR_PISTOL" ) == W::WP_BRYAR_PISTOL &&
		   jkx::NPCWeaponForName( V::JK3MP, "WP_BRYAR_PISTOL" ) == W::WP_BLASTER_PISTOL &&
		   jkx::NPCWeaponForName( V::JK3MP, "wp_bryar_old" ) == W::WP_BRYAR_PISTOL &&
		   jkx::NPCWeaponForName( V::JK3SP, "wp_tusken_staff" ) == W::WP_TUSKEN_STAFF;
}

static_assert( InitialNPCWeapons( ) );
}
