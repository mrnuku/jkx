// Copyright (C) 2026 JKX
#ifndef __IDLIB_ENDIAN_H__
#define __IDLIB_ENDIAN_H__

#include <stdint.h>
#include <string.h>

// Read an already bounds-checked byte span without alignment requirements or Swap_Init.
inline uint16_t ReadLittleUInt16( const unsigned char *data ) {
	return uint16_t( uint16_t( data[ 0 ] ) | ( uint16_t( data[ 1 ] ) << 8 ) );
}

inline uint32_t ReadLittleUInt32( const unsigned char *data ) {
	return uint32_t( data[ 0 ] ) | ( uint32_t( data[ 1 ] ) << 8 ) | ( uint32_t( data[ 2 ] ) << 16 ) |
		   ( uint32_t( data[ 3 ] ) << 24 );
}

inline int32_t ReadLittleInt32( const unsigned char *data ) {
	const uint32_t bits = ReadLittleUInt32( data );
	int32_t		   value;
	memcpy( &value, &bits, sizeof( value ) );
	return value;
}

inline float ReadLittleFloat32( const unsigned char *data ) {
	const uint32_t bits = ReadLittleUInt32( data );
	float		   value;
	static_assert( sizeof( value ) == sizeof( bits ), "32-bit floating-point representation required" );
	memcpy( &value, &bits, sizeof( value ) );
	return value;
}

#endif // __IDLIB_ENDIAN_H__
