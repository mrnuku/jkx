#include "Siege.h"
#include "SiegeLoadout.h"
#include "SnapshotOwner.h"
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

static bool InstallSiegeClassJK3MP( jkxMultiplayerPlayer &player, siegeLoadout_t &loadout ) {
	loadout.key		  = va( "siege%d_class%d_", loadout.side, loadout.slot );
	const char *name  = loadout.map->GetString( loadout.key + "name" );
	const int	index = loadout.map->GetInt( loadout.key + "index", "-1" );
	if ( !name[ 0 ] || index < 0 ) {
		return false;
	}
	player.spawnArgs.Set( "siege_class", name );
	player.spawnArgs.SetInt( "siege_class_side", loadout.side );
	player.spawnArgs.SetInt( "siege_class_slot", loadout.slot );
	player.spawnArgs.SetInt( "siege_saber_stance", loadout.map->GetInt( loadout.key + "saberStance" ) );
	player.spawnArgs.SetInt( "siege_class_index", index );
	player.spawnArgs.SetInt( "siege_start_health", loadout.map->GetInt( loadout.key + "startHealth" ) );
	player.spawnArgs.SetInt( "siege_start_armor", loadout.map->GetInt( loadout.key + "startArmor" ) );
	player.spawnArgs.SetBool( "siege_heavy_melee", loadout.map->GetBool( loadout.key + "heavyMelee" ) );
	player.spawnArgs.SetBool( "siege_more_saber_damage", loadout.map->GetBool( loadout.key + "moreSaberDamage" ) );
	player.spawnArgs.SetBool( "siege_fast_regen", loadout.map->GetBool( loadout.key + "fastForceRegen" ) );
	player.spawnArgs.SetBool( "siege_stat_viewer", loadout.map->GetBool( loadout.key + "statViewer" ) );
	const int maxHealth = loadout.map->GetInt( loadout.key + "maxHealth" );
	player.spawnArgs.SetInt( "maxhealth", maxHealth > 0 ? maxHealth : 100 );
	player.spawnArgs.SetInt( "maxarmor", loadout.map->GetInt( loadout.key + "maxArmor" ) );
	return true;
}

static void ClearSiegeIdentityJK3MP( jkxMultiplayerPlayer &player ) {
	player.spawnArgs.Delete( "siege_class" );
	player.spawnArgs.Delete( "siege_double_ammo" );
	player.spawnArgs.Delete( "siege_heavy_melee" );
	player.spawnArgs.Delete( "siege_more_saber_damage" );
	player.spawnArgs.Delete( "siege_fast_regen" );
	player.spawnArgs.Delete( "siege_stat_viewer" );
	player.spawnArgs.Delete( "siege_class_side" );
	player.spawnArgs.Delete( "siege_class_slot" );
	player.spawnArgs.Delete( "siege_saber_stance" );
	player.spawnArgs.SetInt( "siege_class_index", -1 );
	player.spawnArgs.Delete( "siege_start_health" );
	player.spawnArgs.Delete( "siege_start_armor" );
	const idDict *definition =
		gameLocal.FindEntityDefDict( jkx::MultiplayerPlayerDefinition( gameLocal.GameVariant( ) ), false );
	player.inventory.maxHealth = definition ? definition->GetInt( "maxhealth", "100" ) : 100;
	player.inventory.maxarmor  = definition ? definition->GetInt( "maxarmor", "100" ) : 100;
	player.spawnArgs.SetInt( "maxhealth", player.inventory.maxHealth );
	player.spawnArgs.SetInt( "maxarmor", player.inventory.maxarmor );
}

static int ActiveSiegeOwnerJK3MP( const jkxMultiplayerPlayer &player ) {
	if ( player.spectating || player.spawnArgs.GetInt( "siege_class_index", "-1" ) < 0 ) {
		return 0;
	}
	return SiegeOwnerJK3MP( player.spawnArgs.GetInt( "siege_class_side" ),
							player.spawnArgs.GetInt( "siege_class_slot" ) );
}

// ClientSpawn preserves the approved class across its player reset. Restore
// that identity before replay without granting its starting kit a second time.
static void RestoreSiegeOwnerJK3MP( jkxMultiplayerPlayer &player, int owner, bool doubled, int alignment ) {
	siegeOwnerJK3MP_t selected = SiegeClassJK3MP( owner );
	if ( player.spectating ) {
		selected = { };
	}
	const bool previous = player.spawnArgs.GetInt( "siege_class_index", "-1" ) >= 0;
	if ( selected.slot && ActiveSiegeOwnerJK3MP( player ) != owner ) {
		siegeLoadout_t loadout;
		loadout.map		= MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
		loadout.side	= selected.side;
		loadout.slot	= selected.slot;
		const int count = loadout.map ? loadout.map->GetInt( va( "siege%d_classCount", loadout.side ) ) : 0;
		if ( count > 16 || loadout.slot > count || !InstallSiegeClassJK3MP( player, loadout ) ) {
			selected = { };
		}
	}
	if ( selected.slot ) {
		player.inventory.maxHealth = player.spawnArgs.GetInt( "maxhealth", "100" );
		player.inventory.maxarmor  = player.spawnArgs.GetInt( "maxarmor" );
	} else if ( previous ) {
		ClearSiegeIdentityJK3MP( player );
	}
	player.spawnArgs.SetBool( "siege_double_ammo", selected.slot && doubled );
	player.spawnArgs.SetInt( "force_side", selected.slot ? 0 : alignment );
}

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
	if ( !InstallSiegeClassJK3MP( player, loadout ) ) {
		return { };
	}
	return loadout;
}

static bool InitClassPowersJK3MP( const jkxMultiplayerPlayer &player, forceLoadout_t &powers ) {
	if ( !gameLocal.isServer || !SiegeJK3MP( ) || !ActiveSiegeOwnerJK3MP( player ) ) {
		return false;
	}
	const int	  side	 = player.spawnArgs.GetInt( "siege_class_side" );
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
	ResetSiegeStatsJK3MP( );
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
	jkx::ClearSiegeIdentityJK3MP( *this );
}
