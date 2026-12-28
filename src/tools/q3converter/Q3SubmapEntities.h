// Copyright (C) 2026 JKX
#pragma once

#include "Q3Entities.h"
#include "Q3SubmapVariant.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace q3converter {
namespace submap {
constexpr int MAX_BYTES = 4 * 1024 * 1024 - 1; // RBSP entity lump includes the terminator.

// CM_LoadSubBSP limits distinct models, not the number of placements.
// Each campaign invocation keeps its own entity cursor across child spawns.
class instanceStack_t {
public:
	explicit instanceStack_t( int count ) {
		frames[ 0 ] = { 0, count, -1 };
	}

	int Next( ) {
		while ( depth >= 0 ) {
			frame_t &frame = frames[ depth ];
			if ( frame.next < frame.end ) {
				return frame.next++;
			}
			--depth;
		}
		return -1;
	}

	bool Enter( int archive, int entry, int first ) {
		if ( depth < 0 || depth >= MAX_SUBMAP_FILES ) {
			return false;
		}
		int model = 0;
		while ( model < numModels && ( models[ model ].archive != archive || models[ model ].entry != entry ) ) {
			++model;
		}
		if ( model == MAX_SUBMAP_FILES ) {
			return false;
		}
		if ( model == numModels ) {
			models[ numModels++ ] = { archive, entry };
		}
		for ( int i = 1; i <= depth; ++i ) {
			if ( frames[ i ].model == model ) {
				return false;
			}
		}
		frames[ ++depth ] = { first, first, model };
		return true;
	}

	void SetEnd( int count ) {
		frames[ depth ].end = count;
	}

private:
	static constexpr int MAX_SUBMAP_FILES = 32;

	struct model_t {
		int archive;
		int entry;
	};

	struct frame_t {
		int next;
		int end;
		int model;
	};

