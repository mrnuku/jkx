// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct studentColor_t {
	unsigned char r, g, b;
};

struct studentPalette_t {
	const char	  *family;
	int			   count;
	studentColor_t colors[ 9 ];
};

// NPC_ParseParms picks a costume color after the spawner has chosen
// the Jedi. The available cloth colors and draw order depend on species.
inline const studentPalette_t *StudentPaletteJK3SP( const char *family ) {
	static const studentPalette_t palettes[] = { { "jedi_hf",
												   8,
												   { { 165, 48, 21 },
													 { 254, 230, 132 },
													 { 181, 207, 255 },
													 { 233, 183, 208 },
													 { 161, 226, 240 },
													 { 101, 159, 255 },
													 { 255, 157, 114 },
													 { 216, 160, 255 } } },
												 { "jedi_hm",
												   8,
												   { { 252, 243, 180 },
													 { 69, 109, 255 },
													 { 254, 197, 73 },
													 { 178, 78, 18 },
													 { 112, 153, 161 },
													 { 123, 182, 255 },
													 { 0, 88, 105 },
													 { 138, 0, 0 } } },
												 { "jedi_kdm",
												   9,
												   { { 85, 120, 255 },
													 { 173, 142, 219 },
													 { 254, 197, 73 },
													 { 138, 83, 0 },
													 { 254, 199, 14 },
													 { 68, 194, 217 },
													 { 170, 3, 30 },
													 { 225, 226, 144 },
													 { 167, 202, 255 } } },
												 { "jedi_rm",
												   9,
												   { { 127, 153, 255 },
													 { 208, 249, 85 },
													 { 181, 207, 255 },
													 { 138, 83, 0 },
													 { 224, 171, 44 },
													 { 49, 155, 131 },
													 { 163, 79, 17 },
													 { 148, 104, 228 },
													 { 138, 136, 0 } } },
												 { "jedi_tf",
												   6,
												   { { 255, 235, 100 },
													 { 62, 155, 255 },
													 { 255, 110, 120 },
													 { 180, 150, 255 },
													 { 255, 200, 212 },
													 { 255, 255, 255 } } },
												 { "jedi_zf",
												   8,
												   { { 204, 19, 21 },
													 { 255, 107, 40 },
													 { 255, 148, 155 },
													 { 255, 164, 59 },
													 { 216, 160, 255 },
													 { 101, 159, 255 },
													 { 161, 226, 240 },
													 { 37, 155, 181 } } } };
	for ( const studentPalette_t &palette : palettes ) {
		if ( !idStr::Icmp( family, palette.family ) ) {
			return &palette;
		}
	}
	return NULL;
}
}
