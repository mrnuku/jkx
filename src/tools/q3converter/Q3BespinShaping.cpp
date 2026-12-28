// Copyright (C) 2026 JKX
#include "Q3BespinShaping.h"

namespace q3converter {
namespace {
const int	 MAX_LIGHTS	   = 370;
const int	 MAX_RECEIVERS = 8192;
const double PADDING	   = 16;

struct rankedReceiver_t {
	int	  sample;
	float contribution;
};

static int CompareContribution( const rankedReceiver_t *a, const rankedReceiver_t *b ) {
	if ( a->contribution != b->contribution ) {
		return a->contribution > b->contribution ? -1 : 1;
	}
	return a->sample - b->sample;
}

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

static double MinValue( double a, double b ) {
	return a < b ? a : b;
}

static double MaxValue( double a, double b ) {
	return a > b ? a : b;
}

static bool FitBounds( const idList<bespinReceiver_t> &receivers, const idList<rankedReceiver_t> &ranking,
					   double target, bespinLayoutLight_t &light, double &selected ) {
	double minimum[ 3 ];
	double maximum[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		minimum[ axis ] = receivers[ ranking[ 0 ].sample ].position[ axis ];
		maximum[ axis ] = minimum[ axis ];
	}
	for ( int i = 0; i < ranking.Num( ) && selected < target; ++i ) {
		const bespinReceiver_t &receiver = receivers[ ranking[ i ].sample ];
		selected += ranking[ i ].contribution;
		for ( int axis = 0; axis < 3; ++axis ) {
			minimum[ axis ] = MinValue( minimum[ axis ], receiver.position[ axis ] );
			maximum[ axis ] = MaxValue( maximum[ axis ], receiver.position[ axis ] );
		}
	}
	bool changed = false;
	for ( int axis = 0; axis < 3; ++axis ) {
		const double oldMin = double( light.origin[ axis ] ) - light.radius[ axis ];
		const double oldMax = double( light.origin[ axis ] ) + light.radius[ axis ];
		double		 lo		= MaxValue( oldMin, minimum[ axis ] - PADDING );
		double		 hi		= MinValue( oldMax, maximum[ axis ] + PADDING );
		if ( lo > hi ) {
			continue;
		}
		const double emitter = light.emitter[ axis ];
		if ( emitter >= oldMin && emitter <= oldMax ) {
			lo = MinValue( lo, emitter );
			hi = MaxValue( hi, emitter );
		}
		if ( hi - lo < PADDING * 2 ) {
			lo = MaxValue( oldMin, MinValue( oldMax - PADDING * 2, ( lo + hi ) * 0.5 - PADDING ) );
			hi = lo + PADDING * 2;
		}
		const float origin = float( ( lo + hi ) * 0.5 );
		const float radius = float( ( hi - lo ) * 0.5 );
		changed |= origin != light.origin[ axis ] || radius != light.radius[ axis ];
		light.origin[ axis ] = origin;
		light.radius[ axis ] = radius;
	}
	return changed;
}
} // namespace

bool ShapeBespinDirectLights( const idList<bespinReceiver_t> &receivers, const bespinLightScores_t &scores,
							  float coverage, const bspSettings_t &limits, uint64_t &remainingWork,
							  bespinLightLayout_t &layout, bespinShapingReport_t &report,
							  bespinLayoutDiagnostic_t &diagnostic ) {
	report			= bespinShapingReport_t( );
	diagnostic		= bespinLayoutDiagnostic_t( );
	const int count = receivers.Num( );
	const int rows	= layout.lights.Num( );
	if ( !( coverage > 0 && coverage <= 1 ) || count < 1 || count > MAX_RECEIVERS || rows < 1 || rows > MAX_LIGHTS ||
		 scores.reference.Num( ) != count || scores.contributions.Num( ) != rows * count ) {
		diagnostic.error = BESPIN_LAYOUT_SOURCE;
		return false;
	}
	const uint64_t bytes =
		uint64_t( count ) * sizeof( rankedReceiver_t ) + uint64_t( rows ) * sizeof( bespinLayoutLight_t ) + 8192;
	if ( bytes > limits.memoryLimit ) {
		diagnostic.error = BESPIN_LAYOUT_LIMIT;
		return false;
	}
	idList<rankedReceiver_t> ranking;
	ranking.Resize( count );
	idList<bespinLayoutLight_t> result = layout.lights;
	bespinShapingReport_t		staged;
	for ( int row = 0; row < rows; ++row ) {
		const bespinLayoutLight_t &original = layout.lights[ row ];
		if ( !original.direct ) {
			continue;
		}
		if ( !Step( limits, remainingWork, uint64_t( count ) * 3, diagnostic ) ) {
			return false;
		}
		ranking.SetNum( 0, false );
		double total = 0;
		for ( int sample = 0; sample < count; ++sample ) {
			const float weight = scores.contributions[ row * count + sample ];
			if ( !( weight >= 0 && weight <= 10000000 ) ) {
				diagnostic.error = BESPIN_LAYOUT_SOURCE;
				return false;
			}
			if ( weight > 0 ) {
				const rankedReceiver_t receiver = { sample, weight };
				ranking.Append( receiver );
				total += weight;
			}
		}
		staged.originalContribution += total;
		if ( coverage == 1 || ranking.Num( ) == 0 ) {
			staged.selectedContribution += total;
			staged.predictedContribution += total;
			continue;
		}
		ranking.Sort( CompareContribution );
		double selected = 0;
		if ( !FitBounds( receivers, ranking, total * coverage, result[ row ], selected ) ) {
			staged.selectedContribution += selected;
			staged.predictedContribution += total;
			continue;
		}
		++staged.shaped;
		staged.selectedContribution += selected;
		for ( int i = 0; i < ranking.Num( ); ++i ) {
			const rankedReceiver_t &entry	 = ranking[ i ];
			const bespinReceiver_t &receiver = receivers[ entry.sample ];
			const float				before	 = BespinReceiverContribution( original, receiver );
			const float				after	 = BespinReceiverContribution( result[ row ], receiver );
			if ( before > 1e-8f ) {
				staged.predictedContribution += double( entry.contribution ) * after / before;
			}
		}
	}
	layout.lights.Swap( result );
	report = staged;
	return true;
}
}
