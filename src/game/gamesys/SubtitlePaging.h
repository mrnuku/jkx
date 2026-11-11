// openQ4 additions to the SDK game sources; see src/game/LICENSE.
#pragma once

// The caller measures actual font advances and decodes UTF-8/legacy text.
// Pages contain at most two lines. Timing is proportional to text coverage,
// not word alignment: retail lipSync declarations do not supply word times.
namespace OpenQ4Subtitles {
// Cinematic letterboxes occupy y=0..60 and 420..480 in the centred 640x480
// artwork below 4:3, and captions keep to the lower third of that picture. A
// narrower screen (portrait) has room under the artwork, which spans 360 +/-
// 270 * aspect of the 720-high canvas. That picture is too short for enlarged
// captions, which then covered the title text cinematics draw in it, so when
// two lines of the given pitch fit there captions hang from the artwork's
// lower edge instead. The panel is 12 + pitch * lines high; deciding on two
// lines keeps the position still while a caption's line count changes.
inline float CanvasBottom( float aspect, bool cinematic, float pitch = 0.0f, int lines = 1 ) {
	if ( !cinematic ) {
		return 570.0f;
	}
	if ( !( aspect <= 4.0f / 3.0f ) ) {
		return 640.0f;
	}
	const float below = 360.0f + 270.0f * aspect + 12.0f;
	if ( !FLOAT_IS_NAN( pitch ) && pitch > 0.0f && below + 12.0f + 2.0f * pitch <= 708.0f ) {
		return below + 12.0f + pitch * idMath::ClampInt( 1, 2, lines );
	}
	return 348.0f + 202.5f * aspect;
}

struct Page {
	idStr lines[ 2 ];
	int	  end = 0;
};

template<class Glyph>
void Paginate( const char *text, float width, int rows, const Glyph &glyph, idList<Page> &pages ) {
	pages.Clear( );
	if ( text == NULL || FLOAT_IS_NAN( width ) || width <= 0.0f ) {
		return;
	}

	// Terminate the bounded copy for native string slicing and glyph readers.
	const int maxBytes = 4096;
	char	  source[ maxBytes + 1 ];
	int		  length = 0;
	while ( length < maxBytes && text[ length ] != '\0' ) {
		++length;
	}
	memcpy( source, text, length );
	source[ length ] = '\0';
	rows			 = idMath::ClampInt( 1, 2, rows );
	int pos			 = 0;
	while ( pos < length && pages.Num( ) < 256 ) {
		Page page;
		for ( int row = 0; row < rows && pos < length; ++row ) {
			while ( pos < length && static_cast<unsigned char>( source[ pos ] ) <= ' ' ) {
				++pos;
			}
			const int begin		= pos;
			int		  lastSpace = pos;
			float	  used		= 0.0f;
			while ( pos < length ) {
				if ( source[ pos ] == '\n' || source[ pos ] == '\r' ) {
					break;
				}
				float advance = 0.0f;
				int	  bytes	  = glyph( source + pos, length - pos, advance );
				bytes		  = idMath::ClampInt( 1, length - pos, bytes );
				advance		  = FLOAT_IS_NAN( advance ) ? width : Max( advance, 0.0f );
				if ( used + advance > width && pos > begin ) {
					if ( lastSpace > begin && source[ pos ] != ' ' && source[ pos ] != '\t' ) {
						pos = lastSpace;
					}
					break;
				}
				if ( source[ pos ] == ' ' || source[ pos ] == '\t' ) {
					lastSpace = pos;
				}
				used += advance;
				pos += bytes;
			}
			int end = pos;
			while ( end > begin && static_cast<unsigned char>( source[ end - 1 ] ) <= ' ' ) {
				--end;
			}
			page.lines[ row ].Append( source + begin, end - begin );
		}
		page.end = pos;
		if ( !page.lines[ 0 ].IsEmpty( ) || !page.lines[ 1 ].IsEmpty( ) ) {
			pages.Append( page );
		}
	}
}

inline int PageAt( const idList<Page> &pages, int time, int duration ) {
	const int count = pages.Num( );
	if ( count == 0 || duration <= 0 ) {
		return -1;
	}
	const int64_t offset =
		static_cast<int64_t>( idMath::ClampInt( 0, duration - 1, time ) ) * pages[ count - 1 ].end / duration;
	for ( int index = 0; index < count; ++index ) {
		if ( offset < pages[ index ].end ) {
			return index;
		}
	}
	return count - 1;
}
}
