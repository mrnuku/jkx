// Copyright (C) 2026 JKX
// Supply the math surface of the production patch lookup to the standalone BSP fixture.
#ifdef INT_MAX
#undef INT_MAX
#endif
class idMath {
public:
	static const int INT_MAX = 0x7fffffff;

	static bool IsPowerOfTwo( int x ) {
		return x > 0 && ( x & ( x - 1 ) ) == 0;
	}

	static int CeilPowerOfTwo( int x ) {
		int p = 1;
		while ( p < x ) {
			p <<= 1;
		}
		return p;
	}

	static int ClampInt( int min, int max, int value ) {
		return value < min ? min : ( value > max ? max : value );
	}
};

#include "src/idlib/containers/HashIndex.cpp"
