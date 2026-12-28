// Copyright (C) 2026 JKX
#include "Q3Arena.h"
#include "Q3TargetPrint.h"
#include "Q3RavenGroup.h"
#include "../../idlib/Lexer.h"

namespace q3converter {
namespace {
constexpr int arenaLexerFlags = LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS;

bool ReadUnsigned( idLexer &lexer, int &value ) {
	idToken token;
	if ( !lexer.ReadToken( &token ) || token.type != TT_NUMBER || !( token.subtype & TT_INTEGER ) ||
		 token.Length( ) > 9 || strspn( token.c_str( ), "0123456789" ) != size_t( token.Length( ) ) ) {
		return false;
	}
	value = atoi( token.c_str( ) );
	return true;
}

bool ReadDecimal( idLexer &lexer, idStr &number ) {
	const bool negative = lexer.CheckTokenString( "-" );
	idToken	   token;
	if ( !lexer.ReadToken( &token ) || token.type != TT_NUMBER || token.Length( ) > 24 ||
		 strspn( token.c_str( ), "0123456789." ) != size_t( token.Length( ) ) ) {
		return false;
	}
	number = negative ? "-" : "";
	number += token;
	return true;
}
}

// Item_RunScript permits a semicolon between commands. Academy's shipped
// ingame_player often omits it. Keep only typed operands, never console text.
// Only retain action data consumed by the character page. In particular,
// ingame_player2 has a fixed view even though player2 uses the same tab names.
static bool ReadCharacterAction( idLexer &lexer, idDict &item, bool transition ) {
	idToken target;
	if ( !lexer.ReadToken( &target ) ) {
		return false;
	}
	target.ToLower( );
	idToken field;
	if ( transition ) {
		if ( target != "character" ) {
			return false;
		}
	} else if ( !lexer.ReadToken( &field ) || field.Icmp( "forecolor" ) ||
				( target != "headbut" && target != "torsobut" && target != "legsbut" ) ) {
		return false;
	}
	idStr values;
	for ( int i = 0; i < 4; ++i ) {
		idToken value;
		if ( !lexer.ReadToken( &value ) || !idStr::IsNumeric( value ) || value.Length( ) > 12 ) {
			return false;
		}
		if ( i ) {
			values += " ";
		}
		values += value;
	}
	if ( !transition ) {
		item.Set( "ink_" + target, values );
		return true;
	}
	idToken interval;
	idToken steps;
	if ( !lexer.ReadToken( &interval ) || !lexer.ReadToken( &steps ) || interval.Length( ) > 6 || steps.Length( ) > 6 ||
		 strspn( interval, "0123456789" ) != size_t( interval.Length( ) ) ||
		 strspn( steps, "0123456789" ) != size_t( steps.Length( ) ) || atoi( steps ) < 1 ) {
		return false;
	}
	item.Set( "transition", values );
	item.Set( "interval", interval );
	item.Set( "steps", steps );
	return true;
}

bool ReadSetupScript( idLexer &lexer, bool academy, const idStr &event, idDict &item ) {
	idToken token;
	int		depth = 1;
	while ( lexer.ReadToken( &token ) ) {
		if ( token == "{" ) {
			++depth;
		} else if ( token == "}" ) {
			if ( --depth == 0 ) {
				return true;
			}
		} else if ( depth == 1 && token.type != TT_STRING ) {
			if ( academy && event == "action" && ( !token.Icmp( "transition2" ) || !token.Icmp( "setitemcolor" ) ) ) {
				const idStr button = item.GetString( "name" );
				if ( !button.Icmp( "headbut" ) || !button.Icmp( "torsobut" ) || !button.Icmp( "legsbut" ) ) {
					if ( !ReadCharacterAction( lexer, item, !token.Icmp( "transition2" ) ) ) {
						return false;
					}
					continue;
				}
			}
			const bool head = !academy && !token.Icmp( "setplayerhead" );
			if ( head || !token.Icmp( "setplayermodel" ) ) {
				idToken value;
				if ( !lexer.ReadToken( &value ) || value.IsEmpty( ) || value.Length( ) >= 64 ||
					 strspn( value, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-*/.|" ) !=
						 size_t( value.Length( ) ) ||
					 value.Find( ".." ) >= 0 || value[ 0 ] == '/' ) {
					return false;
				}
				// Outcast keeps the team head separate. Academy has no head command.
				item.Set( event + ( head ? "_head" : "_model" ), value );
			} else if ( event == "action" && !token.Icmp( "uiScript" ) ) {
				idToken command;
				if ( !lexer.ReadToken( &command ) ) {
					return false;
				}
				if ( command.Icmp( "setForce" ) ) {
					lexer.UnreadToken( &command );
					continue;
				}
				idToken team;
				if ( !lexer.ReadToken( &team ) ) {
					return false;
				}
				team.ToLower( );
				if ( team != "none" && team != "free" && team != "red" && team != "blue" && team != "s" ) {
					return false;
				}
				item.Set( "setforce", team );
			}
		}
	}
	return false;
}

// CIN_PlayCinematic prepends video/ only to a bare mapLoadName.
idStr ArenaPreviewSource( const idStr &map ) {
	const int	first = map.Cmpn( "mp/", 3 ) ? 0 : 3;
	const char *leaf  = map.c_str( ) + first;
	if ( !*leaf || strspn( leaf, "abcdefghijklmnopqrstuvwxyz0123456789_-" ) != size_t( map.Length( ) - first ) ) {
		return "";
	}
	return ( first ? map : "video/" + map ) + ".roq";
}

bool ReadArena( const char *text, int length, const char *stem, bool academy, arena_t &arena ) {
	idLexer lexer( arenaLexerFlags );
	if ( length <= 0 || memchr( text, 0, length ) || !lexer.LoadMemory( text, length, "arena" ) ) {
		return false;
	}
	idToken key;
	while ( lexer.ReadToken( &key ) ) {
		if ( key != "{" ) {
			return false;
		}
		idStr map;
		idStr name;
		idStr type;
		while ( lexer.ReadToken( &key ) && key != "}" ) {
			idToken value;
			if ( !lexer.ReadToken( &value ) || value == "}" ) {
				return false;
			}
			if ( !key.Icmp( "map" ) ) {
				map = value;
			} else if ( !key.Icmp( "longname" ) ) {
				name = value;
			} else if ( !key.Icmp( "type" ) ) {
				type = value;
			}
		}
		if ( key != "}" ) {
			return false;
		}
		// G_LoadArenas numbers every entry, including other modes and maps
		// that have not yet been converted. Keep counting across files.
		const int order = arena.parsedArenas++;
		if ( map.Icmp( stem ) ) {
			continue;
		}
		if ( !arena.longName.IsEmpty( ) || name.IsEmpty( ) || strpbrk( name.c_str( ), "\"\\\r\n" ) ) {
			return false;
		}
		arena.arenaOrder = order;
		arena.longName = name;
		// G_GetMapTypeBits searches the type string, so "powerduel" also
		// admits Duel. An absent type defaults to FFA alone. Explicit FFA
		// admits team play too. OpenJK also accepts a standalone team tag.
		const bool ffa	 = type.Find( "ffa" ) >= 0;
		arena.deathmatch = type.IsEmpty( ) || ffa;
		arena.holocron	 = type.Find( "holocron" ) >= 0;
		arena.jediMaster = type.Find( "jedimaster" ) >= 0;
		arena.team		 = ffa || ( academy && type.Find( "team" ) >= 0 );
		arena.duel		 = type.Find( "duel" ) >= 0;
		arena.ctf		 = type.Find( "ctf" ) >= 0;
		arena.cty		 = !academy && type.Find( "cty" ) >= 0;
		arena.siege		 = academy && type.Find( "siege" ) >= 0;
		arena.saga		 = !academy && type.Find( "saga" ) >= 0;
	}
	return !lexer.HadError( );
}

bool ArenaRelic( bool academy, bool master, int count, int notFree, int notTa, const char *gametype,
				 arenaRelic_t &relic ) {
	// G_SpawnGEntityFromSpawnVars checks the literal game type even when
	// both rulesets use the native DM session. An empty list excludes all.
	if ( notFree || notTa || ( gametype && !strstr( gametype, master ? "jedimaster" : "holocron" ) ) ) {
		return false;
	}
	if ( master ) {
		relic = { -1, academy ? "models/jk3/sab_kyle.md5mesh" : "models/jk2/saber_hilt.md5mesh",
				  academy ? "sab_kyle_model" : "saber_hilt_model" };
		return true;
	}
	static const char *const models[] = {
		"models/map_objects/mp/lt_heal.md3",	   "models/map_objects/mp/force_jump.md3",
		"models/map_objects/mp/force_speed.md3",   "models/map_objects/mp/force_push.md3",
		"models/map_objects/mp/force_pull.md3",	   "models/map_objects/mp/lt_telepathy.md3",
		"models/map_objects/mp/dk_grip.md3",	   "models/map_objects/mp/dk_lightning.md3",
		"models/map_objects/mp/dk_rage.md3",	   "models/map_objects/mp/lt_protect.md3",
		"models/map_objects/mp/lt_absorb.md3",	   "models/map_objects/mp/lt_healother.md3",
		"models/map_objects/mp/dk_powerother.md3", "models/map_objects/mp/dk_drain.md3",
		"models/map_objects/mp/force_sight.md3",   "models/map_objects/mp/saber_attack.md3",
		"models/map_objects/mp/saber_defend.md3",  "models/map_objects/mp/saber_throw.md3" };
	// Preserve the raw count separately for the saber-only gate before this clamp.
	const int power = idMath::ClampInt( 0, 17, count );
	relic			= { power, models[ power ], NULL };
	return true;
}

static bool SiegeName( const idStr &name ) {
	return name.Length( ) > 0 && name.Length( ) < 128 &&
		   strspn( name.c_str( ), "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_@.-" ) ==
			   size_t( name.Length( ) );
}

static bool SiegeNumber( const idStr &value, int &number ) {
	if ( value.IsEmpty( ) || value.Length( ) > 6 ||
		 strspn( value.c_str( ), "0123456789" ) != size_t( value.Length( ) ) ) {
		return false;
	}
	number = atoi( value.c_str( ) );
	return true;
}

static bool OpenSiegeDefinition( idLexer &lexer, idList<char> &input, const char *text, int length, int limit ) {
	if ( !text || length <= 0 || length >= limit || memchr( text, 0, length ) ) {
		return false;
	}
	input.SetNum( length + 1 );
	memcpy( input.Ptr( ), text, length );
	input[ length ] = 0;
	return lexer.LoadMemory( input.Ptr( ), length, "siege definition" );
}

static bool SiegeDisplayName( const idStr &name ) {
	return name.Length( ) > 0 && name.Length( ) < 512 &&
		   strspn( name.c_str( ), "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_@.- " ) ==
			   size_t( name.Length( ) );
}

enum class siegeField_t {
	STANCES,
	HOLDABLES,
	WEAPONS,
	FLAGS
};

static void SiegeFlags( const char *value, siegeField_t field, siegeClass_t &entry ) {
	const char *const weapons[] = { "WP_NONE",		   "WP_STUN_BATON",	  "WP_MELEE",	  "WP_SABER",
									"WP_BRYAR_PISTOL", "WP_BLASTER",	  "WP_DISRUPTOR", "WP_BOWCASTER",
									"WP_REPEATER",	   "WP_DEMP2",		  "WP_FLECHETTE", "WP_ROCKET_LAUNCHER",
									"WP_THERMAL",	   "WP_TRIP_MINE",	  "WP_DET_PACK",  "WP_CONCUSSION",
									"WP_BRYAR_OLD",	   "WP_EMPLACED_GUN", "WP_TURRET" };
	// BG_SiegeTranslateGenericTable stores a bit at the retail ordinal.
	// Unknown names (including the shipped HI_YSALIMIRI) add nothing.
	const char *const names[] = { "HI_NONE",	   "HI_SEEKER",		"HI_SHIELD",	 "HI_MEDPAC",
								  "HI_MEDPAC_BIG", "HI_BINOCULARS", "HI_SENTRY_GUN", "HI_JETPACK",
								  "HI_HEALTHDISP", "HI_AMMODISP",	"HI_EWEB",		 "HI_CLOAK" };
	while ( *value ) {
		value += strspn( value, " |" );
		const int length = int( strcspn( value, " |" ) );
		if ( !length ) {
			break;
		}
		const idStr token( value, 0, length );
		if ( field == siegeField_t::STANCES ) {
			const char *const styles[] = { "SS_NONE",	"SS_FAST",	 "SS_MEDIUM", "SS_STRONG",
										   "SS_DESANN", "SS_TAVION", "SS_DUAL",	  "SS_STAFF" };
			for ( int i = 1; i < 8; ++i ) {
				if ( !token.Icmp( styles[ i ] ) ) {
					entry.saberStance |= 1 << i;
				}
			}
		} else if ( field != siegeField_t::FLAGS ) {
			const bool		   weapon = field == siegeField_t::WEAPONS;
			const char *const *table  = weapon ? weapons : names;
			const int		   count  = weapon ? int( sizeof( weapons ) / sizeof( weapons[ 0 ] ) )
											   : int( sizeof( names ) / sizeof( names[ 0 ] ) );
			int				  &mask	  = weapon ? entry.weapons : entry.holdables;
			const char		  *name	  = token.c_str( );
			if ( weapon && !token.Icmp( "WP_BLASTER_PISTOL" ) ) {
				name = "WP_BRYAR_PISTOL";
			} else if ( weapon && !token.Icmp( "NULL" ) ) {
				name = "WP_NONE";
			}
			for ( int i = 0; i < count; ++i ) {
				if ( !idStr::Icmp( name, table[ i ] ) ) {
					mask |= 1 << i;
					break;
				}
			}
		} else if ( !token.Icmp( "CFL_EXTRA_AMMO" ) ) {
			entry.extraAmmo = true;
		} else if ( !token.Icmp( "CFL_SINGLE_ROCKET" ) ) {
			entry.singleRocket = true;
		} else if ( !token.Icmp( "CFL_HEAVYMELEE" ) ) {
			entry.heavyMelee = true;
		} else if ( !token.Icmp( "CFL_MORESABERDMG" ) ) {
			entry.moreSaberDamage = true;
		} else if ( !token.Icmp( "CFL_FASTFORCEREGEN" ) ) {
			entry.fastForceRegen = true;
		} else if ( !token.Icmp( "CFL_STATVIEWER" ) ) {
			entry.statViewer = true;
		}
		value += length;
	}
}

// BG_SiegeTranslateForcePowers uses FPTable order directly. Unlike the
// userinfo budget, a class can name both sides and omit levitation entirely.
static void SiegeForcePowers( const char *value, siegeClass_t &entry ) {
	const char *const names[] = { "FP_HEAL",		  "FP_LEVITATION",	  "FP_SPEED",	   "FP_PUSH",  "FP_PULL",
								  "FP_TELEPATHY",	  "FP_GRIP",		  "FP_LIGHTNING",  "FP_RAGE",  "FP_PROTECT",
								  "FP_ABSORB",		  "FP_TEAM_HEAL",	  "FP_TEAM_FORCE", "FP_DRAIN", "FP_SEE",
								  "FP_SABER_OFFENSE", "FP_SABER_DEFENSE", "FP_SABERTHROW" };
	static_assert( sizeof( names ) / sizeof( names[ 0 ] ) == sizeof( entry.forcePowers ) - 1 );
	const bool all = !idStr::Icmp( value, "FP_ALL" );
	memset( entry.forcePowers, all ? '3' : '0', sizeof( entry.forcePowers ) - 1 );
	if ( all ) {
		return;
	}
	while ( *value ) {
		value += strspn( value, " |" );
		const int length = int( strcspn( value, " |" ) );
		if ( !length ) {
			break;
		}
		const int	split = int( strcspn( value, " |," ) );
		const idStr token( value, 0, split );
		const char *name  = !token.Icmp( "FP_JUMP" ) ? "FP_LEVITATION" : token.c_str( );
		const long	level = split < length ? strtol( value + split + 1, NULL, 10 ) : 3;
		for ( int i = 0; i < int( sizeof( names ) / sizeof( names[ 0 ] ) ); ++i ) {
			if ( !idStr::Icmp( name, names[ i ] ) ) {
				entry.forcePowers[ i ] = char( '0' + ( level < 0 ? 0 : level > 5 ? 5 : level ) );
				break;
			}
		}
		value += length;
	}
}

// BG_SiegeParseClassFile derives the base class from the case-sensitive
// suffix, independently of the team's slot order or localized class name.
static int SiegePlayerClass( const idStr &shader ) {
	const char *const titles[] = { "infantry",	   "vanguard",		"support",
								   "jedi_general", "demolitionist", "heavy_weapons" };
	for ( int i = 0; i < int( sizeof( titles ) / sizeof( titles[ 0 ] ) ); ++i ) {
		const int offset = shader.Length( ) - int( strlen( titles[ i ] ) );
		if ( offset < 0 ) {
			break;
		}
		if ( !strcmp( shader.c_str( ) + offset, titles[ i ] ) ) {
			return i;
		}
	}
	return 0;
}

bool ReadSiegeClass( const char *text, int length, siegeClass_t &out ) {
	idList<char> input;
	idLexer		 lexer( arenaLexerFlags | LEXFL_ALLOWPATHNAMES );
	if ( !OpenSiegeDefinition( lexer, input, text, length, 4096 ) ) {
		return false;
	}
	idToken key;
	idToken value;
	while ( lexer.ReadToken( &key ) ) {
		if ( key == "{" || key == "}" || !lexer.ReadToken( &value ) || value == "}" ) {
			return false;
		}
		if ( value == "{" ) {
			if ( !key.Icmp( "ClassInfo" ) ) {
				break;
			}
			if ( !lexer.SkipBracedSection( false ) ) {
				return false;
			}
		}
	}
	if ( key.Icmp( "ClassInfo" ) || value != "{" ) {
		return false;
	}
	siegeClass_t entry;
	bool		 haveWeapons = false;
	bool		 haveShader	 = false;
	bool		 startArmor = false;
	bool		 haveStance	 = false;
	while ( lexer.ReadToken( &key ) ) {
		if ( key == "}" ) {
			if ( !haveWeapons || entry.name.IsEmpty( ) || lexer.HadError( ) ) {
				return false;
			}
			// BG_SiegeParseClassFile grants melee only when no saber was supplied.
			if ( !( entry.weapons & ( 1 << 3 ) ) ) {
				entry.weapons |= 1 << 2;
			}
			// Raven defaults starthealth to 100 independently of maxhealth.
			// Armor instead inherits its partner, preserving an explicit zero start.
			if ( !startArmor ) {
				entry.startArmor = entry.maxArmor;
			} else if ( !entry.maxArmor ) {
				entry.maxArmor = entry.startArmor;
			}
			// The localized description follows ClassInfo in the shipped profiles.
			if ( lexer.ReadToken( &key ) && !key.Icmp( "description" ) && lexer.ReadToken( &value ) ) {
				entry.description = value;
			}
			out = entry;
			return true;
		}
		if ( key == "{" || !lexer.ReadToken( &value ) || value == "}" ) {
			return false;
		}
		if ( value == "{" ) {
			if ( !lexer.SkipBracedSection( false ) ) {
				return false;
			}
			continue;
		}
		if ( !key.Icmp( "name" ) ) {
			if ( !entry.name.IsEmpty( ) || !SiegeDisplayName( value ) ) {
				return false;
			}
			entry.name = value;
		} else if ( !key.Icmp( "model" ) || !key.Icmp( "skin" ) ) {
			if ( value.Length( ) >= 64 ||
				 strspn( value, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-" ) !=
					 size_t( value.Length( ) ) ) {
				return false;
			}
			idStr &field = !key.Icmp( "model" ) ? entry.forcedModel : entry.forcedSkin;
			field		 = value;
			field.ToLower( );
		} else if ( !key.Icmp( "uishader" ) ) {
			entry.portrait = value;
		} else if ( !key.Icmp( "speed" ) ) {
			entry.speed = atof( value );
		} else if ( !haveShader && !key.Icmp( "class_shader" ) ) {
			entry.classIcon	  = value;
			entry.playerClass = SiegePlayerClass( value );
			haveShader		  = true;
		} else if ( !key.Icmp( "saber1" ) || !key.Icmp( "saber2" ) ) {
			if ( value.Length( ) >= 64 || ( value.Length( ) && !SiegeDisplayName( value ) ) ) {
				return false;
			}
			idStr &hilt = !key.Icmp( "saber1" ) ? entry.saber1 : entry.saber2;
			hilt		= value;
		} else if ( !key.Icmp( "sabercolor" ) || !key.Icmp( "saber2color" ) ) {
			int &color = !key.Icmp( "sabercolor" ) ? entry.saberColor : entry.saber2Color;
			if ( !SiegeNumber( value, color ) ) {
				return false;
			}
		} else if ( !key.Icmp( "maxhealth" ) ) {
			if ( !SiegeNumber( value, entry.maxHealth ) ) {
				return false;
			}
		} else if ( !key.Icmp( "starthealth" ) ) {
			if ( !SiegeNumber( value, entry.startHealth ) ) {
				return false;
			}
		} else if ( !key.Icmp( "maxarmor" ) ) {
			if ( !SiegeNumber( value, entry.maxArmor ) ) {
				return false;
			}
		} else if ( !key.Icmp( "startarmor" ) ) {
			if ( !SiegeNumber( value, entry.startArmor ) ) {
				return false;
			}
			startArmor = true;
		}
		// Consume unquoted lists including the level commas in Force allocations.
		const bool weapons = !key.Icmp( "weapons" );
		if ( weapons && haveWeapons ) {
			return false;
		}
		haveWeapons |= weapons;
		const bool holdables = !key.Icmp( "holdables" );
		const bool flags	 = !key.Icmp( "classflags" );
		const bool force	 = !key.Icmp( "forcepowers" );
		// BG_SiegeGetPairedValue returns the first matching key. Some
		// shipped dual classes also list single styles under a second key.
		const bool stance = !haveStance && !key.Icmp( "saberstyle" );
		haveStance |= stance;
		idStr	   powers;
		for ( ;; ) {
			if ( force ) {
				powers += value;
			} else if ( stance ) {
				SiegeFlags( value, siegeField_t::STANCES, entry );
			} else if ( weapons || holdables || flags ) {
				SiegeFlags( value,
							weapons		? siegeField_t::WEAPONS
							: holdables ? siegeField_t::HOLDABLES
										: siegeField_t::FLAGS,
							entry );
			}
			const bool separator = lexer.CheckTokenString( "|" ) || lexer.CheckTokenString( "||" );
			if ( !separator && !lexer.CheckTokenString( "," ) ) {
				break;
			}
			if ( force ) {
				powers += separator ? '|' : ',';
			}
			if ( !lexer.ReadToken( &value ) || value == "}" || value == "{" ) {
				return false;
			}
			if ( force && !separator && value == "-" ) {
				powers += '-';
				if ( !lexer.ReadToken( &value ) || value == "}" || value == "{" ) {
					return false;
				}
			}
		}
		if ( force ) {
			SiegeForcePowers( powers.c_str( ), entry );
		}
	}
	return false;
}

bool ReadSiegeTeam( const char *text, int length, siegeTeam_t &out ) {
	idList<char> input;
	idLexer		 lexer( arenaLexerFlags | LEXFL_ALLOWPATHNAMES );
	if ( !OpenSiegeDefinition( lexer, input, text, length, 2048 ) ) {
		return false;
	}
	siegeTeam_t team;
	idToken		key;
	idToken		value;
	bool		classes = false;
	bool		closed	= false;
	while ( lexer.ReadToken( &key ) ) {
		if ( key == "}" && classes ) {
			classes = false;
			closed	= true;
			continue;
		}
		if ( key == "{" || key == "}" || !lexer.ReadToken( &value ) || value == "}" ) {
			return false;
		}
		if ( value == "{" ) {
			if ( classes || closed || key.Icmp( "Classes" ) ) {
				if ( !lexer.SkipBracedSection( false ) ) {
					return false;
				}
				continue;
			}
			classes = true;
		} else if ( classes && !key.Icmpn( "class", 5 ) ) {
			int slot;
			if ( !SiegeNumber( key.c_str( ) + 5, slot ) || slot < 1 || slot > 16 ||
				 !team.classes[ slot - 1 ].IsEmpty( ) || !SiegeDisplayName( value ) ) {
				return false;
			}
			team.classes[ slot - 1 ] = value;
		} else if ( !classes && !key.Icmp( "FriendlyShader" ) ) {
			team.friendlyShader = value;
		} else if ( !classes && !key.Icmp( "name" ) ) {
			if ( !team.name.IsEmpty( ) || !SiegeDisplayName( value ) ) {
				return false;
			}
			team.name = value;
		}
	}
	if ( !closed || team.name.IsEmpty( ) || team.classes[ 0 ].IsEmpty( ) || lexer.HadError( ) ) {
		return false;
	}
	// BG_SiegeParseTeamFile looks up class1, class2, ... until the first gap.
	while ( team.count < 16 && !team.classes[ team.count ].IsEmpty( ) ) {
		++team.count;
	}
	out = team;
	return true;
}

static bool ReadMissionCue( idStr &out, const idStr &value, bool saga ) {
	if ( value.Length( ) >= 1024 || strpbrk( value.c_str( ), "\"\\\r\n" ) ) {
		return false;
	}
	const int key = saga ? 0 : AcademyTargetString( value );
	if ( key ) {
		out = va( "#str_%d", key );
	} else {
		out = value;
	}
	return true;
}

// Unlike Academy's case-insensitive lookup, CGSagaGetPairedValue and
// GetPairedValue search for the first exact key in each Outcast group.
// Bit positions also distinguish quoted presentation fields from the two
// gameplay values read without quotes. Ignore unknown script metadata.
static int SagaField( const idStr &name, bool objective ) {
	static const char *const fields[][ 2 ] = { { "RequiredObjectives", "final" },
											   { "attackers", "target" },
											   { "wonround", "message_imperial" },
											   { "lostround", "message_rebel" },
											   { "roundover_sound_wewon", "sound_imperial" },
											   { "roundover_sound_welost", "sound_rebel" } };
	for ( int i = 0; i < int( sizeof( fields ) / sizeof( fields[ 0 ] ) ); ++i ) {
		if ( name == fields[ i ][ objective ? 1 : 0 ] ) {
			return i;
		}
	}
	return -1;
}

static bool ReadMissionGroups( const char *text, int length, arena_t &arena, bool saga ) {
	if ( !text || length <= 0 || length > 65536 || memchr( text, 0, length ) ) {
		return false;
	}
	// idLexer reads up to a terminating NUL, even for a shorter input span.
	idList<char> input;
	input.SetNum( length + 1 );
	memcpy( input.Ptr( ), text, length );
	input[ length ] = 0;
	siegeSide_t sides[ 2 ];
	// CG_InitSiegeMode supplies Hoth only when the mapgraphic key is absent.
	// An explicitly empty value clears the image on the next page.
	idStr mapGraphic = "gfx/mplevels/siege1_hoth";
	// InitSagaMode uses fixed faction names. Academy must first resolve
	// the localized side groups from Teams, which can occur after them.
	if ( saga ) {
		sides[ 0 ].name = "Imperial";
		sides[ 1 ].name = "Rebel";
	}
	int	  preround = -1;
	idStr roundBegin;
	for ( int pass = saga ? 1 : 0; pass < 2; ++pass ) {
		idLexer lexer( arenaLexerFlags | LEXFL_ONLYSTRINGS | LEXFL_ALLOWPATHNAMES );
		if ( !lexer.LoadMemory( input.Ptr( ), length, "siege" ) ) {
			return false;
		}
		idToken			  key;
		idToken			  value;
		idStr			  group;
		int				  depth		= 0;
		bool			  teams		= false;
		siegeSide_t		 *side		= NULL;
		siegeObjective_t *objective = NULL;
		int				  sagaFields[ 2 ] = { };
		while ( lexer.ReadToken( &key ) ) {
			if ( key == "}" ) {
				if ( depth == 0 ) {
					return false;
				}
				--depth;
				objective = NULL;
				if ( !depth ) {
					side = NULL;
					group.Clear( );
				}
				continue;
			}
			if ( key == "{" || !lexer.ReadToken( &value ) || value == "}" ) {
				return false;
			}
			if ( value == "{" ) {
				// BG_SiegeGetValueGroup selects the first matching sibling.
				// Other groups can contain arbitrary nested UI metadata.
				if ( !depth ) {
					group = key;
					if ( !pass && !teams && !group.Icmp( "Teams" ) ) {
						teams = true;
						depth = 1;
						continue;
					}
					if ( pass ) {
						for ( siegeSide_t &candidate : sides ) {
							if ( !candidate.present &&
								 ( saga ? candidate.name == group : !candidate.name.Icmp( group ) ) ) {
								side		  = &candidate;
								side->present = true;
							}
						}
					}
					if ( side ) {
						sagaFields[ 0 ] = 0;
						depth			= 1;
						continue;
					}
				} else if ( depth == 1 && side && !key.Icmpn( "Objective", 9 ) ) {
					int index;
					if ( SiegeNumber( key.c_str( ) + 9, index ) && index >= 1 && index <= 16 &&
						 !side->objectives[ index - 1 ].present && ( !saga || key == va( "Objective%d", index ) ) ) {
						sagaFields[ 1 ]	   = 0;
						objective		   = &side->objectives[ index - 1 ];
						objective->present = true;
						depth			   = 2;
						continue;
					}
				}
				if ( !SkipRavenGroup( lexer ) ) {
					return false;
				}
				continue;
			}
			if ( saga && side ) {
				const int field = SagaField( key, objective != NULL );
				int		 &seen	= sagaFields[ objective ? 1 : 0 ];
				if ( field < 0 || ( seen & ( 1 << field ) ) ) {
					continue;
				}
				seen |= 1 << field;
				if ( field >= 2 && value.type != TT_STRING ) {
					return false;
				}
			}
			if ( !pass && !depth && !saga && !key.Icmp( "mapgraphic" ) ) {
				mapGraphic = value;
			} else if ( !pass && !depth && !key.Icmp( "preround_state" ) && value.Length( ) ) {
				if ( !SiegeNumber( value, preround ) ) {
					return false;
				}
			} else if ( !pass && !depth && !key.Icmp( "roundbegin_target" ) && value.Length( ) ) {
				if ( !SiegeName( value ) ) {
					return false;
				}
				roundBegin = value;
			} else if ( !pass && depth == 1 && !group.Icmp( "Teams" ) &&
						( !key.Icmp( "team1" ) || !key.Icmp( "team2" ) ) ) {
				idStr &name = sides[ key[ 4 ] - '1' ].name;
				if ( !name.IsEmpty( ) || !SiegeName( value ) ) {
					return false;
				}
				name = value;
			} else if ( objective ) {
				if ( !saga && !key.Icmp( "mapicon" ) ) {
					objective->mapIcon = value;
				} else if ( !saga && !key.Icmp( "donemapicon" ) ) {
					objective->doneMapIcon = value;
				} else if ( !saga && !key.Icmp( "litmapicon" ) ) {
					objective->litMapIcon = value;
				} else if ( !saga && !key.Icmp( "mappos" ) ) {
					objective->mapPos = value;
				} else if ( !saga && !key.Icmp( "objdesc" ) ) {
					objective->description = value;
				} else if ( !saga && !key.Icmp( "objgfx" ) ) {
					objective->graphic = value;
				} else if ( !key.Icmp( saga ? "message_imperial" : "message_team1" ) ||
							!key.Icmp( saga ? "message_rebel" : "message_team2" ) ) {
					const int index = !key.Icmp( saga ? "message_imperial" : "message_team1" ) ? 0 : 1;
					if ( !ReadMissionCue( objective->message[ index ], value, saga ) ) {
						return false;
					}
				} else if ( !key.Icmp( saga ? "sound_imperial" : "sound_team1" ) ) {
					objective->sound[ 0 ] = value;
				} else if ( !key.Icmp( saga ? "sound_rebel" : "sound_team2" ) ) {
					objective->sound[ 1 ] = value;
				} else if ( !key.Icmp( "target" ) ) {
					if ( !SiegeName( value ) ) {
						return false;
					}
					objective->target = value;
				} else if ( !key.Icmp( "final" ) ) {
					if ( value != "-1" && value != "0" && value != "1" ) {
						return false;
					}
					objective->final = atoi( value );
				}
			} else if ( side ) {
				if ( !saga && !key.Icmp( "briefing" ) ) {
					// CG_SiegeBriefingDisplay checks the key before opening the objective screen.
					side->hasBriefing = true;
				} else if ( !saga && !key.Icmp( "teamicon" ) ) {
					side->teamIcon = value;
				} else if ( !key.Icmp( "wonround" ) || !key.Icmp( "lostround" ) ) {
					if ( !ReadMissionCue( side->roundMessage[ !key.Icmp( "wonround" ) ? 0 : 1 ], value, saga ) ) {
						return false;
					}
				} else if ( !key.Icmp( "roundover_sound_wewon" ) ) {
					side->roundSound[ 0 ] = value;
				} else if ( !key.Icmp( "roundover_sound_welost" ) ) {
					side->roundSound[ 1 ] = value;
				} else if ( !key.Icmp( "attackers" ) ) {
					side->attackers = atoi( value );
				} else if ( !saga && ( !key.Icmp( "UseTeam" ) || !key.Icmp( "roundover_target" ) ) ) {
					if ( !SiegeName( value ) ) {
						return false;
					}
					if ( !key.Icmp( "UseTeam" ) ) {
						side->theme = value;
					} else {
						side->roundTarget = value;
					}
				} else if ( ( !saga && !key.Icmp( "Timed" ) && !SiegeNumber( value, side->timed ) ) ||
							( !key.Icmp( "RequiredObjectives" ) && !SiegeNumber( value, side->required ) ) ) {
					return false;
				}
			}
		}
		if ( depth || lexer.HadError( ) || sides[ 0 ].name.IsEmpty( ) || sides[ 1 ].name.IsEmpty( ) ||
			 !sides[ 0 ].name.Icmp( sides[ 1 ].name ) ) {
			return false;
		}
	}
	for ( int i = 0; i < 2; ++i ) {
		if ( !saga && ( !sides[ i ].present || sides[ i ].theme.IsEmpty( ) ) ) {
			return false;
		}
	}
	arena.sides[ 0 ] = sides[ 0 ];
	arena.sides[ 1 ] = sides[ 1 ];
	if ( !saga ) {
		arena.mapGraphic = mapGraphic;
	}
	arena.preroundState	   = preround;
	arena.roundBeginTarget = roundBegin;
	return true;
}

bool ReadSiege( const char *text, int length, arena_t &arena ) {
	return arena.siege && ReadMissionGroups( text, length, arena, false );
}

bool ReadSaga( const char *text, int length, arena_t &arena ) {
	return arena.saga && length < 8192 && ReadMissionGroups( text, length, arena, true );
}

bool BindSiegeClasses( arena_t &arena, const idList<siegeTeam_t> &teams, const idList<siegeClass_t> &classes ) {
	// Match BG_SiegeSetTeamTheme and BG_SiegeFindClassByName by name,
	// not by file stem. Resolve both sides before changing the arena.
	const siegeClass_t *resolved[ 2 ][ 16 ] = { };
	const siegeTeam_t  *themes[ 2 ]			= { };
	for ( int i = 0; i < 2; ++i ) {
		const idStr		  &theme = arena.sides[ i ].theme;
		const siegeTeam_t *team	 = NULL;
		for ( int j = 0; j < teams.Num( ); ++j ) {
			if ( !teams[ j ].name.Icmp( theme ) ) {
				if ( team ) {
					return false;
				}
				team = &teams[ j ];
			}
		}
		if ( theme.IsEmpty( ) || !team || team->count < 1 || team->count > 16 ) {
			return false;
		}
		themes[ i ] = team;
		for ( int slot = 0; slot < team->count; ++slot ) {
			const idStr &name = team->classes[ slot ];
			for ( int j = 0; j < classes.Num( ); ++j ) {
				if ( !classes[ j ].name.Icmp( name ) ) {
					if ( resolved[ i ][ slot ] ) {
						return false;
					}
					resolved[ i ][ slot ] = &classes[ j ];
				}
			}
			if ( name.IsEmpty( ) || !resolved[ i ][ slot ] ) {
				return false;
			}
		}
	}
	for ( int i = 0; i < 2; ++i ) {
		siegeSide_t &side = arena.sides[ i ];
		// CG_InitSiege overwrites the per-map ally shader with the
		// selected theme's value, even when that value is empty.
		side.friendlyShader = themes[ i ]->friendlyShader;
		side.classCount	  = 0;
		for ( int slot = 0; slot < 16; ++slot ) {
			if ( resolved[ i ][ slot ] ) {
				side.classes[ slot ] = *resolved[ i ][ slot ];
				// The shield converter distinguishes global class zero from a team's first slot.
				side.classes[ slot ].index = int( resolved[ i ][ slot ] - classes.Ptr( ) );
				++side.classCount;
			} else {
				side.classes[ slot ] = siegeClass_t( );
			}
		}
	}
	return true;
}

bool ReadBotRoute( const char *text, int length, arena_t &arena ) {
	idLexer lexer( arenaLexerFlags );
	if ( length <= 0 || length >= 524288 || memchr( text, 0, length ) ||
		 !lexer.LoadMemory( text, length, "botroutes" ) ) {
		return false;
	}
	int levelFlags = 0;
	if ( lexer.CheckTokenString( "levelflags" ) && !ReadUnsigned( lexer, levelFlags ) ) {
		return false;
	}
	idStr	entities;
	int		count	= 0;
	int		highest = -1;
	idToken peek;
	while ( lexer.ReadToken( &peek ) ) {
		lexer.UnreadToken( &peek );
		int	  index;
		int	  flags;
		idStr weight;
		idStr xyz[ 3 ];
		if ( count >= 4096 || !ReadUnsigned( lexer, index ) || index != count || !ReadUnsigned( lexer, flags ) ||
			 !ReadDecimal( lexer, weight ) || !lexer.CheckTokenString( "(" ) || !ReadDecimal( lexer, xyz[ 0 ] ) ||
			 !ReadDecimal( lexer, xyz[ 1 ] ) || !ReadDecimal( lexer, xyz[ 2 ] ) || !lexer.CheckTokenString( ")" ) ||
			 !lexer.CheckTokenString( "{" ) ) {
			return false;
		}
		entities += va( "{\n\"classname\" \"bot_waypoint\"\n\"name\" \"wp_%d\"\n\"origin\" \"%s %s %s\"\n"
						"\"flags\" \"%d\"\n\"weight\" \"%s\"\n",
						index, xyz[ 0 ].c_str( ), xyz[ 1 ].c_str( ), xyz[ 2 ].c_str( ), flags, weight.c_str( ) );
		idStr shortcuts;
		int	  slot = 0;
		while ( !lexer.CheckTokenString( "}" ) ) {
			int target;
			if ( slot >= 32 || !ReadUnsigned( lexer, target ) ) {
				return false;
			}
			slot++;
			highest = Max( highest, target );
			shortcuts += va( "\"target%d\" \"wp_%d\"\n", slot, target );
			if ( lexer.CheckTokenString( "-" ) ) {
				int jump;
				if ( !ReadUnsigned( lexer, jump ) ) {
					return false;
				}
				// Both LoadPathData implementations consume the suffix but
				// disable that shortcut with the FJSR marker, even for -0.
				shortcuts += va( "\"forceJump%d\" \"999\"\n", slot );
			}
		}
		// Preserve the compiled trail length only while both endpoints
		// and the ordered link still match the imported route.
		idStr distance;
		if ( !ReadDecimal( lexer, distance ) ) {
			return false;
		}
		entities += va( "\"sourceOrigin\" \"%s %s %s\"\n", xyz[ 0 ].c_str( ), xyz[ 1 ].c_str( ), xyz[ 2 ].c_str( ) );
		count++;
		if ( lexer.ReadToken( &peek ) ) {
			lexer.UnreadToken( &peek );
			entities += va( "\"sourceTarget\" \"wp_%d\"\n\"disttonext\" \"%s\"\n", count, distance.c_str( ) );
			entities += va( "\"target\" \"wp_%d\"\n", count );
		}
		entities += shortcuts;
		entities += "}\n";
	}
	if ( lexer.HadError( ) || !count || highest >= count ) {
		return false;
	}
	arena.entities	 = entities;
	arena.pointCount = count;
	arena.levelFlags = levelFlags;
	return true;
}
} // namespace q3converter
