// Copyright (C) 2026 JKX
// Compare retail identity and executable links, independently of the compiled world.
static bool LogicPrefix( const char *s, const char *prefix ) {
	while ( *prefix ) {
		if ( tolower( ( unsigned char )*s++ ) != tolower( ( unsigned char )*prefix++ ) )
			return false;
	}
	return true;
}

static bool LogicEqual( const char *a, const char *b ) {
	return LogicPrefix( a, b ) && !a[ strlen( b ) ];
}

#include "MapLogicInput.inl"

// Skip comments and keep string tokens distinct from code. Borrow storage
// from a single buffer. Punctuation never belongs to an identifier.
struct logicToken_t {
	const char *text;
	bool		quoted;
};

static bool LogicTokens( char *input, idList<logicToken_t> &tokens, idList<char> &storage ) {
	tokens.SetGranularity( 4096 );
	storage.SetNum( 2 * int( strlen( input ) ) + 1 );
	char *out = storage.Ptr( );
	for ( char *p = input; *p; ) {
		if ( isspace( ( unsigned char )*p ) ) {
			++p;
			continue;
		}
		if ( !strncmp( p, "//", 2 ) ) {
			p += strcspn( p, "\n" );
			continue;
		}
		if ( !strncmp( p, "/*", 2 ) ) {
			p = strstr( p + 2, "*/" );
			if ( !p )
				return false;
			p += 2;
			continue;
		}
		if ( tokens.Num( ) >= 4000000 )
			return false;
		if ( *p == '"' ) {
			++p;
			tokens.Append( logicToken_t{ out, true } );
			while ( *p && *p != '"' ) {
				if ( *p == '\\' && ( p[ 1 ] == '"' || p[ 1 ] == '\\' ) )
					++p;
				*out++ = *p++;
			}
			if ( !*p )
				return false;
			++p;
			*out++ = 0;
		} else if ( strchr( "(){}.,;=", *p ) ) {
			const char				*symbols = "(){}.,;=";
			static const char *const names[] = { "(", ")", "{", "}", ".", ",", ";", "=" };
			tokens.Append( { names[ strchr( symbols, *p++ ) - symbols ], false } );
		} else {
			// A gap is needed to terminate a token before punctuation.
			char *start = p;
			while ( *p && !isspace( ( unsigned char )*p ) && !strchr( "\"(){}.,;=", *p ) )
				++p;
			if ( start == p )
				return false;
			tokens.Append( { out, false } );
			while ( start < p )
				*out++ = *start++;
			*out++ = 0;
		}
	}
	return true;
}

static bool HasLogicName( const idList<const char *> &names, const char *name ) {
	for ( int i = 0; i < names.Num( ); ++i )
		if ( LogicEqual( names[ i ], name ) )
			return true;
	return false;
}

struct logicCall_t {
	const char *field, *name, *offset;
};

static bool RebindField( const char *method, const char *key );

struct logicIndex_t {
	idList<const char *> functions, classes, programs;
	idList<logicCall_t>	 calls;
	idList<char>		 scriptText, declText;

	bool Read( char *script, char *decl, char *library ) {
		idList<logicToken_t> tokens;
		if ( !LogicTokens( decl, tokens, declText ) )
			return false;
		for ( int i = 0; i + 1 < tokens.Num( ); ++i )
			if ( !tokens[ i ].quoted && LogicEqual( tokens[ i ].text, "entityDef" ) )
				classes.Append( tokens[ i + 1 ].text );
		tokens.Clear( );
		if ( !LogicTokens( script, tokens, scriptText ) )
			return false;
		for ( int i = 0; i < tokens.Num( ); ++i ) {
			if ( tokens[ i ].quoted )
				continue;
			const char *word = tokens[ i ].text;
			if ( !strcmp( word, "void" ) && i + 6 < tokens.Num( ) && !strcmp( tokens[ i + 2 ].text, "(" ) &&
				 !strcmp( tokens[ i + 3 ].text, "entity" ) && !strcmp( tokens[ i + 5 ].text, ")" ) &&
				 !strcmp( tokens[ i + 6 ].text, "{" ) )
				functions.Append( tokens[ i + 1 ].text );
			if ( i + 3 >= tokens.Num( ) || strcmp( tokens[ i + 1 ].text, "(" ) )
				continue;
			bool affect = LogicEqual( word, "jkxRouteAffect" ), use = LogicEqual( word, "useNamedTarget" );
			if ( affect || use ) {
				const char *where = i + 4 < tokens.Num( ) && tokens[ i + 4 ].quoted ? tokens[ i + 4 ].text : "";
				calls.Append( logicCall_t{ affect ? "affect" : "use",
										   tokens[ i + 2 ].quoted ? tokens[ i + 2 ].text : "", where } );
			} else if ( i + 4 < tokens.Num( ) && tokens[ i + 2 ].quoted && RebindField( word, tokens[ i + 2 ].text ) ) {
				const char *name = tokens[ i + 4 ].quoted ? tokens[ i + 4 ].text : nullptr;
				calls.Append(
					logicCall_t{ name && !*name ? "clear" : "rebind", name ? name : "", tokens[ i + 2 ].text } );
			}
		}
		while ( *library ) {
			char *next = library + strcspn( library, "\r\n" );
			if ( *next )
				*next++ = 0;
			if ( *library )
				programs.Append( library );
			library = next;
		}
		return true;
	}

	bool Linked( const char *name ) const {
		return *name && HasLogicName( functions, LogicPrefix( name, "jk3::" ) ? name + 5 : name );
	}

