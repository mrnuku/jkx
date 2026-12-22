#include "Siege.h"
#include "SiegeLoadout.h"
#include "SiegeWeapons.h"
#include "ForceAllocation.h"

static idCVar siegeClassJK3( "siegeclass", "none", CVAR_GAME | CVAR_USERINFO,
							 "Requested Academy Siege class for the next spawn" );

namespace jkx {
struct siegeLoadout_t {
	const idDict *map = NULL;
	idStr		  key;
	int			  slot = 0;
	int			  side = 0;
};

static siegeLoadout_t SiegeLoadoutJK3MP( jkxMultiplayerPlayer &player ) {
	if ( !gameLocal.isServer || !SiegeJK3MP( ) ) {
		return { };
	}
	siegeLoadout_t loadout;
	loadout.side = player.team == TEAM_MARINE ? 1 : player.team == TEAM_STROGG ? 2 : 0;
	if ( !loadout.side || player.spectating ) {
		return { };
	}
	loadout.map			  = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	const int	  count	  = loadout.map->GetInt( va( "siege%d_classCount", loadout.side ) );
	const idDict *info	  = player.GetUserInfo( );
	const char	 *request = info ? info->GetString( "siegeclass" ) : "";
	// Never form a declaration key from client input. The authoritative team
	// can change between the request and a reinforcement spawn.
	int requested = 0;
	for ( int i = 1; i <= count && i <= 16; ++i ) {
		const char *name = loadout.map->GetString( va( "siege%d_class%d_name", loadout.side, i ) );
		if ( name[ 0 ] && !idStr::Icmp( request, name ) ) {
			requested = i;
			break;
		}
	}
	loadout.slot = SiegeClassSlot( count, requested, player.spectating );
	if ( !loadout.slot ) {
		return { };
	}
	loadout.key		  = va( "siege%d_class%d_", loadout.side, loadout.slot );
	const char *name  = loadout.map->GetString( loadout.key + "name" );
	const int	index = loadout.map->GetInt( loadout.key + "index", "-1" );
	if ( !name[ 0 ] || index < 0 ) {
		return { };
	}
	player.spawnArgs.Set( "siege_class", name );
	player.spawnArgs.SetInt( "siege_class_slot", loadout.slot );
	player.spawnArgs.SetInt( "siege_saber_stance", loadout.map->GetInt( loadout.key + "saberStance" ) );
	player.spawnArgs.SetInt( "siege_class_index", index );
	player.spawnArgs.SetInt( "siege_start_health", loadout.map->GetInt( loadout.key + "startHealth" ) );
	player.spawnArgs.SetInt( "siege_start_armor", loadout.map->GetInt( loadout.key + "startArmor" ) );
	player.spawnArgs.SetBool( "siege_heavy_melee", loadout.map->GetBool( loadout.key + "heavyMelee" ) );
	player.spawnArgs.SetBool( "siege_more_saber_damage", loadout.map->GetBool( loadout.key + "moreSaberDamage" ) );
	player.spawnArgs.SetBool( "siege_fast_regen", loadout.map->GetBool( loadout.key + "fastForceRegen" ) );
	const int maxHealth = loadout.map->GetInt( loadout.key + "maxHealth" );
	player.spawnArgs.SetInt( "maxhealth", maxHealth > 0 ? maxHealth : 100 );
	player.spawnArgs.SetInt( "maxarmor", loadout.map->GetInt( loadout.key + "maxArmor" ) );
	return loadout;
}

static bool HasClassPowersJK3MP( const jkxMultiplayerPlayer &player ) {
	if ( !SiegeJK3MP( ) || player.spectating || ( player.team != TEAM_MARINE && player.team != TEAM_STROGG ) ) {
		return false;
	}
	if ( gameLocal.isServer ) {
		return player.spawnArgs.GetInt( "siege_class_index", "-1" ) >= 0;
	}
	// The snapshot carries the ranks themselves. Active members of a
	// class-bearing team have neutral alignment, independent of the slot.
	const idDict *map = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	return map && map->GetInt( player.team == TEAM_MARINE ? "siege1_classCount" : "siege2_classCount" ) > 0;
}

static bool InitClassPowersJK3MP( const jkxMultiplayerPlayer &player, forceLoadout_t &powers ) {
	if ( !gameLocal.isServer || !HasClassPowersJK3MP( player ) ) {
		return false;
	}
	const int	  side	 = player.team == TEAM_MARINE ? 1 : 2;
	const int	  slot	 = player.spawnArgs.GetInt( "siege_class_slot" );
	const idDict *map	 = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	const char	 *levels = map->GetString( va( "siege%d_class%d_forcepowers", side, slot ) );
	if ( !ClassForceRanksJK3MP( levels, powers ) ) {
		gameLocal.Warning( "Missing or invalid Siege Force ranks for side %d class %d", side, slot );
	}
	return true;
}

static void BotPowersJK3MP( const jkxMultiplayerPlayer &player, forceLoadout_t &powers ) {
	if ( gameLocal.isServer && !SiegeJK3MP( ) ) {
		BotForceRanksJK3MP( botManager.SpawnSkillLevel( player.entityNumber, bot_skill.GetInteger( ) ), powers );
	}
}

static void GrantSiegeWeapons( idDict &args, const siegeLoadout_t &loadout ) {
	const siegeWeapons_t kit =
		SiegeWeapons( loadout.map->GetInt( loadout.key + "weapons" ), loadout.map->GetBool( loadout.key + "extraAmmo" ),
					  loadout.map->GetBool( loadout.key + "singleRocket" ) );
	if ( kit.unsupported ) {
		gameLocal.Warning( "Siege class %s has unsupported weapon bits 0x%x", args.GetString( "siege_class" ),
						   kit.unsupported );
	}
	args.SetInt( "weapon_bits", kit.mask );
	args.SetInt( "current_weapon", kit.slot );
	args.SetInt( "ammo_blaster", kit.blaster );
	args.SetInt( "ammo_powercell", kit.powercell );
	args.SetInt( "ammo_metal_bolts", kit.metalBolts );
	args.SetInt( "ammo_rocketlauncher", kit.rockets );
	args.SetInt( "ammo_thermal", kit.thermal );
	args.SetInt( "ammo_tripmine", kit.tripmine );
	args.SetInt( "ammo_detpack", kit.detpack );
	// The station also iterates the emplaced pool, even without a gun.
	args.SetInt( "ammo_emplaced", 0 );
	args.SetBool( "siege_double_ammo", kit.doubleAmmo );
}
} // namespace jkx

