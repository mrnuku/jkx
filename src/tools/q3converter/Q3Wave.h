// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {
constexpr bool Pcm8Extent( unsigned fileBytes, unsigned riffBytes, unsigned samples, unsigned char lastByte ) {
	if ( fileBytes < 44 || samples > fileBytes - 44 ) {
		return false;
	}
	// Some mono cues end with an aligned data chunk but exclude the pad
	// from the RIFF size. Never decode that byte as another sample.
	return riffBytes == fileBytes - 8 ||
		   ( ( samples & 1 ) && samples == fileBytes - 45 && riffBytes == fileBytes - 9 && lastByte == 0 );
}
}