	bool Available( const char *title, const char *name ) const {
		if ( LogicPrefix( name, "scripts/" ) || LogicPrefix( name, "scripts\\" ) )
			name += 8;
		size_t len = strlen( name );
		if ( len >= 4 && LogicEqual( name + len - 4, ".ibi" ) )
			len -= 4;
		char path[ 1024 ];
		int	 n = snprintf( path, sizeof( path ), "scripts/%s/%.*s.script", title, int( len ), name );
		if ( n < 0 || size_t( n ) >= sizeof( path ) )
			return false;
		for ( char *p = path; *p; ++p )
			if ( *p == '\\' )
				*p = '/';
		return HasLogicName( programs, path );
	}
};

struct logicSlot_t {
	const char *source, *key, *alternate, *vehicle;
};

static const logicSlot_t logicSlots[] = { { "spawnscript", "spawn_function", "script_init", "vehicle_spawn_function" },
										  { "usescript", "actor_use_function", "function", "mover_use_function" },
										  { "awakescript", "awakescript" },
										  { "angerscript", "anger_function" },
										  { "attackscript", "attack_function" },
										  { "victoryscript", "victory_function" },
										  { "lostenemyscript", "lostenemyscript" },
										  { "painscript", "actor_pain_function", "pain_function" },
										  { "fleescript", "fleescript" },
										  { "deathscript", "death_function", "vehicle_death_function" },
										  { "delayscript", "delayed_function" },
										  { "blockedscript", "blocked_function" },
										  { "ffirescript", "ffire_function" },
										  { "ffdeathscript", "ffdeath_function" },
										  { "mindtrickscript", "mindtrick_function" } };

static bool ScriptValue( const char *value ) {
	return *value && !LogicEqual( value, "none" ) && !LogicEqual( value, "null" ) && !LogicEqual( value, "default" );
}

// Q3Icarus emits direct setKey calls for fixed actor callbacks, and
// jkxSetScriptField for USE, DELAYED and receiver-dependent GET copies.
// The same event also serves unrelated SETs, including SET_COUNT.
static bool RebindField( const char *method, const char *key ) {
	if ( LogicEqual( method, "jkxSetScriptField" ) ) {
		if ( LogicEqual( key, "SET_DELAYEDSCRIPT" ) )
			return true;
		if ( !LogicPrefix( key, "SET_" ) || LogicEqual( key, "SET_DELAYSCRIPT" ) )
			return false;
		for ( const logicSlot_t &slot : logicSlots )
			if ( LogicEqual( key + 4, slot.source ) )
				return true;
	} else if ( LogicEqual( method, "setKey" ) ) {
		for ( const logicSlot_t &slot : logicSlots )
			if ( LogicEqual( key, slot.key ) )
				return true;
	}
	return false;
}

static bool SpawnerClass( const logicEntity_t &entity ) {
	const char *cls = entity.Get( "classname" );
	return LogicEqual( cls, "combat_actor_spawner" ) || LogicEqual( cls, "cinematic_actor_spawner" );
}

static bool HasField( const logicEntity_t &entity, const char *key ) {
	for ( int i = 0; i < entity.pairs.Num( ); ++i )
		if ( LogicEqual( entity.pairs[ i ].key, key ) )
			return true;
	return false;
}

class logicAudit_t {
	const char					*title, *map;
	FILE						*report;
	const logicIndex_t			&index;
	const idList<logicEntity_t> &out;
	idList<int>					 first, next;

	void Column( const char *value ) const {
		for ( ; *value; ++value )
			fputc( ( unsigned char )*value < 32 ? ' ' : *value, report );
		fputc( '\t', report );
	}

	void Row( const logicEntity_t &source, const char *field, const char *expected, const char *owner,
			  const char *binding, const char *status, const char *reason ) const {
		Column( title );
		Column( map );
		fprintf( report, "%d\t", source.id );
		Column( source.Get( "classname" ) );
		Column( source.Get( "spawnflags" ) );
		Column( field );
		Column( expected );
		Column( owner );
		Column( binding );
		Column( status );
		Column( LogicEqual( status, "missing" )												? "error"
				: LogicEqual( status, "unresolved" ) || LogicEqual( status, "unsupported" ) ? "review"
																							: "info" );
		fprintf( report, "%s\n", reason );
	}

	const char *Get( int id, const char *field ) const {
		for ( int i = first[ id ]; i >= 0; i = next[ i ] ) {
			const char *s = out[ i ].Get( field );
			if ( *s )
				return s;
		}
		return "";
	}

	static bool SpawnCount( const char *value, int &count ) {
		if ( !*value ) {
			count = 1;
			return true;
		}
		char *end;
		errno			  = 0;
		const long parsed = strtol( value, &end, 10 );
		if ( errno || value == end || *end || parsed < -1 || parsed > INT_MAX )
			return false;
		count = int( parsed );
		return true;
	}

