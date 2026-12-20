// Minimal standalone runtime surface for the actual idList template and BSP TU.
// Engine builds instead supply the normal native precompiled/common header.
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#if !defined( _WIN32 )
#include <strings.h>
#endif
#define ID_INLINE inline

#ifndef Q3_ARCHIVE_USE_NATIVE_MATH
// The standalone skeletal reader only indexes the three tag-offset components.
using idVec3 = float[ 3 ];

template<class T> ID_INLINE T Max( T left, T right ) {
	return left > right ? left : right;
}
#endif

// Windows GDI defines this macro in the real engine common header.
#define PLANES 14

// Filesystem service mock for the serializer TU. Engine compilation uses the
// actual idFile class; converter containers and algorithms are never replaced.
class idFile {
public:
	virtual ~idFile( ) {
	}

	virtual int Write( const void *buffer, int length ) = 0;
};

// Standalone formatter and owned map cue keys. Production uses idStr.
class idStr {
	char value[ 256 ];

public:
	idStr( const char *text = "" ) {
		assert( strlen( text ) < sizeof( value ) );
		Copynz( value, text, sizeof( value ) );
	}

	operator const char *( ) const {
		return value;
	}

	static void Copynz( char *destination, const char *source, int size ) {
		assert( size > 0 );
		snprintf( destination, size_t( size ), "%s", source );
	}

	static int Icmp( const char *left, const char *right ) {
#if defined( _WIN32 )
		return _stricmp( left, right );
#else
		return strcasecmp( left, right );
#endif
	}

	static int Icmpn( const char *left, const char *right, int count ) {
#if defined( _WIN32 )
		return _strnicmp( left, right, count );
#else
		return strncasecmp( left, right, count );
#endif
	}

	static int snPrintf( char *buffer, int size, const char *format, ... ) {
		va_list args;
		va_start( args, format );
		const int result = vsnprintf( buffer, size_t( size ), format, args );
		va_end( args );
		return result;
	}
};
