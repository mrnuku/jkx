// Copyright (C) 2026 JKX

static idCVar variety( "jkx_enemyVariety", "0", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE | CVAR_NOCHEAT,
					   "Reinforcement variety (0 original, 1 moderate, 2 high)", 0, 2 );
static idCVar equipment( "jkx_enemyEquipment", "0", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE | CVAR_NOCHEAT,
						 "Reinforcement gear (0 off, 1 moderate, 2 heavy)", 0, 2 );
static idCVar encounterSeed( "jkx_encounterSeed", "0", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE | CVAR_NOCHEAT,
							 "Campaign encounter seed (0 automatic)" );

struct encounterCandidate_t {
	encounterRole_t role;
	const char	   *profile;
	int				weight;
	bool			specialist;
};

// These are eligible roles, not an asset manifest. Only the current title's
// resolved declarations can supply models, weapon profiles and collision hulls.
static const encounterCandidate_t candidates[] = { { encounterRole_t::Infantry, "stormtrooper", 4, false },
												   { encounterRole_t::Infantry, "stormtrooper2", 4, false },
												   { encounterRole_t::Infantry, "stofficer", 1, true },
												   { encounterRole_t::Infantry, "stcommander", 1, true },
												   { encounterRole_t::Swamp, "swamptrooper", 4, false },
												   { encounterRole_t::Swamp, "swamptrooper2", 4, false },
												   { encounterRole_t::Saboteur, "saboteur", 4, false },
												   { encounterRole_t::Saboteur, "saboteurcommando", 4, false },
												   { encounterRole_t::Saboteur, "saboteurpistol", 1, true } };

static bool RifleAvailable( weapon_t weapon ) {
	const idDict *def = jkxWeaponFire::Definition( weapon );
	return def && *def->GetString( "model_world" ) && *def->GetString( "def_projectile" ) &&
		   gameLocal.FindEntityDefDict( def->GetString( "def_projectile" ), false );
}

static bool CompatibleProfile( const idDict &def, gameTitle_t title, const char *profile ) {
	const char *team  = def.GetString( "npc_team" );
	const char *enemy = def.GetString( "npc_enemy_team" );
	idVec3		mins, maxs;
	if ( idStr::Icmp( def.GetString( "spawnclass" ), "jkxStormtrooper" ) ||
		 idStr::Icmp( def.GetString( "npc_type" ), profile ) ||
		 EffectiveTitle( title, ParseGameTitle( def.GetString( "title" ) ) ) != title ||
		 def.GetInt( "team", "-1" ) != AITEAM_STROGG ||
		 ( idStr::Icmp( team, "enemy" ) && idStr::Icmp( team, "team_enemy" ) ) ||
		 ( idStr::Icmp( enemy, "player" ) && idStr::Icmp( enemy, "team_player" ) ) || def.GetBool( "boss" ) ||
		 def.GetBool( "subboss" ) || def.GetBool( "cinematic" ) || def.FindKey( "message" ) ||
		 def.FindKey( "def_security_key" ) || !*def.GetString( "model" ) || !def.GetVector( "mins", NULL, mins ) ||
		 !def.GetVector( "maxs", NULL, maxs ) || mins != idVec3( -16, -16, 0 ) || maxs.x != 16 || maxs.y != 16 ||
		 maxs.z <= 0 || maxs.z > 68 ) {
		return false;
	}
	const gameVariant_t variant	 = GameVariant( title, false );
	const weapon_t		selected = NPCWeaponForName( variant, def.GetString( "npc_weapon" ) );
	const weapon_t		weapon =
		NPCProfileWeapon( variant, selected ) ? selected : NPCWeaponsForTeam( variant, team, 0, profile ).equipped;
	return weapon == weapon_t::WP_BLASTER || weapon == weapon_t::WP_BLASTER_PISTOL ||
		   ( ( weapon == weapon_t::WP_REPEATER || weapon == weapon_t::WP_FLECHETTE ) && !def.GetBool( "alt_fire" ) &&
			 RifleAvailable( weapon ) );
}