	model_t models[ MAX_SUBMAP_FILES ];
	frame_t frames[ MAX_SUBMAP_FILES + 1 ];
	int		numModels = 0;
	int		depth	  = 0;
};

enum class spawnFilter_t {
	KEEP,
	SKIP,
	SKILL,
	MODE,
	INVALID
};

struct arenaModes_t {
	bool deathmatch;
	bool duel;
	bool team;
	bool ctf;
	bool siege;
	bool holocron	= false;
	bool jediMaster = false;
};

inline spawnFilter_t ArenaFilter( const entityView_t &entities, int index, const arenaModes_t &modes,
								  variant_t selected = DEFAULT_WORLD ) {
	// G_SpawnGEntityFromSpawnVars checks team restrictions before G_CallSpawn.
	// An excluded misc_bsp consumes neither an instance number nor a model.
	const entityString_t *notTeam  = entities.Find( index, "notteam" );
	const entityString_t *notFree  = entities.Find( index, "notfree" );
	const entityString_t *gametype = entities.Find( index, "gametype" );
	char				  token[ 1024 ];
	if ( notTeam && !entities.CopyString( *notTeam, token, sizeof( token ) ) ) {
		return spawnFilter_t::INVALID;
	}
	const bool denyTeam = notTeam && atoi( token ) != 0;
	if ( notFree && !entities.CopyString( *notFree, token, sizeof( token ) ) ) {
		return spawnFilter_t::INVALID;
	}
	const bool denyFree = notFree && atoi( token ) != 0;
	if ( gametype && !entities.CopyString( *gametype, token, sizeof( token ) ) ) {
		return spawnFilter_t::INVALID;
	}

	// Q4's Duel map entry also serves Power Duel. Preserve the retail
	// case-sensitive substring test, including "duel" inside "powerduel".
	struct mode_t {
		const char *name;
		bool		enabled;
		bool		denied;
	};

	// Holocron and Jedi Master share the native DM session but have distinct
	// game names in G_SpawnGEntityFromSpawnVars and both honor notfree.
	const mode_t supported[] = { { "ffa", modes.deathmatch, denyFree },		   { "holocron", modes.holocron, denyFree },
								 { "jedimaster", modes.jediMaster, denyFree }, { "duel", modes.duel, denyFree },
								 { "powerduel", modes.duel, denyFree },		   { "team", modes.team, denyTeam },
								 { "siege", modes.siege, denyTeam },		   { "ctf", modes.ctf, denyTeam } };
	bool		 keep		 = false;
	bool		 skip		 = false;
	for ( int i = 0; i < int( sizeof( supported ) / sizeof( supported[ 0 ] ) ); ++i ) {
		if ( selected != DEFAULT_WORLD && selected != FREE + i ) {
			continue;
		}
		const mode_t &mode = supported[ i ];
		if ( !mode.enabled ) {
			continue;
		}
		if ( mode.denied || ( gametype && !strstr( token, mode.name ) ) ) {
			skip = true;
		} else {
			keep = true;
		}
	}
	if ( !keep ) {
		return skip ? spawnFilter_t::SKIP : spawnFilter_t::INVALID;
	}
	return skip ? spawnFilter_t::MODE : spawnFilter_t::KEEP;
}

inline spawnFilter_t CampaignFilter( const entityView_t &entities, int index, bool instance,
									 variant_t selected = DEFAULT_WORLD ) {
	const entityString_t *notSingle = entities.Find( index, "notsingle" );
	if ( notSingle ) {
		char token[ 1024 ];
		if ( !entities.CopyString( *notSingle, token, sizeof( token ) ) ) {
			return spawnFilter_t::INVALID;
		}
		if ( atoi( token ) != 0 ) {
			return spawnFilter_t::SKIP;
		}
	}
	// G_SpawnSubBSPGEntityFromSpawnVars rejects excluded children before
	// G_CallSpawn can change the active inline model offset. Ordinary entities
	// retain their difficulty flags for runtime selection.
	// G_ParseField writes the integer on every occurrence, unlike the
	// first-match G_SpawnInt("notsingle") lookup above.
	const entityString_t *field		 = entities.LastField( index, "spawnflags" );
	char				  text[ 64 ] = { };
	if ( field && !entities.CopyString( *field, text, sizeof( text ) ) ) {
		return spawnFilter_t::INVALID;
	}
	const long long flags = strtoll( text, NULL, 10 );
	if ( flags < -2147483648LL || flags > 2147483647LL ) {
		return spawnFilter_t::INVALID;
	}
	const int allSkills = 7 << 8;
	const int excluded	= int( flags ) & allSkills;
	if ( excluded == allSkills ) {
		return spawnFilter_t::SKIP;
	}
	if ( instance && excluded ) {
		if ( selected >= EASY && selected <= HARD ) {
			return ( excluded & ( 256 << ( selected - EASY ) ) ) ? spawnFilter_t::SKIP : spawnFilter_t::KEEP;
		}
		return spawnFilter_t::SKILL;
	}
	return spawnFilter_t::KEEP;
}

struct expansion_t {
	variant_t selected = DEFAULT_WORLD;
	int		  variants = 0;