	void Spawners( const logicEntity_t &source ) const {
		const char *gate  = source.Get( "targetname" );
		const char *alias = source.Get( "NPC_targetname" );
		bool		seen  = false;
		for ( int i = first[ source.id ]; i >= 0; i = next[ i ] ) {
			// A source ID may own several exports. Never borrow an alias or
			// trigger name from a helper entity to complete this spawner.
			const logicEntity_t &spawner = out[ i ];
			const char			*cls	 = spawner.Get( "classname" );
			if ( !SpawnerClass( spawner ) )
				continue;
			const char *owner = spawner.Get( "name" );
			if ( seen )
				Row( source, "spawner", "1", owner, cls, "unresolved", "multiple spawners for one source ID" );
			seen = true;
			if ( !*spawner.Get( "def_spawn_actor" ) )
				Row( source, "def_spawn_actor", source.Get( "NPC_type" ), owner, "", "missing", "no actor definition" );
			const char *target = spawner.Get( "source_targetname" );
			if ( !LogicEqual( gate, target ) )
				Row( source, "source_targetname", gate, owner, target, "missing", "spawner activation name changed" );
			const char *actor = spawner.Get( "spawn_actor_alias" );
			if ( !LogicEqual( alias, actor ) )
				Row( source, "spawn_actor_alias", alias, owner, actor, "missing", "spawned NPC_targetname changed" );
			const char *start = spawner.Get( "spawn_on_start" );
			if ( *gate ? ( *start && strcmp( start, "0" ) ) : strcmp( start, "1" ) )
				Row( source, "spawn_on_start", *gate ? "0" : "1", owner, start, "missing",
					 "activation differs from SP_NPC_spawner" );

			// Both SP_NPC_spawner implementations default zero to one.
			// NPC_Spawn never decrements -1, even after a successful spawn.
			const char *count	= source.Get( "count" );
			const char *binding = spawner.Get( "spawn_count" );
			int			expected, actual;
			if ( !SpawnCount( count, expected ) )
				Row( source, "spawn_count", count, owner, binding, "unresolved", "invalid source spawn count" );
			else if ( !SpawnCount( binding, actual ) || actual != ( expected ? expected : 1 ) )
				Row( source, "spawn_count", expected && *count ? count : "1", owner, binding, "missing",
					 "spawn count absent or changed" );
		}
	}

	const logicEntity_t *VehicleOwner( int id ) const {
		for ( int i = first[ id ]; i >= 0; i = next[ i ] ) {
			const char *cls = out[ i ].Get( "classname" );
			if ( LogicEqual( cls, "npc_droid_atst" ) || LogicEqual( cls, "academy_droid_atst" ) ||
				 LogicEqual( cls, "vehicle_spawner" ) || LogicPrefix( cls, "jk3_vehicle_" ) )
				return &out[ i ];
		}
		return nullptr;
	}

	const logicEntity_t *ActorOwner( int id ) const {
		const logicEntity_t *direct = nullptr;
		for ( int i = first[ id ]; i >= 0; i = next[ i ] ) {
			if ( SpawnerClass( out[ i ] ) )
				return &out[ i ];
			if ( HasField( out[ i ], "source_script_targetname" ) || HasField( out[ i ], "script_init" ) ||
				 LogicPrefix( out[ i ].Get( "classname" ), "cinematic" ) )
				direct = &out[ i ];
		}
		return direct;
	}

	void Cast( const logicEntity_t &source, const logicEntity_t *actor ) const {
		const char *cls		= source.Get( "classname" );
		const bool	generic = LogicEqual( cls, "NPC_spawner" );
		const char *role	= generic ? source.Get( "NPC_type" ) : cls + 4;
		const int	flags	= int( strtol( source.Get( "spawnflags" ), nullptr, 10 ) );
		const bool	player	= LogicEqual( title, "jk3" ) && LogicEqual( cls, "NPC_Player" );
		if ( !player ) {
			if ( !LogicEqual( title, "jk2" ) )
				return;
			const bool	nonSolidCast = ( flags & 32 ) && ( flags & 64 );
			const char *npc			 = source.Get( "NPC_type" );
			const bool	officer		 = *npc ? !LogicEqual( npc, "imperial" ) : ( flags & 3 ) != 0;
			if ( LogicEqual( role, "MonMothma" ) ) {
				role = "mon_mothma";
			} else if ( !LogicEqual( role, "Kyle" ) && !( nonSolidCast && LogicEqual( role, "Jan" ) ) &&
						!( nonSolidCast && !officer && LogicEqual( role, "Imperial" ) ) &&
						!( ( flags & 32 ) && ( generic || !( flags & 1 ) ) && LogicEqual( role, "Galak" ) ) ) {
				return;
			}
		}
		const char *alias	 = source.Get( "NPC_targetname" );
		const char *owner	 = actor ? actor->Get( "name" ) : "";
		const char *actual	 = actor ? actor->Get( "classname" ) : "";
		const bool	spawner	 = actor && SpawnerClass( *actor );
		const char *expected = player && !( flags & 32 ) ? "combat_actor_spawner" : "cinematic_actor_spawner";
		if ( !actor || ( ( spawner || player || *source.Get( "targetname" ) ) && !LogicEqual( actual, expected ) ) )
			Row( source, "cast_owner", expected, owner, actual, "missing", "cast owner absent or wrong class" );
		if ( !actor )
			return;
		if ( !spawner && !LogicEqual( alias, actor->Get( "source_script_targetname" ) ) )
			Row( source, "source_script_targetname", alias, owner, actor->Get( "source_script_targetname" ), "missing",
				 "direct NPC_targetname changed" );
		const char *profile = spawner ? actor->Get( "def_spawn_actor" ) : actual;
		if ( player ) {
			const size_t length = strlen( profile );
			const bool	 jaden =
				length >= 9 && LogicPrefix( profile, "cin_" ) && LogicEqual( profile + length - 6, "_jaden" );
			if ( flags & 32 ? !jaden : !LogicEqual( profile, "academy_player_double" ) )
				Row( source, "cast_profile", flags & 32 ? "cin_*jaden" : "academy_player_double", owner, profile,
					 "missing", "player double has the wrong character binding" );
			return;
		}
		const char *suffix = LogicPrefix( profile, "cinematic_" ) ? profile + 10
							 : LogicPrefix( profile, "cinematic2_" ) || LogicPrefix( profile, "cinematic3_" )
								 ? profile + 11
								 : "";
		if ( !LogicPrefix( suffix, role ) ||
			 ( suffix[ strlen( role ) ] && !LogicEqual( suffix + strlen( role ), "_with_props" ) ) )
			Row( source, "cast_profile", role, owner, profile, "missing", "Outcast cinematic role changed" );
	}