static bool SpecialistNearby( const idVec3 &feet ) {
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent->health > 0 && ent->spawnArgs.GetBool( "reinforcement_specialist" ) &&
			 ( ent->GetPhysics( )->GetOrigin( ) - feet ).LengthSqr( ) <= 256 * 256 ) {
			return true;
		}
	}
	return false;
}

static void ChooseReinforcement( idEntity &source, const jkxNPC &actor, int slot, const idVec3 &feet, idDict &args ) {
	const gameTitle_t title	  = actor.GetGameTitle( );
	const bool		  academy = title == GAME_JK3;
	const char		 *kind	  = actor.spawnArgs.GetString( "npc_type" );
	const int		  gear	  = equipment.GetInteger( );
	const int		  mix	  = variety.GetInteger( );
	args.Set( "classname", actor.GetEntityDefName( ) );
	if ( !mix && !gear ) {
		return;
	}
	const char			 *prefix = academy ? "academy_" : "outcast_";
	const encounterRole_t role	 = EncounterRole( va( "%s%s", prefix, kind ), academy );
	const int			  index	 = source.spawnArgs.GetInt( "q3_source_entity" );
	const char			 *map	 = gameLocal.GetMapName( );
	unsigned			  seed	 = encounterSeed.GetInteger( );
	if ( !seed ) {
		idDict &world = gameLocal.world->spawnArgs;
		if ( !world.FindKey( "encounter_seed" ) ) {
			world.SetInt( "encounter_seed", Sys_Milliseconds( ) );
		}
		seed = world.GetInt( "encounter_seed" );
	}
	const bool					limited = SpecialistNearby( feet );
	const encounterCandidate_t *pool[ sizeof( candidates ) / sizeof( candidates[ 0 ] ) ];
	int							size  = 0;
	int							total = mix == 2 ? 4 : 16;
	if ( mix ) {
		for ( const encounterCandidate_t &entry : candidates ) {
			if ( entry.role != role || ( entry.specialist && limited ) || !idStr::Icmp( kind, entry.profile ) ) {
				continue;
			}
			const idDict *def = gameLocal.FindEntityDefDict( va( "%s%s", prefix, entry.profile ), false );
			if ( def && CompatibleProfile( *def, title, entry.profile ) ) {
				pool[ size++ ] = &entry;
				total += entry.weight;
			}
		}
	}
	int	 pick	 = EncounterDraw( seed, map, index, slot, 0 ) % total;
	bool special = false;
	for ( int i = 0; i < size; ++i ) {
		pick -= pool[ i ]->weight;
		if ( pick < 0 ) {
			args.Set( "classname", va( "%s%s", prefix, pool[ i ]->profile ) );
			special = pool[ i ]->specialist;
			break;
		}
	}
	// Snowtroopers keep their cold-weather rig. Swamp and saboteur profiles
	// already own distinctive weapons and fire modes.
	if ( gear && !special && !limited && ( role == encounterRole_t::Infantry || role == encounterRole_t::Snow ) ) {
		const int rifle = EncounterWeapon( gear, EncounterDraw( seed, map, index, slot, 1 ) % 100 );
		if ( rifle && RifleAvailable( rifle == 1 ? weapon_t::WP_REPEATER : weapon_t::WP_FLECHETTE ) ) {
			args.Set( "npc_weapon", rifle == 1 ? "wp_repeater" : "wp_flechette" );
			args.Set( "npc_weapons_list", args.GetString( "npc_weapon" ) );
			args.SetBool( "alt_fire", false );
			special = true;
		}
	}
	if ( special ) {
		args.SetBool( "reinforcement_specialist", true );
	}
	if ( gear ) {
		const idDict *def	  = gameLocal.FindEntityDefDict( args.GetString( "classname" ), false );
		const int	  current = def ? def->GetInt( "npc_shield" ) : 0;
		const int	  armor	  = EncounterArmor( gear, EncounterDraw( seed, map, index, slot, 2 ) % 100, current );
		if ( armor > current ) {
			args.SetInt( "npc_shield", armor );
		}
	}
}
