// Offline Raven ROFF v2 reader for bounded, note-free native mover clips.
#ifndef __Q3_CONVERTER_ROFF_H__
#define __Q3_CONVERTER_ROFF_H__

#include <stdint.h>
#include <string.h>

namespace q3converter {
static const int ROFF_FRAME_LIMIT = 160;

struct roffClip_t {
	int	  milliseconds;
	int	  frameCount;
	float samples[ ROFF_FRAME_LIMIT ][ 6 ];
};

inline uint32_t RoffWord( const unsigned char *data ) {
	return uint32_t( data[ 0 ] ) | ( uint32_t( data[ 1 ] ) << 8 ) | ( uint32_t( data[ 2 ] ) << 16 ) |
		   ( uint32_t( data[ 3 ] ) << 24 );
}

inline bool ReadRoffClip( const unsigned char *data, int size, roffClip_t &out ) {
	if ( data == NULL || size < 20 || memcmp( data, "ROFF", 4 ) != 0 || RoffWord( data + 4 ) != 2 ) {
		return false;
	}
	const uint32_t frames	= RoffWord( data + 8 );
	const uint32_t interval = RoffWord( data + 12 );
	if ( frames < 2 || frames > ROFF_FRAME_LIMIT || interval < 50 || interval > 1000 || RoffWord( data + 16 ) != 0 ||
		 size != 20 + int( frames ) * 32 ) {
		return false;
	}
	roffClip_t clip	  = { };
	clip.milliseconds = int( interval );
	clip.frameCount	  = int( frames );
	for ( int frame = 0; frame < clip.frameCount; ++frame ) {
		const unsigned char *record = data + 20 + 32 * frame;
		if ( RoffWord( record + 24 ) != 0xffffffffu || RoffWord( record + 28 ) != 0 ) {
			return false;
		}
		for ( int axis = 0; axis < 6; ++axis ) {
			const uint32_t bits = RoffWord( record + 4 * axis );
			float		   delta;
			memcpy( &delta, &bits, sizeof( delta ) );
			if ( !( delta >= -4096.0f && delta <= 4096.0f ) ) {
				return false;
			}
			if ( frame + 1 < clip.frameCount ) {
				// Raven non-client playback clears the final frame velocity at its start.
				clip.samples[ frame + 1 ][ axis ] = clip.samples[ frame ][ axis ] + delta;
			}
		}
	}
	out = clip;
	return true;
}
} // namespace q3converter
#endif
