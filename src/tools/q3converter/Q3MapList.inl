// Copyright (C) 2026 JKX
// Included inside q3converter. Release packaging reads the same initializer.
static const mapEntry_t mapList[] = {
#include "Q3MapList.inc"
};

int MapCount( ) {
	return int( sizeof( mapList ) / sizeof( mapList[ 0 ] ) );
}

const mapEntry_t &MapEntry( int index ) {
	assert( index >= 0 && index < MapCount( ) );
	return mapList[ index ];
}

static const mapEntry_t *MapById( const mapEntry_t *entries, int count, const char *id ) {
	for ( int i = 0; i < count; ++i ) {
		if ( !idStr::Icmp( entries[ i ].id, id ) ) {
			return &entries[ i ];
		}
	}
	return NULL;
}

static bool MapSupportsMode( const char *modes, const char *mode ) {
	const int length = idStr::Length( mode );
	for ( const char *p = modes; *p; ) {
		const int size = int( strcspn( p, "," ) );
		if ( size == length && !idStr::Icmpn( p, mode, size ) ) {
			return true;
		}
		p += size;
		if ( *p ) {
			++p;
		}
	}
	return false;
}

// Shipping a converted source is independent of qualifying its gameplay modes.
// Only an explicit map selection or a setup worker needs the wider catalog.
const mapEntry_t *FindInstalledMap( const char *id ) {
	const mapEntry_t *map = id ? MapById( mapList, MapCount( ), id ) : NULL;
	return map && ( !idStr::Cmp( map->status, "playable" ) || !idStr::Cmp( map->status, "experimental" ) ) ? map : NULL;
}

const mapEntry_t *FindMap( const char *id, const char *mode, bool developer ) {
	if ( !id || !mode || !*mode ) {
		return NULL;
	}
	const mapEntry_t *entry = MapById( mapList, MapCount( ), id );
	if ( !entry || ( !developer && idStr::Cmp( entry->status, "playable" ) ) ||
		 !MapSupportsMode( entry->modes, mode ) ) {
		return NULL;
	}
	return entry;
}

static bool ValidMapModes( const char *modes, const char *parentModes = NULL ) {
	const char *known[] = { "sp", "ffa", "duel", "tdm", "ctf", "siege" };
	int			seen	= 0;
	for ( const char *p = modes;; ) {
		const int length = int( strcspn( p, "," ) );
		int		  bit	 = 1;
		bool	  found	 = false;
		for ( const char *mode : known ) {
			if ( idStr::Length( mode ) == length && !idStr::Cmpn( p, mode, length ) ) {
				if ( ( seen & bit ) || ( parentModes && !MapSupportsMode( parentModes, mode ) ) ) {
					return false;
				}
				seen |= bit;
				found = true;
				break;
			}
			bit <<= 1;
		}
		if ( !found ) {
			return false;
		}
		p += length;
		if ( !*p ) {
			return true;
		}
		++p;
	}
}

static bool ValidateMapEntries( const mapEntry_t *entries, int count ) {
	if ( !entries || count <= 0 ) {
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		const mapEntry_t &map = entries[ i ];
		if ( !map.id || !map.source || !map.options || !*map.options || !map.lighting || !map.status || !map.modes ||
			 ( idStr::Cmpn( map.id, "jk2/", 4 ) && idStr::Cmpn( map.id, "jk3/", 4 ) ) || !map.id[ 4 ] ||
			 map.id[ 4 + strspn( map.id + 4, "abcdefghijklmnopqrstuvwxyz0123456789_" ) ] ||
			 MapById( entries, i, map.id ) || !ValidMapModes( map.modes ) ||
			 ( idStr::Cmp( map.lighting, "retail" ) && idStr::Cmp( map.lighting, "grouped" ) ) ||
			 ( idStr::Cmp( map.status, "playable" ) && idStr::Cmp( map.status, "experimental" ) &&
			   idStr::Cmp( map.status, "development" ) ) ) {
			return false;
		}
		if ( !map.derived ) {
			char normalized[ 512 ];
			if ( !archiveView_t::Normalize( map.source, normalized ) || idStr::Cmp( map.source, normalized ) ||
				 idStr::Cmpn( normalized, "maps/", 5 ) || !idStr::CheckExtension( normalized, ".bsp" ) ) {
				return false;
			}
		}
	}
	// Each derived recipe has one parent. A chain of count edges must
	// revisit a row. Check eligibility at each edge, independent of order.
	for ( int i = 0; i < count; ++i ) {
		const mapEntry_t *child = &entries[ i ];
		for ( int depth = 1; child->derived; ++depth ) {
			const mapEntry_t *parent = MapById( entries, count, child->source );
			if ( depth >= count || !parent || idStr::Cmp( child->source, parent->id ) ||
				 idStr::Cmpn( child->id, parent->id, 4 ) || !ValidMapModes( child->modes, parent->modes ) ||
				 ( !idStr::Cmp( child->status, "playable" ) && idStr::Cmp( parent->status, "playable" ) ) ) {
				return false;
			}
			child = parent;
		}
	}
	return true;
}