	void BehaviorName( const logicEntity_t &source, const logicEntity_t &actor, const logicSlot_t &slot,
					   const char *program ) const {
		// In both campaigns Q3_GetString reads the source spelling, even
		// when several actors share one linked function. MINDTRICK is SET-only.
		if ( LogicEqual( slot.source, "mindtrickscript" ) )
			return;
		char key[ 64 ];
		snprintf( key, sizeof( key ), "scriptName_SET_%s",
				  LogicEqual( slot.source, "delayscript" ) ? "delayedscript" : slot.source );
		for ( char *p = key + sizeof( "scriptName_SET_" ) - 1; *p; ++p )
			*p = char( toupper( ( unsigned char )*p ) );
		const char *value = actor.Get( key );
		if ( strcmp( value, program ) )
			Row( source, key, program, actor.Get( "name" ), value, "missing", "ICARUS GET name absent or changed" );
	}

	bool Campaign( ) const {
		// Native validation also runs over the MP inventory. Its identically
		// named triggers have different flags and activation contracts.
		static const mapEntry_t catalog[] = {
#include "Q3MapList.inc"
		};
		for ( const mapEntry_t &entry : catalog )
			if ( LogicPrefix( entry.id, title ) && entry.id[ strlen( title ) ] == '/' &&
				 LogicEqual( entry.id + strlen( title ) + 1, map ) )
				return LogicEqual( entry.modes, "sp" );
		return true;
	}

	void TriggerFanout( const idList<logicEntity_t> &sources, const logicEntity_t &source, const logicEntity_t &trigger,
						const char *target, const char *field ) const {
		if ( !*target )
			return;
		// G_UseTargets2 walks every matching targetname. Several helpers for
		// one BSP entity cannot cover a second receiver of the same name.
		int expected = 0, actual = 0;
		for ( int i = 0; i < sources.Num( ); ++i ) {
			if ( i == source.id || !LogicEqual( sources[ i ].Get( "targetname" ), target ) )
				continue;
			++expected;
			for ( int j = first[ i ]; j >= 0; j = next[ j ] )
				if ( LogicEqual( out[ j ].Get( "source_targetname" ), target ) ) {
					++actual;
					break;
				}
		}
		if ( expected > 1 && actual != expected ) {
			char counts[ 48 ];
			snprintf( counts, sizeof( counts ), "%d/%d", actual, expected );
			Row( source, field, target, trigger.Get( "name" ), counts, "unresolved", "incomplete target fan-out" );
		}
	}

	void TriggerText( const logicEntity_t &source, const logicEntity_t &owner, const char *key,
					  const char *expected ) const {
		const char *actual = owner.Get( key );
		if ( !LogicEqual( expected, actual ) )
			Row( source, key, expected, owner.Get( "name" ), actual, "missing",
				 "trigger identity or activation changed" );
	}

	void TriggerNumber( const logicEntity_t &source, const logicEntity_t &owner, const char *key, double expected,
						bool required = false ) const {
		const char	*actual = owner.Get( key );
		char		*end;
		const double value = strtod( actual, &end );
		if ( ( *actual ? !*end : !required ) && fabs( expected - value ) <= 0.00001 )
			return;
		char wanted[ 48 ];
		snprintf( wanted, sizeof( wanted ), "%.9g", expected );
		Row( source, key, wanted, owner.Get( "name" ), actual, "missing", "trigger flag or timing changed" );
	}

