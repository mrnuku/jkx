// Copyright (C) 2026 JKX
#include "Q3BespinRanking.h"
#include <math.h>

namespace q3converter {
namespace {
const int MAX_LIGHTS	= 370;
const int MAX_RECEIVERS = 8192;

struct rank_t {
	int	   row;
	int	   source;
	double rank;
	double cost;
	bool   key;
	bool   chosen;
	bool   shadows;
};

static bool Step( const bspSettings_t &limits, uint64_t &work, uint64_t charge, bespinLayoutDiagnostic_t &diagnostic ) {
	if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
		diagnostic.error = BESPIN_LAYOUT_CANCELLED;
		return false;
	}
	if ( charge > work ) {
		diagnostic.error = BESPIN_LAYOUT_LIMIT;
		return false;
	}
	work -= charge;
	return true;
}

static float Ramp( float relative ) {
	const float distance = fabsf( relative );
	const float edge	 = 1.0f - 1.0f / 256.0f;
	if ( distance >= edge ) {
		return 0;
	}
	const float capped = distance < 1.0f / 256.0f ? 1.0f / 256.0f : distance;
	return ( edge - capped ) * ( 256.0f / 255.0f );
}

static int RankCompare( const rank_t *a, const rank_t *b ) {
	if ( a->key != b->key ) {
		return a->key ? -1 : 1;
	}
	if ( a->rank != b->rank ) {
		return a->rank > b->rank ? -1 : 1;
	}
	return a->source - b->source;
}

static bool Evaluate( const bespinLayoutLight_t &light, const bespinReceiver_t &receiver,
					  bespinReceiverVisibility_t visibility, void *context, const bspSettings_t &limits, uint64_t &work,
					  float &value, bespinLayoutDiagnostic_t &diagnostic ) {
	value = BespinReceiverContribution( light, receiver );
	if ( value > 0 && visibility != NULL ) {
		bool visible;
		if ( !visibility( context, receiver, light.emitter, work, visible ) ) {
			diagnostic.error = BESPIN_LAYOUT_LIMIT;
			if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
				diagnostic.error = BESPIN_LAYOUT_CANCELLED;
			}
			return false;
		}
		if ( !visible ) {
			value = 0;
		}
	}
	return true;
}

static double Denominator( float reference ) {
	return reference > 0.02f ? reference : 0.02;
}

static void Select( rank_t &rank, const idList<float> &contributions, idList<float> &remaining ) {
	rank.chosen = true;
	for ( int i = 0; i < remaining.Num( ); ++i ) {
		const float rest = remaining[ i ] - contributions[ rank.row * remaining.Num( ) + i ];
		remaining[ i ]	 = rest > 0 ? rest : 0;
	}
}

static bool ValidLight( const bespinLayoutLight_t &light ) {
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( !( light.origin[ axis ] >= -1000000 && light.origin[ axis ] <= 1000000 ) ||
			 !( light.emitter[ axis ] >= -1000000 && light.emitter[ axis ] <= 1000000 ) ||
			 !( light.radius[ axis ] >= 16 && light.radius[ axis ] <= 8192 ) ||
			 !( light.color[ axis ] >= 0 && light.color[ axis ] <= 1000000 ) ) {
			return false;
		}
	}
	return true;
}
} // namespace

float BespinReceiverContribution( const bespinLayoutLight_t &light, const bespinReceiver_t &receiver ) {
	float  falloff		 = 1;
	double lengthSquared = 0;
	double facing		 = 0;
	for ( int axis = 0; axis < 3; ++axis ) {
		falloff *= Ramp( ( receiver.position[ axis ] - light.origin[ axis ] ) / light.radius[ axis ] );
		const double ray = double( light.emitter[ axis ] ) - receiver.position[ axis ];
		lengthSquared += ray * ray;
		facing += ray * receiver.normal[ axis ];
	}
	if ( !( facing > 0 && lengthSquared > 0.0001 && falloff > 0 ) ) {
		return 0;
	}
	const float luma = 0.2126f * light.color[ 0 ] + 0.7152f * light.color[ 1 ] + 0.0722f * light.color[ 2 ];
	return float( 2 * luma * falloff * facing / sqrt( lengthSquared ) );
}

