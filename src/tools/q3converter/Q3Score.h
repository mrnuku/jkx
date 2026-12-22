#pragma once

#include "../../idlib/Lexer.h"
#include "../../idlib/containers/List.h"

namespace q3converter {
struct scoreProfile_t {
	idStr folder;
	idStr tracks[ 2 ];
	idStr bossFolder;
	idStr boss;
};

inline bool ScoreIdentifier( const idStr &token, idStr &name ) {
	name = token;
	name.ToLower( );
	if ( name.IsEmpty( ) || name.Length( ) > 63 ) {
		return false;
	}
	for ( int i = 0; i < name.Length( ); ++i ) {
		const char ch = name[ i ];
		if ( !( ch >= 'a' && ch <= 'z' ) && !( ch >= '0' && ch <= '9' ) && ch != '_' ) {
			return false;
		}
	}
	return true;
}

inline bool ReadScoreGroup( idLexer &lexer, const char *name ) {
	idToken key;
	idToken value;
	while ( lexer.ReadToken( &key ) && key != "}" && lexer.ReadToken( &value ) && value != "}" ) {
		if ( value != "{" ) {
			continue;
		}
		if ( key.Icmp( name ) == 0 ) {
			return true;
		}
		if ( !lexer.SkipBracedSection( false ) ) {
			return false;
		}
	}
	return false;
}

inline bool OpenScoreMetadata( idLexer &lexer, const idList<unsigned char> &bytes ) {
	if ( bytes.Num( ) < 2 || bytes[ bytes.Num( ) - 1 ] != 0 || memchr( bytes.Ptr( ), 0, bytes.Num( ) - 1 ) ) {
		return false;
	}
	lexer.SetFlags( LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, "ext_data/dms.dat" ) ) {
		return false;
	}
	// GenericParser2 builds the tree before lookup. A valid level at the
	// front must not mask a truncated enclosing or subsequent group.
	idToken token;
	while ( lexer.ReadToken( &token ) ) {
		if ( token.type == TT_PUNCTUATION &&
			 ( token == "}" || ( token == "{" && !lexer.SkipBracedSection( false ) ) ) ) {
			return false;
		}
	}
	lexer.Reset( );
	return !lexer.HadError( );
}

inline bool HasScoreMap( const idList<unsigned char> &bytes, const char *map ) {
	idLexer lexer;
	idStr	name;
	return map && ScoreIdentifier( map, name ) && OpenScoreMetadata( lexer, bytes ) &&
		   ReadScoreGroup( lexer, "levelmusic" ) && ReadScoreGroup( lexer, name ) && !lexer.HadError( );
}

struct scoreGroup_t {
	idStr uses;
	idStr explore;
	idStr action;
	idStr boss;
	idStr useBoss;
};

inline bool ReadScoreLevel( const idList<unsigned char> &bytes, const idStr &name, scoreGroup_t &group,
							bool bossOnly = false ) {
	idLexer lexer;
	if ( !OpenScoreMetadata( lexer, bytes ) || !ReadScoreGroup( lexer, "levelmusic" ) ||
		 !ReadScoreGroup( lexer, name ) ) {
		return false;
	}
	idToken key;
	idToken value;
	while ( lexer.ReadToken( &key ) && key != "}" ) {
		if ( key == "{" || !lexer.ReadToken( &value ) || value == "}" ) {
			return false;
		}
		if ( value == "{" ) {
			if ( !lexer.SkipBracedSection( false ) ) {
				return false;
			}
			continue;
		}
		// FindPair returns the first uses alias and the first boss in a
		// donor. Local tracks are assigned in order by the GetPairs loop.
		if ( bossOnly ) {
			if ( !key.Icmp( "boss" ) && group.boss.IsEmpty( ) && !ScoreIdentifier( value, group.boss ) ) {
				return false;
			}
			continue;
		}
		if ( !key.Icmp( "uses" ) ) {
			if ( group.uses.IsEmpty( ) && !ScoreIdentifier( value, group.uses ) ) {
				return false;
			}
			continue;
		}
		if ( !value.Icmp( "placeholder" ) ) {
			continue;
		}
		idStr *field;
		if ( !key.Icmp( "explore" ) ) {
			field = &group.explore;
		} else if ( !key.Icmp( "action" ) ) {
			field = &group.action;
		} else if ( !key.Icmp( "boss" ) ) {
			field = &group.boss;
		} else if ( !key.Icmp( "useboss" ) ) {
			field = &group.useBoss;
		} else {
			// Raven forces music/death_music.mp3 regardless of the level's death key.
			continue;
		}
		if ( !ScoreIdentifier( value, *field ) ) {
			return false;
		}
	}
	return key == "}" && !lexer.HadError( );
}