bool ValidateMapList( ) {
	return ValidateMapEntries( mapList, MapCount( ) );
}

static bool TestMapList( ) {
	if ( !FindInstalledMap( "jk2/kejim_base" ) || !FindInstalledMap( "jk3/siege_desert" ) ||
		 FindInstalledMap( "jk3/../jk2/pit" ) || FindInstalledMap( NULL ) ) {
		return false;
	}
	// A diagnostic BSP must stay behind explicit developer selection,
	// including campaign continuations and arenas with multiple modes.
	if ( FindMap( "jk2/kejim_base", "sp", false ) || !FindMap( "jk2/kejim_base", "sp", true ) ||
		 FindMap( "jk2/ffa_deathstar", "tdm", false ) || !FindMap( "jk2/ffa_deathstar", "tdm", true ) ||
		 FindMap( "jk3/t3_rift", "sp", false ) || !FindMap( "jk3/t3_rift", "sp", true ) ||
		 FindMap( "jk3/ctf2", "ctf", false ) || !FindMap( "jk3/ctf2", "ctf", true ) ) {
		return false;
	}
	// A sealed experimental world can be planned by developers only.
	if ( FindMap( "jk2/artus_mine", "sp", false ) || !FindMap( "jk2/artus_mine", "sp", true ) ||
		 FindMap( "jk2/duel_jedi", "duel", false ) || !FindMap( "jk2/duel_jedi", "duel", true ) ||
		 FindMap( "jk2/duel_jedi", "sp", true ) ||
		 FindMap( "jk3/kor2", "sp", false ) || !FindMap( "jk3/kor2", "sp", true ) ||
		 FindMap( "jk3/siege_desert", "siege", false ) || !FindMap( "jk3/siege_desert", "siege", true ) ) {
		return false;
	}
	if ( !ValidateMapList( ) || !FindMap( "JK2/Pit2", "SP", false ) || FindMap( "jk2/pit", "ffa", true ) ||
		 FindMap( "jk3/ffa2", "ffa", false ) || !FindMap( "jk3/ffa2", "TDM", true ) ||
		 FindMap( "jk3/ffa2", "dm", true ) || FindMap( "jk3/ffa2", "ffa,tdm", true ) ) {
		return false;
	}
	mapEntry_t rows[] = { { "jk2/a", "jk2/b", "sp", "variant", "retail", "playable", true },
						  { "jk2/b", "maps/b.bsp", "sp", "base", "retail", "playable", false } };
	if ( !ValidateMapEntries( rows, 2 ) || ValidateMapEntries( rows, 1 ) ) {
		return false;
	}
	rows[ 1 ].derived = true;
	rows[ 1 ].source  = "jk2/a";
	if ( ValidateMapEntries( rows, 2 ) ) {
		return false;
	}
	rows[ 1 ].derived = false;
	rows[ 1 ].source  = "maps/b.bsp";
	rows[ 0 ]		  = rows[ 1 ];
	return !ValidateMapEntries( rows, 2 );
}