	void Trigger( const idList<logicEntity_t> &sources, const logicEntity_t &source ) const {
		const char *cls	 = source.Get( "classname" );
		const bool	once = LogicEqual( cls, "trigger_once" );
		if ( ( !once && !LogicEqual( cls, "trigger_multiple" ) ) || *source.Get( "model" ) != '*' )
			return;
		const logicEntity_t *owner = nullptr;
		for ( int i = first[ source.id ]; i >= 0; i = next[ i ] ) {
			if ( !LogicEqual( out[ i ].Get( "classname" ), "trigger_multiple" ) ||
				 !LogicEqual( out[ i ].Get( "brush_trigger" ), "1" ) )
				continue;
			if ( owner )
				Row( source, "trigger", cls, owner->Get( "name" ), out[ i ].Get( "name" ), "missing",
					 "multiple brush triggers for one source" );
			owner = &out[ i ];
		}
		if ( !owner ) {
			Row( source, "trigger", cls, Get( source.id, "name" ), "", "unresolved", "no exported brush trigger" );
			return;
		}
		const char *name = owner->Get( "name" );
		TriggerText( source, *owner, "source_classname", cls );
		TriggerText( source, *owner, "source_targetname", source.Get( "targetname" ) );
		TriggerText( source, *owner, "source_target", source.Get( "target" ) );
		TriggerText( source, *owner, "source_soundset", source.Get( "soundSet" ) );
		if ( *source.Get( "noise" ) && !*owner->Get( "snd_trigger" ) )
			Row( source, "snd_trigger", source.Get( "noise" ), name, "", "missing", "trigger sound absent" );
		if ( atof( source.Get( "radius" ) ) )
			TriggerNumber( source, *owner, "hide_radius", atof( source.Get( "radius" ) ) );
		TriggerFanout( sources, source, *owner, source.Get( "target" ), "target_fanout" );
		if ( ScriptValue( source.Get( "usescript" ) ) && index.Available( title, source.Get( "usescript" ) ) ) {
			char function[ 64 ];
			snprintf( function, sizeof( function ), "%sicarus_runner_%d", LogicEqual( title, "jk3" ) ? "jk3::" : "",
					  source.id );
			TriggerText( source, *owner, "function", function );
		}

		// G_SpawnGEntityFromSpawnVars applies skill exclusions before
		// Touch_Multi. PLAYER_ONLY takes precedence over NPC_ONLY.
		const int flags = int( strtol( source.Get( "spawnflags" ), nullptr, 10 ) );
		TriggerNumber( source, *owner, "source_spawnflags", flags );
		TriggerNumber( source, *owner, "not_easy", ( flags & 256 ) != 0 );
		TriggerNumber( source, *owner, "not_medium", ( flags & 512 ) != 0 );
		TriggerNumber( source, *owner, "not_hard", ( flags & 1024 ) != 0 );
		const bool npc = !( flags & 1 ) && ( flags & 16 );
		const bool any = !( flags & ( 1 | 16 ) );
		TriggerNumber( source, *owner, "noClient", npc );
		TriggerNumber( source, *owner, "npc_touch", npc );
		TriggerNumber( source, *owner, "anyTouch", any );
		TriggerNumber( source, *owner, "actor_touch", any );
		if ( !( flags & 1 ) )
			TriggerText( source, *owner, "npc_touch_name", source.Get( "NPC_targetname" ) );
		TriggerNumber( source, *owner, "inactive", ( flags & 128 ) != 0 );
		TriggerNumber( source, *owner, "require_use", ( flags & 4 ) != 0 );
		TriggerNumber( source, *owner, "facing", ( flags & 2 ) != 0 );
		if ( flags & 2 ) {
			double pitch = 0, yaw = atof( source.Get( "angle" ) ), roll = 0;
			sscanf( source.Get( "angles" ), "%lf %lf %lf", &pitch, &yaw, &roll );
			const char *angles = owner->Get( "trigger_angles" );
			double		p, y, r;
			if ( sscanf( angles, "%lf %lf %lf", &p, &y, &r ) != 3 || fabs( p - pitch ) > 0.00001 ||
				 fabs( y - yaw ) > 0.00001 || fabs( r - roll ) > 0.00001 )
				Row( source, "trigger_angles", *source.Get( "angles" ) ? source.Get( "angles" ) : source.Get( "angle" ),
					 name, angles, "missing", "facing direction changed" );
		}
		const char				*team	 = source.Get( "team" );
		const bool				 academy = LogicEqual( title, "jk3" );
		int						 id		 = *team && academy ? -1 : 0;
		static const char *const teams[] = { "TEAM_FREE", "TEAM_PLAYER", "TEAM_ENEMY", "TEAM_NEUTRAL" };
		for ( int i = 0; i < 4; ++i )
			if ( LogicEqual( team, teams[ i ] + 5 ) || ( academy && LogicEqual( team, teams[ i ] ) ) )
				id = i;
		TriggerNumber( source, *owner, "trigger_team", id );
		if ( academy && ( flags & 32 ) && *source.Get( "max_pilots" ) )
			TriggerText( source, *owner, "max_pilots", source.Get( "max_pilots" ) );
		// Both SP field tables use F_INT for delay. Only repeatable
		// triggers can schedule the separate target2 clear event.
		TriggerNumber( source, *owner, "delay", strtol( source.Get( "delay" ), nullptr, 10 ) );
		const double wait = once ? -1 : atof( source.Get( "wait" ) );
		TriggerNumber( source, *owner, "wait", wait, true );
		if ( wait >= 0 ) {
			// Preserve the authored value. idTrigger_Multi::Spawn applies
			// the retail FRAMETIME correction once when the brush spawns.
			TriggerNumber( source, *owner, "random", atof( source.Get( "random" ) ) );
			const char *exit = source.Get( "target2" );
			TriggerText( source, *owner, "exit_target", exit );
			if ( *exit ) {
				const double speed = atof( source.Get( "speed" ) );
				TriggerNumber( source, *owner, "exit_delay", speed ? speed : 1 );
				TriggerFanout( sources, source, *owner, exit, "exit_fanout" );
			}
		}
	}