inline bool ReadScoreMap( const idList<unsigned char> &bytes, const char *map, scoreProfile_t &profile ) {
	idStr folder;
	if ( !map || !ScoreIdentifier( map, folder ) ) {
		return false;
	}
	// Raven snd_music.cpp follows uses before looking up any tracks. The
	// tenth redirection fails the sanity limit, including cyclic aliases.
	for ( int depth = 0; depth < 10; ++depth ) {
		scoreGroup_t group;
		if ( !ReadScoreLevel( bytes, folder, group ) ) {
			return false;
		}
		if ( !group.uses.IsEmpty( ) ) {
			folder = group.uses;
			continue;
		}
		if ( group.explore.IsEmpty( ) || group.action.IsEmpty( ) ) {
			return false;
		}
		scoreProfile_t result;
		result.folder	   = folder;
		result.tracks[ 0 ] = group.explore;
		result.tracks[ 1 ] = group.action;
		result.bossFolder  = folder;
		result.boss		   = group.boss;
		if ( !group.useBoss.IsEmpty( ) ) {
			// useboss reads a direct boss entry. Only this file changes
			// directory, and the donor's own uses chain isn't followed.
			scoreGroup_t donor;
			if ( !ReadScoreLevel( bytes, group.useBoss, donor, true ) || donor.boss.IsEmpty( ) ) {
				return false;
			}
			result.bossFolder = group.useBoss;
			result.boss		  = donor.boss;
		}
		profile = result;
		return true;
	}
	return false;
}

struct scoreExit_t {
	idStr		cue;
	idStr		marker;
	idList<int> times;
};

struct scoreTrack_t {
	idDict				entries;
	idList<scoreExit_t> exits;
};

inline bool ScoreMilliseconds( idToken &value, int &time ) {
	if ( value.type != TT_NUMBER ) {
		return false;
	}
	const double seconds = value.GetDoubleValue( );
	if ( !( seconds >= 0 && seconds <= 600 ) ) {
		return false;
	}
	time = int( seconds * 1000.0 + 0.5 );
	return true;
}

inline bool ReadScoreTimes( idLexer &lexer, idDict &times, scoreExit_t *exit ) {
	idToken key;
	idToken value;
	while ( lexer.ReadToken( &key ) ) {
		if ( key == "}" ) {
			return !lexer.HadError( );
		}
		if ( !lexer.ReadToken( &value ) ) {
			return false;
		}
		if ( exit != NULL && key.Icmp( "nextfile" ) == 0 ) {
			if ( !exit->cue.IsEmpty( ) || !ScoreIdentifier( value, exit->cue ) ) {
				return false;
			}
		} else if ( exit != NULL && key.Icmp( "nextmark" ) == 0 ) {
			if ( !exit->marker.IsEmpty( ) || !ScoreIdentifier( value, exit->marker ) ) {
				return false;
			}
		} else {
			const char *prefix		 = exit != NULL ? "time" : "marker";
			const int	prefixLength = int( strlen( prefix ) );
			idStr		name;
			int			milliseconds;
			if ( !ScoreIdentifier( key, name ) || name.Icmpn( prefix, prefixLength ) != 0 ||
				 name.Length( ) <= prefixLength || !ScoreMilliseconds( value, milliseconds ) ||
				 times.FindKey( name ) != NULL || times.GetNumKeyVals( ) >= ( exit != NULL ? 128 : 16 ) ) {
				return false;
			}
			for ( int i = prefixLength; i < name.Length( ); ++i ) {
				if ( name[ i ] < '0' || name[ i ] > '9' ) {
					return false;
				}
			}
			times.SetInt( name, milliseconds );
		}
	}
	return false;
}

inline bool ReadScoreTrack( const idList<unsigned char> &bytes, const char *name, scoreTrack_t &track ) {
	idLexer lexer;
	if ( !OpenScoreMetadata( lexer, bytes ) || !ReadScoreGroup( lexer, "musicfiles" ) ||
		 !ReadScoreGroup( lexer, name ) ) {
		return false;
	}
	bool	haveEntries = false;
	idToken key;
	while ( lexer.ReadToken( &key ) ) {
		if ( key == "}" ) {
			return !lexer.HadError( ) && track.exits.Num( ) > 0;
		}
		idToken value;
		if ( key == "{" || !lexer.ReadToken( &value ) || value == "}" ) {
			return false;
		}
		if ( value != "{" ) {
			continue;
		}
		if ( key.Icmp( "entry" ) == 0 ) {
			if ( haveEntries ? !lexer.SkipBracedSection( false ) : !ReadScoreTimes( lexer, track.entries, NULL ) ) {
				return false;
			}
			haveEntries = true;
		} else if ( key.Icmp( "exit" ) == 0 ) {
			scoreExit_t exit;
			idDict		times;
			if ( track.exits.Num( ) >= 4 || !ReadScoreTimes( lexer, times, &exit ) || exit.cue.IsEmpty( ) ||
				 times.GetNumKeyVals( ) == 0 ) {
				return false;
			}
			for ( int i = 0; i < times.GetNumKeyVals( ); ++i ) {
				exit.times.Append( times.GetInt( times.GetKeyVal( i )->GetKey( ) ) );
			}
			track.exits.Append( exit );
		} else if ( !lexer.SkipBracedSection( false ) ) {
			return false;
		}
	}
	return false;
}

} // namespace q3converter