void jkxMultiplayerPlayer::ClearSiegeClass( ) {
	if ( !gameLocal.isServer || !spawnArgs.GetString( "siege_class" )[ 0 ] ) {
		return;
	}
	jkxEWeb::Reset( *this );
	LostEWeb( );
	hasDispenser			  = false;
	hasHealthDispenser		  = false;
	ApplyCloakJK3MP( false, false );
	predicted.cloak			  = jkx::cloak_t( );
	predicted.jetpack		  = jkx::jetpack_t( );
	predicted.medpacBig		  = false;
	hasAmmoDispenser		  = false;
	tossableItemDebounce	  = 0;
	medSupplyDebounce		  = 0;
	seeker					  = false;
	portableShield			  = false;
	predicted.medpac		  = false;
	predicted.binoculars	  = false;
	predicted.usingBinoculars = false;
	predicted.sentry		  = false;
	spawnArgs.SetBool( "binoculars_active", false );
	spawnArgs.Delete( "siege_class" );
	spawnArgs.Delete( "siege_double_ammo" );
	spawnArgs.Delete( "siege_heavy_melee" );
	spawnArgs.Delete( "siege_more_saber_damage" );
	spawnArgs.Delete( "siege_fast_regen" );
	spawnArgs.Delete( "siege_class_slot" );
	spawnArgs.Delete( "siege_saber_stance" );
	spawnArgs.SetInt( "siege_class_index", -1 );
	spawnArgs.Delete( "siege_start_health" );
	spawnArgs.Delete( "siege_start_armor" );
	const idDict *definition =
		gameLocal.FindEntityDefDict( jkx::MultiplayerPlayerDefinition( gameLocal.GameVariant( ) ), false );
	inventory.maxHealth = definition ? definition->GetInt( "maxhealth", "100" ) : 100;
	inventory.maxarmor	= definition ? definition->GetInt( "maxarmor", "100" ) : 100;
	spawnArgs.SetInt( "maxhealth", inventory.maxHealth );
	spawnArgs.SetInt( "maxarmor", inventory.maxarmor );
}