	void Entity( const logicEntity_t &e ) const {
		const int	id		= e.id;
		const char *cls		= e.Get( "classname" );
		const bool	npc		= LogicPrefix( cls, "NPC_" );
		const bool	emitted = first[ id ] >= 0;
		const bool vehicle = ( LogicEqual( cls, "NPC_Droid_ATST" ) || LogicEqual( cls, "NPC_Vehicle" ) ) && Campaign( );
		const logicEntity_t *actor	 = vehicle									  ? VehicleOwner( id )
									   : npc && !LogicEqual( cls, "NPC_Vehicle" ) ? ActorOwner( id )
																				  : nullptr;
		const char			*owner	 = actor ? actor->Get( "name" ) : Get( id, "name" );
		const char			*profile = actor ? actor->Get( "def_spawn_actor" ) : Get( id, "def_spawn_actor" );
		if ( *profile && !HasLogicName( index.classes, profile ) )
			Row( e, "def_spawn_actor", profile, owner, "", "unresolved", "profile absent from provided declarations" );
		if ( LogicEqual( cls, "target_scriptrunner" ) ) {
			const char *program = e.Get( "usescript" );
			const char *f		= Get( id, "function" );
			const bool	linked	= index.Linked( f );
			// A missing generated program alone cannot establish a retail
			// omission. Require a matching receiver and an archive miss.
			const bool idle = !*f && *owner && LogicEqual( Get( id, "classname" ), "script_runner" ) &&
							  LogicEqual( Get( id, "source_targetname" ), e.Get( "targetname" ) ) &&
							  LogicEqual( Get( id, "source_script_targetname" ), e.Get( "script_targetname" ) );
			if ( idle && !*program ) {
				Row( e, "runner", program, owner, f, "excluded", "receiver has no authored use script" );
			} else if ( idle && LogicEqual( Get( id, "missing_use_script" ), "1" ) &&
						LogicEqual( Get( id, "scriptName_SET_USESCRIPT" ), program ) &&
						!index.Available( title, program ) ) {
				Row( e, "runner", program, owner, f, "external", "receiver retained without retail program" );
			} else {
				Row( e, "runner", program, owner, f, linked ? "matched" : "unresolved",
					 linked ? "linked entry" : "no verified runner entry" );
			}
		}
		bool scripted = false, available = false;
		for ( const logicSlot_t &slot : logicSlots ) {
			const char *program = e.Get( slot.source );
			if ( !ScriptValue( program ) )
				continue;
			scripted		   = true;
			// G_ActivateBehavior consults the behavior table only on NPCs.
			const bool builtin = npc && LogicPrefix( program, "bs_" );
			const bool exists  = !builtin && index.Available( title, program );
			available |= exists;
			const char *f	   = actor ? actor->Get( slot.key ) : Get( id, slot.key );
			const bool	spawn  = LogicEqual( slot.source, "spawnscript" );
			const bool	vehicleSlot = vehicle && ( spawn || LogicEqual( slot.source, "deathscript" ) );
			if ( vehicleSlot ) {
				// Mount::Spawn and Killed use separate keys. A triggerable
				// spawner copies both onto the allocated vehicle.
				f = actor ? actor->Get( spawn ? "vehicle_spawn_function" : "vehicle_death_function" ) : "";
			}
			const bool legacy =
				!vehicle && actor && !SpawnerClass( *actor ) && spawn && !*f && *actor->Get( "script_init" );
			if ( actor )
				BehaviorName( e, *actor, slot, program );
			if ( legacy )
				f = actor->Get( "script_init" );
			if ( !npc && spawn && !*f ) {
				// Both SP games defer worldspawn to a one-shot script runner.
				if ( !id && LogicEqual( cls, "worldspawn" ) && LogicEqual( Get( id, "world_spawn" ), "1" ) ) {
					f = Get( id, "function" );
				} else {
					f = Get( id, "entity_spawn_function" );
				}
			}
			if ( !vehicleSlot && !actor && !*f && slot.alternate )
				f = Get( id, slot.alternate );
			if ( !vehicleSlot && !actor && !*f && slot.vehicle )
				f = Get( id, slot.vehicle );
			if ( !actor && !*f && LogicEqual( slot.source, "usescript" ) )
				f = Get( id, "call" );
			if ( builtin && !*f && spawn )
				f = actor ? actor->Get( "behavior" ) : Get( id, "behavior" );
			if ( builtin ) {
				bool retained = LogicEqual( f, program );
				Row( e, slot.source, program, owner, f, retained ? "builtin" : "unresolved",
					 retained ? "native behavior" : "behavior owner unverified" );
			} else if ( *f ) {
				bool valid = index.Linked( f );
				Row( e, slot.source, program, owner, f,
					 valid															   ? "matched"
					 : LogicPrefix( f, "jk3::icarus_" ) || LogicPrefix( f, "icarus_" ) ? "missing"
																					   : "unresolved",
					 valid ? ( legacy ? "legacy direct script_init" : "linked entry" )
						   : "callback definition not found" );
			} else if ( LogicEqual( cls, "waypoint" ) || LogicEqual( cls, "waypoint_small" ) ||
						LogicEqual( cls, "waypoint_navgoal" ) ) {
				Row( e, slot.source, program, owner, f, "excluded", "temporary navigation entity" );
			} else {
				Row( e, slot.source, program, owner, f,
					 !exists   ? "external"
					 : emitted ? "unsupported"
							   : "unresolved",
					 !exists   ? "program absent from inventory"
					 : emitted ? "no executable slot found"
							   : "no matching source entity" );
			}
		}
		if ( npc ) {
			Spawners( e );
			Cast( e, actor );
			static const char *const fields[] = { "npc", "scripted_npc" };
			for ( const char *field : fields ) {
				if ( !scripted && LogicEqual( field, "scripted_npc" ) )
					continue;
				Row( e, field, e.Get( "NPC_targetname" ), owner, *profile ? profile : Get( id, "classname" ),
					 emitted ? "matched" : "unresolved", emitted ? "source ID represented" : "no matching source ID" );
			}
			if ( scripted && !emitted )
				Row( e, "unmapped_program", "", "", "", available ? "matched" : "external",
					 available ? "program present" : "no program identified" );
		}
		for ( int i = 1; i <= 16; ++i ) {
			char key[ 32 ];
			snprintf( key, sizeof( key ), "source_parm%d", i );
			const char *expected = e.Get( key + 7 );
			if ( actor && !HasField( e, key + 7 ) ) {
				if ( HasField( *actor, key ) )
					Row( e, key + 7, "", owner, actor->Get( key ), "missing", "unexpected parameter in sparse slot" );
				continue;
			}
			if ( !actor && !*expected )
				continue;
			const char *actual = actor ? actor->Get( key ) : Get( id, key );
			if ( !actor && !*actual )
				actual = Get( id, key + 7 );
			bool same = !strcmp( actual, expected ) && ( !actor || HasField( *actor, key ) );
			Row( e, key + 7, expected, owner, actual,
				 same			  ? "matched"
				 : emitted && npc ? "missing"
								  : "unresolved",
				 same ? "retained" : "parameter absent or changed" );
		}
	}

