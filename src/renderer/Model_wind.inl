// CPU vegetation snapshots. The immutable model owns the topology, as for liquid surfaces.
#include "TemporalPresentation.h"
#include "RendererMetrics.h"

idCVar r_wind( "r_wind", "1", CVAR_RENDERER | CVAR_BOOL | CVAR_ARCHIVE, "Animate wind-enabled models" );
idCVar r_windStrength( "r_windStrength", "1", CVAR_RENDERER | CVAR_FLOAT, "Vegetation displacement scale", 0.0f, 2.0f );
static idCVar r_windSpeed( "r_windSpeed", "1", CVAR_RENDERER | CVAR_FLOAT, "Vegetation wave speed", 0.0f, 5.0f );
static idCVar r_windPeriod( "r_windPeriod", "10", CVAR_RENDERER | CVAR_FLOAT, "Wind rotation period in seconds", 1.0f,
							120.0f );

namespace {
struct windFrame_t {
	int				   frame;
	idVec3			   direction;
	float			   phase;
	int				   models;
	int				   vertices;
	unsigned long long micros;
};

windFrame_t windFrame;

void WindReport( const idCmdArgs &args ) {
	if ( windFrame.frame == tr.frameCount && r_wind.GetBool( ) ) {
		common->Printf( "wind frame=%d models=%d vertices=%d vertexBytes=%d cpuUs=%llu\n", windFrame.frame,
						windFrame.models, windFrame.vertices, windFrame.vertices * int( sizeof( idDrawVert ) ),
						windFrame.micros );
	} else {
		common->Printf( "wind frame=%d inactive\n", tr.frameCount );
	}
}

int WindTime( const viewDef_t *view ) {
	while ( view && view->superView ) {
		view = view->superView;
	}
	return view ? view->renderView.time : tr.primaryRenderView.time;
}

class idRenderModelWindSnapshot final : public idRenderModelStatic {
public:
	int sample;
};

// Keep a single pose across the depth, shadow and color passes. Stagger the
// 32 ms sampling windows so updating one tree never invalidates the forest.
int WindSample( const renderEntity_t *ent, const viewDef_t *view ) {
	return ( WindTime( view ) + ( ent->entityNum & 31 ) ) / 32;
}

void UpdateWind( const viewDef_t *view ) {
	if ( windFrame.frame == tr.frameCount ) {
		return;
	}
	windFrame			= { };
	windFrame.frame		= tr.frameCount;
	const float seconds = WindTime( view ) * 0.001f;
	const float angle	= seconds * idMath::TWO_PI / r_windPeriod.GetFloat( );
	idMath::SinCos( angle, windFrame.direction.x, windFrame.direction.y );
	windFrame.direction *= r_windStrength.GetFloat( );
	windFrame.phase = seconds * r_windSpeed.GetFloat( );
}

class idRenderModelWind final : public idRenderModelStatic {
public:
	explicit idRenderModelWind( const char *profile ) {
		const bool tree	 = !idStr::Icmp( profile, "tree" );
		const bool grass = !idStr::Icmp( profile, "grass" );
		amplitude		 = tree ? 0.024f : ( grass ? 0.19f : 0.12f );
		frequency		 = tree ? 1.5f : ( grass ? 3.8f : 2.7f );
	}

	dynamicModel_t IsDynamicModel( ) const override {
		return r_wind.GetBool( ) && r_windStrength.GetFloat( ) > 0.0f ? DM_CONTINUOUS : DM_STATIC;
	}

	void PurgeModel( ) override {
		weights.Clear( );
		idRenderModelStatic::PurgeModel( );
	}

	idBounds Bounds( const renderEntity_t *ent ) const override {
		return bounds.Expand( 2.0f * amplitude * ( bounds[ 1 ].z - bounds[ 0 ].z ) );
	}