	spawnFilter_t Select( const entityView_t &entities, int index, const arenaModes_t *modes ) {
		if ( selected != DEFAULT_WORLD ) {
			return modes ? ArenaFilter( entities, index, *modes, selected )
						 : CampaignFilter( entities, index, true, selected );
		}
		const spawnFilter_t filter =
			modes ? ArenaFilter( entities, index, *modes ) : CampaignFilter( entities, index, true );
		if ( filter == spawnFilter_t::SKILL || filter == spawnFilter_t::MODE ) {
			// Materialize each supported choice before dmap. Filtering after
			// merge would leave the skipped child's planes in the world.
			for ( int i = modes ? FREE : EASY; i < ( modes ? COUNT : FREE ); ++i ) {
				if ( !modes || ArenaFilter( entities, index, *modes, variant_t( i ) ) != spawnFilter_t::INVALID ) {
					if ( selected == DEFAULT_WORLD ) {
						selected = variant_t( i );
					} else {
						variants |= 1 << i;
					}
				}
			}
			return selected == DEFAULT_WORLD ? spawnFilter_t::INVALID : Select( entities, index, modes );
		}
		return filter;
	}
};

template<class output_t> inline bool Text( output_t &out, const char *data, int length ) {
	if ( length < 0 || out.Length( ) > MAX_BYTES - length ) {
		return false;
	}
	out.Append( data, length );
	return true;
}

template<class output_t>
inline bool Pair( output_t &out, const char *key, int keyBytes, const char *value, int valueBytes ) {
	// Entity-lump tokens are spans, not C strings. Preserve literal backslashes
	// and whitespace and never turn a bare quote into a second spawn field.
	return !memchr( key, '"', keyBytes ) && !memchr( value, '"', valueBytes ) && Text( out, "\"", 1 ) &&
		   Text( out, key, keyBytes ) && Text( out, "\" \"", 3 ) && Text( out, value, valueBytes ) &&
		   Text( out, "\"\n", 2 );
}

template<class output_t> inline bool Field( output_t &out, const char *key, const char *value ) {
	return Pair( out, key, int( strlen( key ) ), value, int( strlen( value ) ) );
}

inline unsigned Alias( const entityView_t &child, const entityString_t &key ) {
	// HandleEntityAdjustment does not prefix secondary targets, team or script names.
	static const char *const names[] = { "targetname", "target", "killtarget", "brushparent",
										 "brushchild", "enemy",	 "ICARUSname" };
	unsigned				 bit	 = 1;
	for ( const char *name : names ) {
		if ( child.Equal( key, name ) ) {
			return bit;
		}
		bit <<= 1;
	}
	return 0;
}

inline int InlineModel( const char *value, int length, int firstModel, int childModels ) {
	int model = 0;
	for ( int i = 1; i < length; ++i ) {
		const int digit = value[ i ] - '0';
		if ( digit < 0 || digit > 9 || model > ( INT32_MAX - digit ) / 10 ) {
			return -1;
		}
		model = model * 10 + digit;
	}
	if ( !model || ( childModels && model >= childModels ) || model - 1 > INT32_MAX - firstModel ) {
		return -1;
	}
	return firstModel + ( model - 1 );
}

// G_ParseField writes the entity in source order. The scalar angle field
// replaces the entire angle vector, including any earlier pitch and roll.
inline bool Placement( const entityView_t &view, int index, float pos[ 3 ], float angles[ 3 ], bool &vectorAngles ) {
	const entityString_t *origin   = view.LastField( index, "origin" );
	const entityString_t *rotation = view.LastField( index, "angles", "angle" );
	vectorAngles				   = rotation && rotation == view.LastField( index, "angles" );
	if ( origin && !view.FieldNumbers( *origin, pos, 3 ) ) {
		return false;
	}
	if ( !rotation ) {
		return true;
	}
	if ( vectorAngles ) {
		return view.FieldNumbers( *rotation, angles, 3 );
	}
	angles[ 0 ] = angles[ 2 ] = 0;
	return view.FieldNumbers( *rotation, angles + 1, 1 );
}

template<class output_t>
inline bool Transform( const entityView_t &child, int index, const float offset[ 3 ], float yaw, bool arena,
					   output_t &out ) {
	float pos[ 3 ]	   = { };
	float angles[ 3 ]  = { };
	bool  found		   = false;
	bool  vectorAngles = false;
	if ( !Placement( child, index, pos, angles, vectorAngles ) ) {
		return false;
	}
	// Campaign G_SpawnSubBSPGEntityFromSpawnVars adds both offsets directly.
	// OpenJK MP rotates the child first and rounds the resulting spawn fields
	// to whole units for the VM's string parser.
	// MP AddSpawnField adjusts only the first matching spawn variable
	// before G_ParseField. A later assignment bypasses the adjustment.
	const bool			  adjustPos = !arena || child.LastField( index, "origin" ) == child.Find( index, "origin" );
	const entityString_t *adjusted	= child.Find( index, "angles" );
	if ( !adjusted ) {
		adjusted = child.Find( index, "angle" );
	}
	const bool adjustYaw = !arena || child.LastField( index, "angles", "angle" ) == adjusted;
	if ( arena && adjustPos ) {
		const float	 rotation = yaw * 0.017453292519943295769236907684886f;
		const double c		  = cos( double( rotation ) );
		const double s		  = sin( double( rotation ) );
		const float	 x		  = pos[ 0 ];
		pos[ 0 ]			  = float( x * c - pos[ 1 ] * s );
		pos[ 1 ]			  = float( x * s + pos[ 1 ] * c );
	}
	for ( int i = 0; i < 3; ++i ) {
		pos[ i ] += adjustPos ? offset[ i ] : 0.0f;
		if ( !bspView_t::FloatIsFinite( pos[ i ] ) ) {
			return false;
		}
	}
	angles[ 1 ] += adjustYaw ? yaw : 0.0f;
	const entityString_t *type = child.LastField( index, "classname" );
	if ( !arena && type && child.Equal( *type, "misc_bsp" ) ) {
		// SP_misc_bsp reads a nonzero scalar angle again after G_SpawnSubBSP
		// has applied the parent's yaw. Vector angles keep the inherited yaw.
		float overrideYaw = 0;
		if ( !child.Scalar( index, "angle", overrideYaw, found ) ) {
			return false;
		}
		if ( overrideYaw != 0 ) {
			angles[ 1 ] = overrideYaw;
		}
	}
	if ( !bspView_t::FloatIsFinite( angles[ 1 ] ) ) {
		return false;
	}
	if ( arena && adjustYaw ) {
		angles[ 1 ] = float( fmod( angles[ 1 ], 360.0 ) );
	}
	char		text[ 160 ];
	const char *rounded = "%.0f %.0f %.0f";
	const char *exact	= "%.9g %.9g %.9g";
	idStr::snPrintf( text, sizeof( text ), arena && adjustPos ? rounded : exact, pos[ 0 ], pos[ 1 ], pos[ 2 ] );
	if ( !Field( out, "origin", text ) ) {
		return false;
	}
	if ( !arena && type && child.Equal( *type, "fx_runner" ) ) {
		// Academy SP_fx_runner calls G_SpawnAngleHack after the submap offsets
		// are applied. It rereads the first scalar yaw verbatim, or faces up
		// when absent. A generated angle would defeat that default.
		const entityString_t *angle = child.Find( index, "angle" );
		return !angle || Pair( out, "angle", 5, child.StringData( *angle ), angle->length );
	}
	if ( vectorAngles ) {
		idStr::snPrintf( text, sizeof( text ), arena && adjustYaw ? rounded : exact, angles[ 0 ], angles[ 1 ],
						 angles[ 2 ] );
	} else {
		idStr::snPrintf( text, sizeof( text ), arena && adjustYaw ? "%.0f" : "%.9g", angles[ 1 ] );
	}
	if ( !Field( out, vectorAngles ? "angles" : "angle", text ) ) {
		return false;
	}
	if ( arena ) {
		float direction[ 3 ] = { };
		if ( !child.Vector( index, "direction", direction, found ) ||
			 !bspView_t::FloatIsFinite( direction[ 1 ] + yaw ) ) {
			return false;
		}
		direction[ 1 ] = float( fmod( direction[ 1 ] + yaw, 360.0 ) );
		idStr::snPrintf( text, sizeof( text ), rounded, direction[ 0 ], direction[ 1 ], direction[ 2 ] );
		return Field( out, "direction", text );
	}
	return true;
}
}