	void Edge( const logicEntity_t &e, const char *field, const char *key, const char *fallback ) const {
		const int	i	   = e.id;
		const char *target = e.Get( field );
		if ( !*target )
			return;
		bool present = false;
		for ( int j = 0; j < out.Num( ); ++j )
			if ( LogicEqual( out[ j ].Get( "source_targetname" ), target ) ) {
				present = true;
				break;
			}
		const char *actual = key ? Get( i, key ) : "";
		if ( !*actual )
			actual = Get( i, fallback );
		if ( !*actual && !key )
			actual = Get( i, field );
		bool ok = present && LogicEqual( actual, target );
		Row( e, field, target, Get( i, "name" ), actual, ok ? "matched" : "unresolved",
			 ok			? "target edge"
			 : !present ? "no explicit destination"
						: "check translated edge" );
	}

	// Treat ordinary target fan-out separately from script alias lookup. A
	// spawner's targetname can start it without ever naming its child.
	void Chains( const idList<logicEntity_t> &sources ) const {
		struct node_t {
			const char *name;
			bool		seen;
		};

		idList<node_t> nodes;
		idList<int>	   queue;
		nodes.SetNum( sources.Num( ) );
		for ( int i = 0; i < sources.Num( ); ++i ) {
			const auto &e	 = sources[ i ];
			const char *name = e.Get( "targetname" );
			const char *cls	 = e.Get( "classname" );
			bool root = !*name || LogicPrefix( cls, "trigger_" ) || LogicEqual( cls, "worldspawn" ) ||
						LogicPrefix( cls, "info_player" ) ||
						( !LogicPrefix( cls, "NPC_" ) && *e.Get( "spawnscript" ) ) || LogicPrefix( cls, "func_button" );
			nodes[ i ] = { name, root };
			if ( root )
				queue.Append( i );
		}
		for ( int i = 0; i < index.calls.Num( ); ++i ) {
			const auto &call		= index.calls[ i ];
			if ( LogicEqual( call.field, "clear" ) ||
				 ( LogicEqual( call.field, "rebind" ) && LogicPrefix( call.name, "bs_" ) ) ) {
				const logicEntity_t script;
				Row( script, "rebind", call.name, "", call.offset, "builtin",
					 *call.name ? "native behavior" : "clear handler" );
				continue;
			}
			bool		affect		= LogicEqual( call.field, "affect" );
			bool		rebind		= LogicEqual( call.field, "rebind" );
			const char *owner		= "";
			int			found		= 0;
			bool		conditional = false;
			if ( !rebind && *call.name ) {
				for ( int j = 0; j < out.Num( ); ++j ) {
					const auto &o		= out[ j ];
					const char *alias	= o.Get( "spawn_actor_alias" );
					bool		spawner = affect && LogicEqual( alias, call.name );
					bool		match = affect ? spawner || LogicEqual( o.Get( "source_script_targetname" ), call.name )
											   : LogicEqual( o.Get( "source_targetname" ), call.name );
					if ( !match )
						continue;
					++found;
					owner = o.Get( "name" );
					conditional |= spawner && !LogicEqual( o.Get( "spawn_on_start" ), "1" );
					if ( !affect && o.id >= 0 && o.id < nodes.Num( ) && !nodes[ o.id ].seen ) {
						nodes[ o.id ].seen = true;
						queue.Append( o.id );
					}
				}
			}
			bool player = affect && LogicEqual( call.name, LogicEqual( title, "jk2" ) ? "kyle" : "player" );
			// USE broadcasts to the whole target set. AFFECT addresses a single actor.
			bool		  ok = rebind ? index.Linked( call.name ) : affect ? found == 1 && !conditional : found > 0;
			logicEntity_t script;
			const logicEntity_t *source = &script;
			if ( LogicPrefix( call.offset, "runner_" ) && isdigit( ( unsigned char )call.offset[ 7 ] ) ) {
				long id = strtol( call.offset + 7, nullptr, 10 );
				if ( id >= 0 && id < sources.Num( ) )
					source = &sources[ int( id ) ];
			}
			Row( *source, call.field, call.name, owner, call.offset,
				 player ? "builtin"
				 : ok	? "matched"
						: "unresolved",
				 player		   ? "local player"
				 : ok		   ? "static reference"
				 : !*call.name ? "dynamic expression"
				 : rebind	   ? "check late assignment"
				 : conditional ? "triggered receiver requires ordering check"
				 : found > 1   ? "multiple owners"
							   : "no explicit receiver" );
		}
		// Traverse possible edges, including conditional and death targets.
		// Unreached nodes may still have a dynamic use or a class-specific root.
		static const char *const edges[] = { "target",	   "target2",	  "target3",	"target4",	  "NPC_target",
											 "opentarget", "closetarget", "paintarget", "deathtarget" };
		for ( int q = 0; q < queue.Num( ); ++q ) {
			int i = queue[ q ];
			for ( const char *field : edges ) {
				const char *target = sources[ i ].Get( field );
				if ( !*target )
					continue;
				for ( int j = 0; j < nodes.Num( ); ++j )
					if ( !nodes[ j ].seen && LogicEqual( nodes[ j ].name, target ) ) {
						nodes[ j ].seen = true;
						queue.Append( j );
					}
			}
		}
		for ( int i = 0; i < sources.Num( ); ++i ) {
			const auto &e		 = sources[ i ];
			const char *cls		 = e.Get( "classname" );
			bool		trigger	 = LogicPrefix( cls, "trigger_" );
			bool		dispatch = trigger || LogicPrefix( cls, "target_" ) || LogicPrefix( cls, "func_" );
			if ( !nodes[ i ].seen && ( dispatch || LogicPrefix( cls, "NPC_" ) ) )
				Row( e, "reachability", nodes[ i ].name, Get( i, "name" ), "", "unresolved", "no static entry path" );
			if ( LogicEqual( cls, "func_door" ) ) {
				// UseSourceMover dispatches on departure and on arrival independently.
				Edge( e, "target", "door_on_opening", "source_target" );
				Edge( e, "target2", "door_on_closing", "source_target2" );
				Edge( e, "opentarget", "door_on_opened", "opentarget" );
				Edge( e, "closetarget", "door_on_closed", "closetarget" );
				continue;
			}
			if ( !dispatch )
				continue;
			const char *target = e.Get( "target" );
			if ( !*target ) {
				// A volume can switch ambient sets, emit sound or conceal
				// its occupant without activating another entity.
				if ( trigger && !*e.Get( "usescript" ) && !*e.Get( "soundSet" ) && !*e.Get( "noise" ) &&
					 !atof( e.Get( "radius" ) ) && !( LogicEqual( cls, "trigger_multiple" ) && *e.Get( "target2" ) ) &&
					 ( LogicEqual( cls, "trigger_once" ) || LogicEqual( cls, "trigger_multiple" ) ) )
					Row( e, "target", "", Get( i, "name" ), "", "unresolved", "trigger without target or use script" );
				continue;
			}
			if ( LogicEqual( cls, "target_level_change" ) )
				continue;
			Edge( e, "target", NULL, "source_target" );
		}
	}

public:
	logicAudit_t( const char *t, const char *m, FILE *f, const logicIndex_t &symbols,
				  const idList<logicEntity_t> &entities )
		: title( t ), map( m ), report( f ), index( symbols ), out( entities ) {
	}

