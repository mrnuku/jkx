// Copyright (C) 2026 JKX
// Offline Raven ROFF v2 reader for bounded, annotated native mover clips.
#ifndef __Q3_CONVERTER_ROFF_H__
#define __Q3_CONVERTER_ROFF_H__

#include "../../idlib/Endian.h"

namespace q3converter {
static const int ROFF_FRAME_LIMIT = 160;

static const int ROFF_NOTE_BYTES = 65536;

struct roffNote_t {
	int	 frame;
	char text[ 256 ];
};

template<int FrameLimit> struct roffTrack_t {
	idStr			   name;
	idList<roffNote_t> notes;
	int	  milliseconds;
	int	  frameCount;
	float			   samples[ FrameLimit + 1 ][ 6 ];
};

// Notes stay in frame order so the map and entityDef writers can stream them once.
template<class Writer, int FrameLimit>
inline void AppendRoffNotes( Writer &output, const roffTrack_t<FrameLimit> &clip, int slot ) {
	for ( int i = 0; i < clip.notes.Num( ); ) {
		const int first = i;
		const int frame = clip.notes[ first ].frame;
		while ( i < clip.notes.Num( ) && clip.notes[ i ].frame == frame ) {
			char key[ 80 ];
			idStr::snPrintf( key, sizeof( key ), "\"roff_%d_%d_note%d\" \"", slot, frame, i - first );
			output.Text( key );
			output.Text( clip.notes[ i ].text );
			output.Text( "\"\n" );
			++i;
		}
		char header[ 80 ];
		idStr::snPrintf( header, sizeof( header ), "\"roff_%d_%d_notes\" \"%d\"\n", slot, frame, i - first );
		output.Text( header );
	}
}

using roffClip_t				   = roffTrack_t<ROFF_FRAME_LIMIT>;
static const int ROFF_FLIGHT_LIMIT = 512;
using flightClip_t				   = roffTrack_t<ROFF_FLIGHT_LIMIT>;

template<int FrameLimit>
inline bool ReadRoffClip( const unsigned char *data, int size, roffTrack_t<FrameLimit> &out, bool arena = false,
						  bool campaignMotion = false ) {
	if ( data == NULL || size < 20 || memcmp( data, "ROFF", 4 ) != 0 || ReadLittleUInt32( data + 4 ) != 2 ) {
		return false;
	}
	const uint32_t frames	= ReadLittleUInt32( data + 8 );
	const uint32_t interval = ReadLittleUInt32( data + 12 );
	const uint32_t count	= ReadLittleUInt32( data + 16 );
	if ( frames < ( arena ? 1u : 2u ) || frames > FrameLimit || interval < 50 || interval > 1000 || count > 4096 ) {
		return false;
	}
	int cursor = 20 + int( frames ) * 32;
	if ( size < cursor || size - cursor > ROFF_NOTE_BYTES ) {
		return false;
	}
	idList<int> notes;
	for ( uint32_t i = 0; i < count; ++i ) {
		const int start = cursor;
		while ( cursor < size && data[ cursor ] ) {
			const unsigned char c = data[ cursor++ ];
			if ( c == '"' || ( !arena && c < 32 && c != '\n' && c != '\r' && c != '\t' ) || cursor - start > 1023 ) {
				return false;
			}
		}
		if ( cursor >= size ) {
			return false;
		}
		notes.Append( start );
		++cursor;
	}
	if ( cursor != size ) {
		return false;
	}
	roffTrack_t<FrameLimit> clip = { };
	clip.milliseconds = int( interval );
	clip.frameCount	  = int( frames );
	for ( int frame = 0; frame < clip.frameCount; ++frame ) {
		const unsigned char *record = data + 20 + 32 * frame;
		const uint32_t		 first	= ReadLittleUInt32( record + 24 );
		const uint32_t		 length = ReadLittleUInt32( record + 28 );
		if ( length ? ( first >= count || length > count - first ) : first != 0xffffffffu ) {
			return false;
		}
		for ( uint32_t i = 0; i < length; ++i ) {
			const char *line = reinterpret_cast<const char *>( data + notes[ first + i ] );
			while ( *line ) {
				// MP ProcessNote separates commands on every control character.
				int n = 0;
				while ( line[ n ] && line[ n ] != '\r' && line[ n ] != '\n' &&
						( !arena || static_cast<unsigned char>( line[ n ] ) >= ' ' ) ) {
					++n;
				}
				if ( n ) {
					if ( clip.notes.Num( ) >= 4096 || n >= 256 ) {
						return false;
					}
					roffNote_t entry;
					entry.frame = frame;
					for ( int ch = 0; ch < n; ++ch ) {
						entry.text[ ch ] = line[ ch ] == '\\' ? '/' : line[ ch ];
					}
					entry.text[ n ] = '\0';
					clip.notes.Append( entry );
				}
				line += n;
				if ( *line ) {
					++line;
				}
			}
		}
		for ( int axis = 0; axis < 6; ++axis ) {
			const float delta = ReadLittleFloat32( record + 4 * axis );
			// Academy flight paths can reposition a ship across the level
			// in one sample. Only translation uses Raven's MAX_MAP_BOUNDS.
			const float limit = campaignMotion && axis < 3 ? 65535.0f : 4096.0f;
			if ( !( delta >= -limit && delta <= limit ) ) {
				return false;
			}
			if ( arena || frame + 1 < clip.frameCount ) {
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
