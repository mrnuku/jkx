// Copyright (C) 2026 JKX
#pragma once

// Raven irand, shared by Quake 4 and Outcast. The bound is exclusive.
inline int RavenRandomInteger( unsigned int &seed, int bound ) {
	seed = seed * 214013u + 2531011u;
	return static_cast<int>( ( ( seed >> 17 ) * static_cast<unsigned int>( bound ) ) >> 15 );
}
