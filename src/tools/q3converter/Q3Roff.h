// Offline Raven ROFF v2 reader for bounded, note-free native mover clips.
#ifndef __Q3_CONVERTER_ROFF_H__
#define __Q3_CONVERTER_ROFF_H__

namespace q3converter {
static const int ROFF_FRAME_LIMIT = 100;

struct hallRoffBinding_t {
	const char *alias;
	const char *literal;
	const char *archiveMember;
	int			sourceEntity;
	int			model;
	int			surfaceCount;
	float		origin[ 3 ];
};

static const hallRoffBinding_t HALL_ROFF_BINDINGS[] = {
	{ "bhall1",
	  "kejim_post/roff/tom_bhall1",
	  "scripts/kejim_post/roff/tom_bhall1.rof",
	  1774,
	  406,
	  9,
	  { 480, 1576, -616 } },
	{ "bhall2",
	  "kejim_post/roff/tom_bhall2",
	  "scripts/kejim_post/roff/tom_bhall2.rof",
	  1775,
	  407,
	  20,
	  { 480, 1552, -632 } },
	{ "bhall3",
	  "kejim_post/roff/tom_bhall3",
	  "scripts/kejim_post/roff/tom_bhall3.rof",
	  1773,
	  405,
	  9,
	  { 480, 1480, -616 } },
	{ "bhall4",
	  "kejim_post/roff/tom_bhall4",
	  "scripts/kejim_post/roff/tom_bhall4.rof",
	  1778,
	  410,
	  10,
	  { 272, 1688, -616 } },
	{ "bhall5",
	  "kejim_post/roff/tom_bhall5",
	  "scripts/kejim_post/roff/tom_bhall5.rof",
	  1777,
	  409,
	  19,
	  { 272, 1656, -632 } },
	{ "bhall6",
	  "kejim_post/roff/tom_bhall6",
	  "scripts/kejim_post/roff/tom_bhall6.rof",
	  1776,
	  408,
	  9,
	  { 272, 1600, -616 } },
};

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
