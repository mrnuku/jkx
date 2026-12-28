// Copyright (C) 2026 DarkMatter Productions. GPL-3.0-or-later.
#pragma once

// Raven's renderer samples a 1024-entry table with both endpoints.
// Truncate before wrapping, including for a negative rotation.
namespace environmentTexGen {
constexpr int samples = 1024;

constexpr int Index( float sample ) {
	return sample > -2147483648.0f && sample < 2147483648.0f ? int( sample ) & ( samples - 1 ) : 0;
}

struct coord_t {
	float s, t;
};

// Project the local reflection onto Y and inverted Z, rotate about
// the image center and only then perturb each texture coordinate.
constexpr coord_t Project( float y, float z, float sine, float cosine, float waveS, float waveT ) {
	return { 0.5f + 0.5f * ( y * cosine + z * sine ) + waveS, 0.5f + 0.5f * ( y * sine - z * cosine ) + waveT };
}
}