bool RankBespinDirectLights( const retainedLightSet_t &retained, const idList<bespinReceiver_t> &receivers,
							 const bespinLightRecipe_t &recipe, bespinReceiverVisibility_t visibility, void *context,
							 const bspSettings_t &limits, uint64_t &remainingWork, bespinLightLayout_t &layout,
							 bespinLightScores_t &scores, bespinLayoutDiagnostic_t &diagnostic ) {
	diagnostic = bespinLayoutDiagnostic_t( );
	scores.reference.Clear( );
	scores.contributions.Clear( );
	const int rows	= layout.lights.Num( );
	const int count = receivers.Num( );
	if ( !retained.IsValid( ) || retained.Count( ) < 1 || retained.Count( ) > MAX_LIGHTS || rows < 1 ||
		 rows > retained.Count( ) || layout.sources.Num( ) != retained.Count( ) || count < 1 || count > MAX_RECEIVERS ||
		 recipe.maxDirect < 1 || recipe.maxDirect > MAX_LIGHTS ||
		 !( recipe.shadowless >= 0 && recipe.shadowless <= 1 ) ) {
		diagnostic.error = BESPIN_LAYOUT_SOURCE;
		return false;
	}
	const uint64_t bytes =
		uint64_t( count ) * ( rows + 2 ) * sizeof( float ) + uint64_t( rows ) * sizeof( rank_t ) + 8192;
	if ( bytes > limits.memoryLimit ) {
		diagnostic.error = BESPIN_LAYOUT_LIMIT;
		return false;
	}
	bespinLightScores_t staged;
	staged.reference.SetNum( count );
	staged.contributions.SetNum( rows * count );
	for ( int sample = 0; sample < count; ++sample ) {
		for ( int axis = 0; axis < 3; ++axis ) {
			const float position = receivers[ sample ].position[ axis ];
			const float normal	 = receivers[ sample ].normal[ axis ];
			if ( !( position >= -1000000 && position <= 1000000 && normal >= -1.001f && normal <= 1.001f ) ) {
				diagnostic.error = BESPIN_LAYOUT_SOURCE;
				return false;
			}
		}
		staged.reference[ sample ] = 0;
	}
	for ( int index = 0; index < retained.Count( ); ++index ) {
		const retainedLight_t &source = *retained.Light( index );
		if ( source.targetEntity >= 0 || source.startOff || source.zeroContribution || source.subtractive ) {
			continue;
		}
		bespinLayoutLight_t original = { };
		for ( int axis = 0; axis < 3; ++axis ) {
			original.origin[ axis ]	 = source.origin[ axis ];
			original.emitter[ axis ] = source.origin[ axis ];
			original.radius[ axis ]	 = source.nativeRadius;
			original.color[ axis ]	 = source.timeZeroColor[ axis ];
		}
		if ( !ValidLight( original ) || !Step( limits, remainingWork, count, diagnostic ) ) {
			if ( diagnostic.error == BESPIN_LAYOUT_OK ) {
				diagnostic.error = BESPIN_LAYOUT_SOURCE;
			}
			return false;
		}
		for ( int sample = 0; sample < count; ++sample ) {
			float value;
			if ( !Evaluate( original, receivers[ sample ], visibility, context, limits, remainingWork, value,
							diagnostic ) ) {
				return false;
			}
			staged.reference[ sample ] += value;
		}
	}
	idList<rank_t> ranking;
	ranking.Resize( rows );
	for ( int row = 0; row < rows; ++row ) {
		const bespinLayoutLight_t &light = layout.lights[ row ];
		if ( !ValidLight( light ) || light.firstSource < 0 || light.firstSource >= layout.sources.Num( ) ||
			 !Step( limits, remainingWork, count, diagnostic ) ) {
			if ( diagnostic.error == BESPIN_LAYOUT_OK ) {
				diagnostic.error = BESPIN_LAYOUT_SOURCE;
			}
			return false;
		}
		rank_t rank = { row, layout.sources[ light.firstSource ], 0, 1, light.key, false, light.shadows };
		int	   hits = 0;
		for ( int sample = 0; sample < count; ++sample ) {
			float &value = staged.contributions[ row * count + sample ];
			value		 = 0;
			if ( light.direct && !Evaluate( light, receivers[ sample ], visibility, context, limits, remainingWork,
											value, diagnostic ) ) {
				return false;
			}
			rank.rank += value / Denominator( staged.reference[ sample ] );
			hits += value > 0 ? 1 : 0;
		}
		if ( light.direct ) {
			rank.cost = hits > 1 ? sqrt( sqrt( double( hits ) ) ) : 1;
			ranking.Append( rank );
		}
	}
	ranking.Sort( RankCompare );
	int explicitKeys = 0;
	while ( explicitKeys < ranking.Num( ) && ranking[ explicitKeys ].key ) {
		++explicitKeys;
	}
	if ( ranking.Num( ) == 0 || explicitKeys > recipe.maxDirect ) {
		diagnostic.error = BESPIN_LAYOUT_SOURCE;
		return false;
	}
	const int budget   = recipe.maxDirect < ranking.Num( ) ? recipe.maxDirect : ranking.Num( );
	int		  keyCount = ranking.Num( ) / 10;
	if ( keyCount < 1 ) {
		keyCount = 1;
	}
	if ( keyCount < explicitKeys ) {
		keyCount = explicitKeys;
	}
	if ( keyCount > budget ) {
		keyCount = budget;
	}
	idList<float> remaining = staged.reference;
	for ( int i = 0; i < keyCount; ++i ) {
		ranking[ i ].key = true;
		Select( ranking[ i ], staged.contributions, remaining );
	}
	if ( budget == ranking.Num( ) ) {
		for ( int i = keyCount; i < budget; ++i ) {
			ranking[ i ].chosen = true;
		}
	} else {
		for ( int kept = keyCount; kept < budget; ++kept ) {
			double best		= -1;
			int	   selected = -1;
			for ( int i = keyCount; i < ranking.Num( ); ++i ) {
				const rank_t &rank = ranking[ i ];
				if ( rank.chosen ) {
					continue;
				}
				// A work unit covers one fixed block of arithmetic-only comparisons.
				if ( !Step( limits, remainingWork, ( count + 31 ) / 32, diagnostic ) ) {
					return false;
				}
				double gain = 0;
				for ( int sample = 0; sample < count; ++sample ) {
					const float weight	= staged.contributions[ rank.row * count + sample ];
					const float covered = weight < remaining[ sample ] ? weight : remaining[ sample ];
					gain += covered / Denominator( staged.reference[ sample ] );
				}
				gain /= rank.cost;
				if ( gain > best || ( gain == best && ( selected < 0 || rank.source < ranking[ selected ].source ) ) ) {
					best	 = gain;
					selected = i;
				}
			}
			Select( ranking[ selected ], staged.contributions, remaining );
		}
	}
	int removeShadows = int( ( budget - keyCount ) * double( recipe.shadowless ) );
	for ( int i = ranking.Num( ) - 1; i >= keyCount && removeShadows > 0; --i ) {
		rank_t &rank = ranking[ i ];
		if ( rank.chosen && rank.shadows ) {
			rank.shadows = false;
			--removeShadows;
		}
	}
	for ( int i = 0; i < ranking.Num( ); ++i ) {
		const rank_t		&rank  = ranking[ i ];
		bespinLayoutLight_t &light = layout.lights[ rank.row ];
		light.direct			   = rank.chosen;
		light.key				   = rank.key;
		light.shadows			   = rank.shadows || rank.key;
	}
	scores.reference.Swap( staged.reference );
	scores.contributions.Swap( staged.contributions );
	return true;
}
}