	idRenderModel *InstantiateDynamicModel( const renderEntity_t *ent, const viewDef_t *view,
											idRenderModel *cached ) override;

private:
	void BuildWeights( );
	float		  amplitude;
	float		  frequency;
	idList<float> weights;
};

static float WindWeight( const idVec3 &delta, float height, float scale ) {
	const float fraction = idMath::ClampFloat( 0, 1, ( delta.z + delta.Length( ) ) / ( 2 * height ) );
	return scale * delta.z * fraction;
}

static idVec3 WindPosition( const idVec3 &rest, const idVec3 &direction, float weight, float phase ) {
	return rest + direction * ( weight * idMath::Sin16( phase ) );
}

static void WindSelfTest( const idCmdArgs &args ) {
	const idVec3 root( 40, 0, 0 );
	const idVec3 tip( 0, 0, 100 );
	const idVec3 direction( 1, 0, 0 );
	const float	 weight = WindWeight( tip, 100, 0.02f );
	const idVec3 peak	= WindPosition( tip, direction, weight, idMath::HALF_PI );
	const bool ok = WindWeight( root, 100, 0.02f ) == 0 && weight == 2 &&
					WindPosition( tip, vec3_origin, weight, 1 ) == tip && peak.Compare( idVec3( 2, 0, 100 ), 0.001f ) &&
					WindPosition( tip, direction, weight, -idMath::HALF_PI ).x < 0 &&
					WindPosition( tip, direction, weight, idMath::HALF_PI ) == peak;
	common->Printf( "windSelfTest %s\n", ok ? "passed" : "failed" );
}

// X-Ray's vegetation exporter averages relative height and radial distance.
// Compute this after surface splitting, using the same root for every material.
void idRenderModelWind::BuildWeights( ) {
	idVec3 root		   = bounds.GetCenter( );
	root.z			   = bounds[ 0 ].z;
	const float height = Max( 0.001f, bounds[ 1 ].z - root.z );
	for ( int i = 0; i < surfaces.Num( ); ++i ) {
		const srfTriangles_t *tri = surfaces[ i ].geometry;
		for ( int j = 0; j < tri->numVerts; ++j ) {
			const idVec3 delta = tri->verts[ j ].xyz - root;
			weights.Append( WindWeight( delta, height, amplitude ) );
		}
	}
}

idRenderModel *idRenderModelWind::InstantiateDynamicModel( const renderEntity_t *ent, const viewDef_t *view,
														   idRenderModel *cached ) {
	const unsigned long long start = R_RendererMetrics_CpuClock( );
	UpdateWind( view );
	if ( !weights.Num( ) ) {
		BuildWeights( );
	}
	idRenderModelWindSnapshot *snapshot = static_cast<idRenderModelWindSnapshot *>( cached );
	if ( snapshot && ( !r_useCachedDynamicModels.GetBool( ) || snapshot->NumBaseSurfaces( ) != surfaces.Num( ) ) ) {
		delete snapshot;
		snapshot = NULL;
	}
	const bool create = !snapshot;
	if ( create ) {
		snapshot = new idRenderModelWindSnapshot;
		snapshot->InitEmpty( "_wind" );
	}
	snapshot->sample = WindSample( ent, view );
	const idVec3 wave( 0.003f, 0.0033f, 0.0003f );
	const idVec3 localWave = wave * ent->axis;
	const idVec3 localWind = windFrame.direction * ent->axis;
	const float	 phase	   = windFrame.phase * frequency + wave * ent->origin;
	int			 index	   = 0;
	snapshot->bounds.Clear( );
	for ( int i = 0; i < surfaces.Num( ); ++i ) {
		const modelSurface_t &surface = surfaces[ i ];
		const srfTriangles_t *source  = surface.geometry;
		srfTriangles_t		 *tri;
		if ( create ) {
			tri					 = R_AllocStaticTriSurf( );
			tri->deformedSurface = true;
			tri->numIndexes		 = source->numIndexes;
			tri->indexes		 = source->indexes;
			tri->silIndexes		 = source->silIndexes;
			tri->numSilEdges	 = source->numSilEdges;
			tri->silEdges		 = source->silEdges;
			tri->numVerts		 = source->numVerts;
			R_AllocStaticTriSurfVerts( tri, tri->numVerts );
			SIMDProcessor->Memcpy( tri->verts, source->verts, tri->numVerts * sizeof( idDrawVert ) );
			modelSurface_t copy = surface;
			copy.geometry		= tri;
			snapshot->surfaces.Append( copy );
		} else {
			tri = snapshot->surfaces[ i ].geometry;
			R_FreeStaticTriSurfVertexCaches( tri );
			R_TemporalPresentation_CapturePreviousPositions( tri );
		}
		tri->deformedFrame		  = tr.frameCount;
		tri->facePlanesCalculated = false;
		tri->tangentsCalculated	  = source->tangentsCalculated;
		for ( int j = 0; j < tri->numVerts; ++j ) {
			const idVec3 &rest	= source->verts[ j ].xyz;
			tri->verts[ j ].xyz = WindPosition( rest, localWind, weights[ index++ ], phase + localWave * rest );
		}
		R_BoundTriSurf( tri );
		R_TemporalPresentation_MarkPositionsDrawn( tri );
		snapshot->bounds += tri->bounds;
	}
	++windFrame.models;
	windFrame.vertices += index;
	windFrame.micros += R_RendererMetrics_CpuClock( ) - start;
	return snapshot;
}
}

bool R_WindSnapshotCurrent( const idRenderModel *model, const renderEntity_t *ent, const viewDef_t *view ) {
	const idRenderModelWindSnapshot *snapshot = dynamic_cast<const idRenderModelWindSnapshot *>( model );
	return snapshot && snapshot->sample == WindSample( ent, view );
}

bool R_IsWindModel( const idRenderModel *model ) {
	return dynamic_cast<const idRenderModelWind *>( model ) != NULL;
}
