// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {

// A published map owns the callback numbers. Scenery additions can change
// runner order without changing a single authored ICARUS dependency.
struct skipBinding_t {
	int	  parent;
	int	  index;
	idStr script;
	bool  consumed;
};

// RegisterScript interrogates all reachable behavior slots, not just
// target_scriptrunner. Keep the first owner of a shared skip destination.
struct skipRequests_t {
	struct request_t {
		int	  parent;
		idStr script;
	};

	idList<request_t> requests;
	int				  next	   = 0;
	bool			  overflow = false;

	bool Add( int parent, const char *path ) {
		for ( int i = 0; i < requests.Num( ); ++i ) {
			if ( !requests[ i ].script.Icmp( path ) ) {
				return true;
			}
		}
		if ( requests.Num( ) >= 64 ) {
			overflow = true;
			return false;
		}
		requests.Append( { parent, path } );
		return true;
	}

	bool Read( request_t &out ) {
		if ( next >= requests.Num( ) ) {
			return false;
		}
		// Linking a child can append more scripts and invalidate the list.
		out = requests[ next++ ];
		return true;
	}
};

inline bool AddSkipBinding( idList<skipBinding_t> &bindings, const char *parent, const char *script,
							const char *function ) {
	const char prefix[] = "jk3::icarus_skip_runner_";
	if ( !*script || idStr::Cmpn( function, prefix, sizeof( prefix ) - 1 ) ) {
		return false;
	}
	const char *suffix		 = function + sizeof( prefix ) - 1;
	const char *fields[]	 = { parent, suffix };
	int			numbers[ 2 ] = { };
	for ( int i = 0; i < 2; i++ ) {
		const char *digit = fields[ i ];
		if ( !*digit || ( digit[ 0 ] == '0' && digit[ 1 ] ) ) {
			return false;
		}
		for ( ; *digit; digit++ ) {
			if ( *digit < '0' || *digit > '9' || numbers[ i ] > ( idMath::INT_MAX - ( *digit - '0' ) ) / 10 ) {
				return false;
			}
			numbers[ i ] = numbers[ i ] * 10 + ( *digit - '0' );
		}
	}
	for ( int i = 0; i < bindings.Num( ); i++ ) {
		if ( bindings[ i ].index == numbers[ 1 ] ||
			 ( bindings[ i ].parent == numbers[ 0 ] && !bindings[ i ].script.Icmp( script ) ) ) {
			return false;
		}
	}
	skipBinding_t binding = { numbers[ 0 ], numbers[ 1 ], script, false };
	bindings.Append( binding );
	return true;
}

inline int ConsumeSkipBinding( idList<skipBinding_t> &bindings, int parent, const char *script ) {
	for ( int i = 0; i < bindings.Num( ); i++ ) {
		skipBinding_t &binding = bindings[ i ];
		if ( !binding.consumed && binding.parent == parent && !binding.script.Icmp( script ) ) {
			binding.consumed = true;
			return binding.index;
		}
	}
	return -1;
}

} // namespace q3converter
