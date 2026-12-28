// Copyright (C) 2026 JKX
#ifndef __MOVIE_TRANSPORT_H__
#define __MOVIE_TRANSPORT_H__

namespace jkx {

constexpr int MAX_MOVIE_REQUESTS = 8;
constexpr int MAX_MOVIE_NAME	 = 64;

inline bool IsMovieName( const char *name ) {
	if ( name == nullptr || name[ 0 ] == '\0' ) {
		return false;
	}
	for ( int i = 0; name[ i ] != '\0'; ++i ) {
		const char c = name[ i ];
		if ( i == MAX_MOVIE_NAME || !( ( c >= 'a' && c <= 'z' ) || ( c >= '0' && c <= '9' ) || c == '_' ) ) {
			return false;
		}
	}
	return true;
}

} // namespace jkx

#endif
