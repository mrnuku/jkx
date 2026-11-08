// Formatting specimen only; this is not a game module or runtime implementation.
namespace jkx {
struct formatSample_t {
	int values[ 3 ];
	int limit;
};

/*
================
ClampSample
================
*/
int ClampSample( const int value, const int limit ) {
	if ( value < 0 ) {
		return 0;
	} else if ( value > limit ) {
		return limit;
	}
	return value;
}

/*
================
SumSample
================
*/
int SumSample( const formatSample_t &sample ) {
	int result = 0;
	int index  = 0;
	for ( index = 0; index < 3; index++ ) {
		const int value = ClampSample( sample.values[ index ], sample.limit );
		result += value;
	}
	return result;
}

/*
================
ResetSample
================
*/
void ResetSample( formatSample_t *sample ) {
	if ( sample == nullptr ) {
		return;
	}
	sample->limit = 10;
	for ( int index = 0; index < 3; index++ ) {
		sample->values[ index ] = 0;
	}
}
}