template<class output_t>
inline bool AppendSubmapEntities( const entityView_t &child, const float origin[ 3 ], float yaw, bool arena,
								  int instance, const char *teamFilter, int firstModel, output_t &output,
								  int childModels = 0, int rootModels = 0, const submap::arenaModes_t *modes = NULL,
								  submap::variant_t selected = submap::DEFAULT_WORLD ) {
	const entityString_t *world = child.Find( 0, "classname" );
	if ( !world || !child.Equal( *world, "worldspawn" ) || !origin || !bspView_t::FloatIsFinite( yaw ) ||
		 ( arena && instance <= 0 ) || firstModel < 1 || childModels < 0 || output.Length( ) > submap::MAX_BYTES ) {
		return false;
	}
	char prefix[ 16 ];
	idStr::snPrintf( prefix, sizeof( prefix ), "%d-", instance );
	for ( int i = 1; i < child.Count( ); ++i ) {
		const entityString_t *type	 = child.LastField( i, "classname" );
		const bool			  nested = type && child.Equal( *type, "misc_bsp" );
		if ( !arena || modes ) {
			const submap::spawnFilter_t filter =
				arena ? submap::ArenaFilter( child, i, *modes, selected ) : submap::CampaignFilter( child, i, nested );
			if ( filter == submap::spawnFilter_t::INVALID ) {
				return false;
			}
			if ( filter == submap::spawnFilter_t::SKIP ) {
				continue;
			}
			// Nested SP instances select their own skill before registering their hulls.
		}
		if ( ( arena && nested ) || ( type && child.Equal( *type, "worldspawn" ) ) ) {
			return false;
		}
		const entityRecord_t &record = *child.Entity( i );
		if ( !submap::Text( output, "{\n", 2 ) ) {
			return false;
		}
		// G_ParseField writes the last assignment. Resolve it before rebasing
		// an inline model or forwarding skill and target fields to readers
		// which otherwise take the first match. In MP AddSpawnField still
		// prefixes only the first target, even when that value is superseded.
		const entityString_t *modelField = child.LastField( i, "model" );
		const entityString_t *flags		 = child.LastField( i, "spawnflags" );
		const entityString_t *target	 = child.LastField( i, "target" );
		const entityString_t *name		 = child.LastField( i, "targetname" );
		// SP reads the parsed fxFile. The arena handler asks G_SpawnString
		// directly, like both handlers do for delay, random and splash.
		const entityString_t *effect =
			!arena && type && child.Equal( *type, "fx_runner" ) ? child.LastField( i, "fxFile" ) : NULL;
		unsigned seenAliases = 0;
		for ( int j = 0; j < record.pairCount; ++j ) {
			const entityPair_t	 &pair = *child.Pair( i, j );
			const entityString_t &key  = pair.key;
			if ( ( child.Equal( key, "classname" ) && type != &pair.value ) || child.Equal( key, "origin" ) ||
				 child.Equal( key, "angle" ) || child.Equal( key, "angles" ) || child.Equal( key, "jkx_submap_team" ) ||
				 ( arena && ( child.Equal( key, "direction" ) || child.Equal( key, "BSPInstanceID" ) ) ) ) {
				continue;
			}
			const unsigned alias	   = arena ? submap::Alias( child, key ) : 0;
			const bool	   prefixAlias = alias && !( seenAliases & alias );
			seenAliases |= alias;
			if ( ( child.Equal( key, "target" ) && target != &pair.value ) ||
				 ( child.Equal( key, "targetname" ) && name != &pair.value ) ||
				 ( child.Equal( key, "spawnflags" ) && flags != &pair.value ) ||
				 ( child.Equal( key, "model" ) && modelField != &pair.value ) ||
				 ( effect && child.Equal( key, "fxFile" ) && effect != &pair.value ) ) {
				continue;
			}
			const char *value  = child.StringData( pair.value );
			int			length = pair.value.length;
			char		adjusted[ 64 ]; // Raven MAX_QPATH includes the instance prefix and terminator.
			if ( child.Equal( key, "model" ) && length && value[ 0 ] == '*' ) {
				const int model = submap::InlineModel( value, length, firstModel, childModels );
				if ( model < 0 ) {
					return false;
				}
				length = idStr::snPrintf( adjusted, sizeof( adjusted ), "*%d", model );
				value  = adjusted;
			} else if ( prefixAlias && !child.Equal( pair.value, "novalue" ) ) {
				const int prefixBytes = int( strlen( prefix ) );
				const int remaining	  = int( sizeof( adjusted ) ) - 1 - prefixBytes;
				if ( length > remaining ) {
					length = remaining;
				}
				memcpy( adjusted, prefix, prefixBytes );
				memcpy( adjusted + prefixBytes, value, length );
				length += prefixBytes;
				value = adjusted;
			}
			if ( !submap::Pair( output, child.StringData( key ), key.length, value, length ) ) {
				return false;
			}
		}
		if ( !submap::Transform( child, i, origin, yaw, arena, output ) ||
			 ( arena && ( !submap::Field( output, "BSPInstanceID", prefix ) ||
						  !submap::Field( output, "jkx_submap_team", teamFilter ? teamFilter : "" ) ) ) ||
			 !submap::Text( output, "}\n", 2 ) ) {
			return false;
		}
		if ( nested ) {
			// Returning from the nested spawn clears SV_SetActiveSubBSP's
			// model offset. Later inline references use the main map's slots.
			firstModel	= 1;
			childModels = rootModels;
		}
	}
	return true;
}
}
