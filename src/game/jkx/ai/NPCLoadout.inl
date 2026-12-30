// Copyright (C) 2026 JKX
#include "NPCLoadout.h"

namespace jkx {
static void PrecacheNPCWeapons( const idDict &args, gameVariant_t variant ) {
	// Raven registers the whole team mask, including secondary weapons
	// that are not equipped on arrival. Also warm explicit profile grants.
	const char *kind  = args.GetString( "npc_type" );
	const char *team  = args.GetString( "npc_team" );
	const int	flags = args.GetInt( "spawnflags", args.GetString( "source_spawnflags", "0" ) );
	int			mask  = args.GetInt( "npc_weapons" );
	if ( *team && *kind ) {
		mask |= NPCWeaponsForTeam( variant, team, flags, kind ).weapons;
	}
	for ( int i = 1; i <= int( weapon_t::WP_BOT_LASER ); ++i ) {
		const weapon_t weapon = weapon_t( i );
		// The Tusken staff uses the actor's melee animation and attachment.
		if ( !( mask & NPCWeaponBit( weapon ) ) || weapon == weapon_t::WP_TUSKEN_STAFF ) {
			continue;
		}
		const idStr name = jkxWeaponFire::DefinitionName( weapon );
		if ( name.Length( ) ) {
			rvWeapon::CacheWeapon( name.c_str( ) );
		}
	}
}

static void InitNPCLoadout( jkxNPC &actor, gameVariant_t variant ) {
	idDict		  &args		= actor.spawnArgs;
	const char	  *kind		= args.GetString( "npc_type" );
	const char	  *team		= args.GetString( "npc_team" );
	const bool	   arena	= variant == gameVariant_t::JK3MP;
	const char	  *authored = args.GetString( "npc_weapon" );
	const weapon_t selected = NPCWeaponForName( variant, authored );
	const bool	   unarmed	= args.GetBool( "weapon_none" );
	// Authored Outcast actors always use the team loadout. Only generated
	// infantry may replace it with a single selected campaign rifle.
	const bool reinforcement =
		variant == gameVariant_t::JK2SP && args.GetBool( "reinforcement_extra" ) &&
		( selected == weapon_t::WP_BLASTER || selected == weapon_t::WP_REPEATER || selected == weapon_t::WP_FLECHETTE );
	const bool profile = !unarmed && ( reinforcement || NPCProfileWeapon( variant, selected ) );
	// A mounted weapon has its own equipment owner. Do not silently equip
	// the team blaster for a weapon outside the portable weapon table.
	const bool	 fallback = !unarmed && *kind && *team &&
							( variant == gameVariant_t::JK2SP || !*authored || !idStr::Icmp( authored, "wp_none" ) ||
							  !idStr::Icmp( authored, "null" ) );
	npcLoadout_t loadout( jkxWeaponFire::Equipped( actor ) );
	// Explicitly unequipped cinematic actors wait for SET_WEAPON. Otherwise
	// NPC_Begin honours the last weapon read from an Academy profile.
	if ( profile ) {
		loadout			 = npcLoadout_t( selected );
		const char *list = args.GetString( "npc_weapons_list" );
		if ( !reinforcement && *list ) {
			idLexer lexer( list, idStr::Length( list ), "npc_weapons_list", LEXFL_NOERRORS | LEXFL_NOWARNINGS );
			idToken token;
			while ( lexer.ReadToken( &token ) ) {
				loadout.weapons |= NPCWeaponBit( NPCWeaponForName( variant, token.c_str( ) ) );
			}
		}
	} else if ( fallback ) {
		const int flags = args.GetInt( "spawnflags", args.GetString( "source_spawnflags", "0" ) );
		loadout			= NPCWeaponsForTeam( variant, team, flags, kind );
	} else {
		// Native definitions without a source team/type retain their declared
		// equipment. Some mechanical actors only carry a class and no attack.
		const char *type = *kind ? kind : args.GetString( "npc_class" );
		if ( !arena && !args.FindKey( "weapon_attack" ) && !unarmed &&
			 NPCWeaponsForTeam( variant, "enemy", 0, type ).equipped == weapon_t::WP_BOT_LASER ) {
			loadout = npcLoadout_t( weapon_t::WP_BOT_LASER );
			args.Set( "weapon_attack", "bot_laser" );
		}
		loadout.weapons |= args.GetInt( "npc_weapons" );
	}
	if ( profile || fallback ) {
		args.SetBool( "saber_equipped", loadout.equipped == weapon_t::WP_SABER );
		args.SetBool( "weapon_none", loadout.equipped == weapon_t::WP_NONE );
		args.Set( "weapon_attack", jkxWeaponFire::AttackName( loadout.equipped ) );
		if ( variant == gameVariant_t::JK3SP ) {
			// RangedOrderJK3 and the Fett selector query these bits directly.
			args.SetBool( "owns_thermal", ( loadout.weapons & NPCWeaponBit( weapon_t::WP_THERMAL ) ) != 0 );
			args.SetBool( "owns_melee", ( loadout.weapons & NPCWeaponBit( weapon_t::WP_MELEE ) ) != 0 );
			args.SetBool( "owns_rocket_launcher",
						  ( loadout.weapons & NPCWeaponBit( weapon_t::WP_ROCKET_LAUNCHER ) ) != 0 );
		}
	}
	args.SetInt( "npc_weapons", loadout.weapons );
	for ( int i = 1; i <= int( weapon_t::WP_BOT_LASER ); ++i ) {
		const weapon_t weapon = weapon_t( i );
		if ( !( loadout.weapons & NPCWeaponBit( weapon ) ) || ( arena && weapon == weapon_t::WP_MELEE ) ) {
			continue;
		}
		const npcAmmo_t ammo = NPCAmmo( weapon );
		if ( ammo.key && !args.FindKey( ammo.key ) ) {
			// NPC_SetWeapons deliberately exceeds the normal pickup limit.
			// Only the campaign profile reader uses the actual reserve maximum.
			const int amount = profile && !arena ? jkxWeaponFire::AmmoMaximumSP( actor, ammo.key, ammo.maximum ) : 100;
			SetNPCAmmo( args, weapon, amount );
		}
	}
}
}
