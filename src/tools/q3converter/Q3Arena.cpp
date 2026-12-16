#include "Q3Arena.h"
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

bool ReadArena( const char *text, int length, const char *stem, arena_t &arena ) {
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
		if ( map.Icmp( stem ) ) {
			continue;
		}
		if ( !arena.longName.IsEmpty( ) || name.IsEmpty( ) || strpbrk( name.c_str( ), "\"\\\r\n" ) ) {
			return false;
		}
		arena.longName = name;
		idLexer modes( arenaLexerFlags );
		if ( !modes.LoadMemory( type.c_str( ), type.Length( ), "arena type" ) ) {
			return false;
		}
		idToken mode;
		while ( modes.ReadToken( &mode ) ) {
			arena.deathmatch |= !mode.Icmp( "ffa" );
			arena.duel |= !mode.Icmp( "duel" );
			arena.team |= !mode.Icmp( "team" );
			arena.ctf |= !mode.Icmp( "ctf" );
			arena.siege |= !mode.Icmp( "siege" );
		}
		if ( modes.HadError( ) ) {
			return false;
		}
	}
	return !lexer.HadError( );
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

// The Teams block names both localized side groups. Resolve it before interpreting either group.
bool ReadSiege( const char *text, int length, arena_t &arena ) {
	if ( !arena.siege || !text || length <= 0 || length > 65536 || memchr( text, 0, length ) ) {
		return false;
	}
	// idLexer reads up to a terminating NUL, even for a shorter input span.
	idList<char> input;
	input.SetNum( length + 1 );
	memcpy( input.Ptr( ), text, length );
	input[ length ] = 0;
	siegeSide_t sides[ 2 ];
	for ( int pass = 0; pass < 2; ++pass ) {
		idLexer lexer( arenaLexerFlags | LEXFL_ONLYSTRINGS | LEXFL_ALLOWPATHNAMES );
		if ( !lexer.LoadMemory( input.Ptr( ), length, "siege" ) ) {
			return false;
		}
		idToken			  key;
		idToken			  value;
		idStr			  group;
		int				  depth		= 0;
		siegeSide_t		 *side		= NULL;
		siegeObjective_t *objective = NULL;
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
				if ( ++depth > 2 ) {
					return false;
				}
				if ( depth == 1 ) {
					group = key;
					if ( pass ) {
						for ( siegeSide_t &candidate : sides ) {
							if ( !candidate.name.Icmp( group ) ) {
								if ( candidate.present ) {
									return false;
								}
								side		  = &candidate;
								side->present = true;
							}
						}
					}
				} else if ( side ) {
					int index;
					if ( key.Icmpn( "Objective", 9 ) || !SiegeNumber( key.c_str( ) + 9, index ) || index < 1 ||
						 index > 16 || side->objectives[ index - 1 ].present ) {
						return false;
					}
					objective		   = &side->objectives[ index - 1 ];
					objective->present = true;
				}
				continue;
			}
			if ( !pass && depth == 1 && !group.Icmp( "Teams" ) && ( !key.Icmp( "team1" ) || !key.Icmp( "team2" ) ) ) {
				idStr &name = sides[ key[ 4 ] - '1' ].name;
				if ( !name.IsEmpty( ) || !SiegeName( value ) ) {
					return false;
				}
				name = value;
			} else if ( objective ) {
				if ( !key.Icmp( "target" ) ) {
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
				if ( !key.Icmp( "UseTeam" ) || !key.Icmp( "roundover_target" ) ) {
					if ( !SiegeName( value ) ) {
						return false;
					}
					if ( !key.Icmp( "UseTeam" ) ) {
						side->theme = value;
					} else {
						side->roundTarget = value;
					}
				} else if ( ( !key.Icmp( "Timed" ) && !SiegeNumber( value, side->timed ) ) ||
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
		if ( !sides[ i ].present || sides[ i ].theme.IsEmpty( ) ) {
			return false;
		}
	}
	arena.sides[ 0 ] = sides[ 0 ];
	arena.sides[ 1 ] = sides[ 1 ];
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
				shortcuts += va( "\"forceJump%d\" \"%d\"\n", slot, jump );
			}
		}
		// Distances are recomputed from editable coordinates by the server.
		idStr distance;
		if ( !ReadDecimal( lexer, distance ) ) {
			return false;
		}
		count++;
		if ( lexer.ReadToken( &peek ) ) {
			lexer.UnreadToken( &peek );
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