	bool Run( const idList<logicEntity_t> &sources ) {
		first.SetNum( sources.Num( ) );
		next.SetNum( out.Num( ) );
		for ( int i = 0; i < first.Num( ); ++i )
			first[ i ] = -1;
		for ( int i = out.Num( ) - 1; i >= 0; --i ) {
			int id = out[ i ].id;
			if ( id < 0 || id >= first.Num( ) )
				continue;
			next[ i ]	= first[ id ];
			first[ id ] = i;
		}
		fputs( "title\tmap\tentity\tclass\tflags\tfield\texpected\towner\tbinding\tstatus\tseverity\treason\n",
			   report );
		const bool campaign = Campaign( );
		for ( int i = 0; i < sources.Num( ); ++i ) {
			if ( campaign )
				Trigger( sources, sources[ i ] );
			Entity( sources[ i ] );
			const char *alias = sources[ i ].Get( "NPC_targetname" );
			if ( first[ i ] >= 0 || !*alias || !LogicPrefix( sources[ i ].Get( "classname" ), "NPC_" ) )
				continue;
			bool scripted = false;
			for ( const auto &slot : logicSlots )
				if ( ScriptValue( sources[ i ].Get( slot.source ) ) ) {
					scripted = true;
					break;
				}
			if ( !scripted )
				continue;
			bool expected = false;
			for ( int k = 0; k < index.calls.Num( ); ++k ) {
				const auto &call = index.calls[ k ];
				if ( LogicEqual( call.field, "affect" ) && LogicEqual( call.name, alias ) ) {
					expected = true;
					break;
				}
			}
			if ( !expected )
				continue;
			bool alternative = false;
			for ( int j = 0; j < out.Num( ); ++j ) {
				if ( LogicEqual( alias, out[ j ].Get( "source_targetname" ) ) ||
					 LogicEqual( alias, out[ j ].Get( "source_script_targetname" ) ) ||
					 LogicEqual( alias, out[ j ].Get( "spawn_actor_alias" ) ) ) {
					alternative = true;
					break;
				}
			}
			if ( !alternative && !LogicEqual( alias, "kyle" ) && !LogicEqual( alias, "player" ) )
				Row( sources[ i ], "unmapped_affect", alias, "", "", "unresolved",
					 "literal script reference without an exported alias" );
		}
		Chains( sources );
		return !ferror( report );
	}
};

static int ValidateLogic( char **argv ) {
	bspSettings_t limits;
	limits.maximumReferences = 1000000000;
	bspView_t			  bsp;
	idList<char>		  data, map, script, library, decl, storage;
	idList<logicEntity_t> sources, outputs;
	if ( !Load( argv[ 4 ], data, 256 << 20 ) ||
		 !bsp.Open( reinterpret_cast<const unsigned char *>( data.Ptr( ) ), data.Num( ) - 1, limits ) )
		return Fail( "bad logic BSP", argv[ 4 ] );
	if ( !Load( argv[ 5 ], map, 256 << 20 ) || !ReadLogicEntities( bsp, map.Ptr( ), sources, outputs, storage ) )
		return Fail( "invalid entity data", argv[ 5 ] );
	if ( !strcmp( argv[ 6 ], "-" ) )
		script.Append( 0 );
	else if ( !Load( argv[ 6 ], script, 64 << 20 ) )
		return Fail( "invalid script", argv[ 6 ] );
	if ( !Load( argv[ 7 ], library, 16 << 20 ) )
		return Fail( "missing script inventory", argv[ 7 ] );
	if ( !Load( argv[ 9 ], decl, 64 << 20 ) )
		return Fail( "missing declarations", argv[ 9 ] );
	logicIndex_t index;
	if ( !index.Read( script.Ptr( ), decl.Ptr( ), library.Ptr( ) ) )
		return Fail( "invalid declarations or script", argv[ 6 ] );
	FILE *report = fopen( argv[ 8 ], "wb" );
	if ( !report )
		return Fail( "cannot open logic report", argv[ 8 ] );
	logicAudit_t audit( argv[ 2 ], argv[ 3 ], report, index, outputs );
	bool		 ok = audit.Run( sources );
	return fclose( report ) == 0 && ok ? 0 : Fail( "cannot write logic report", argv[ 8 ] );
}
