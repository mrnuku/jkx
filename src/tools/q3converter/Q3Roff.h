// Offline Raven ROFF v2 reader for bounded, note-free native mover clips.
#ifndef __Q3_CONVERTER_ROFF_H__
#define __Q3_CONVERTER_ROFF_H__

namespace q3converter {
static const int ROFF_FRAME_LIMIT = 160;

struct hallRoffBinding_t {
	const char *alias;
	const char *literal;
	const char *archiveMember;
	int			sourceEntity;
	int			model;
	int			surfaceCount;
	float		origin[ 3 ];
	int			brushCount = 3;
	int			frameCount = 100;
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
	{ "hall1a",
	  "kejim_post/roff/tom_hall1a",
	  "scripts/kejim_post/roff/tom_hall1a.rof",
	  1790,
	  418,
	  7,
	  { 1312, 2496, -608 },
	  2,
	  160 },
	{ "hall1b",
	  "kejim_post/roff/tom_hall1b",
	  "scripts/kejim_post/roff/tom_hall1b.rof",
	  1804,
	  432,
	  7,
	  { 1280, 2456, -544 },
	  2,
	  160 },
	{ "hall1c",
	  "kejim_post/roff/tom_hall1c",
	  "scripts/kejim_post/roff/tom_hall1c.rof",
	  1803,
	  431,
	  11,
	  { 1280, 2568, -480 },
	  3,
	  160 },
	{ "hall1d",
	  "kejim_post/roff/tom_hall1d",
	  "scripts/kejim_post/roff/tom_hall1d.rof",
	  1802,
	  430,
	  7,
	  { 1280, 2560, -608 },
	  2,
	  160 },
	{ "hall2a",
	  "kejim_post/roff/tom_hall2a",
	  "scripts/kejim_post/roff/tom_hall2a.rof",
	  1801,
	  429,
	  16,
	  { 992, 2656, -608 },
	  4,
	  160 },
	{ "hall2c",
	  "kejim_post/roff/tom_hall2c",
	  "scripts/kejim_post/roff/tom_hall2c.rof",
	  1800,
	  428,
	  7,
	  { 960, 2760, -544 },
	  2,
	  160 },
	{ "hall2d",
	  "kejim_post/roff/tom_hall2d",
	  "scripts/kejim_post/roff/tom_hall2d.rof",
	  1799,
	  427,
	  7,
	  { 960, 2720, -608 },
	  2,
	  160 },
	{ "hall3a",
	  "kejim_post/roff/tom_hall3a",
	  "scripts/kejim_post/roff/tom_hall3a.rof",
	  1798,
	  426,
	  7,
	  { 672, 2816, -608 },
	  2,
	  160 },
	{ "hall3b",
	  "kejim_post/roff/tom_hall3b",
	  "scripts/kejim_post/roff/tom_hall3b.rof",
	  1797,
	  425,
	  11,
	  { 640, 2776, -544 },
	  3,
	  160 },
	{ "hall3c",
	  "kejim_post/roff/tom_hall3c",
	  "scripts/kejim_post/roff/tom_hall3c.rof",
	  1796,
	  424,
	  7,
	  { 640, 2920, -544 },
	  2,
	  160 },
	{ "hall3d",
	  "kejim_post/roff/tom_hall3d",
	  "scripts/kejim_post/roff/tom_hall3d.rof",
	  1795,
	  423,
	  7,
	  { 640, 2880, -608 },
	  2,
	  160 },
	{ "hall4a",
	  "kejim_post/roff/tom_hall4a",
	  "scripts/kejim_post/roff/tom_hall4a.rof",
	  1794,
	  422,
	  7,
	  { 352, 2976, -608 },
	  2,
	  160 },
	{ "hall4b",
	  "kejim_post/roff/tom_hall4b",
	  "scripts/kejim_post/roff/tom_hall4b.rof",
	  1793,
	  421,
	  7,
	  { 320, 2936, -544 },
	  2,
	  160 },
	{ "hall4c",
	  "kejim_post/roff/tom_hall4c",
	  "scripts/kejim_post/roff/tom_hall4c.rof",
	  1792,
	  420,
	  4,
	  { 320, 3048, -480 },
	  1,
	  160 },
	{ "hall4d",
	  "kejim_post/roff/tom_hall4d",
	  "scripts/kejim_post/roff/tom_hall4d.rof",
	  1791,
	  419,
	  14,
	  { 320, 3080, -544 },
	  4,
	  160 },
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
