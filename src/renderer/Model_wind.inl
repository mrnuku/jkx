// Copyright (C) 2026 JKX
// CPU vegetation snapshots. The immutable model owns the topology, as for liquid surfaces.
#include "TemporalPresentation.h"
#include "RendererMetrics.h"

idCVar r_wind( "r_wind", "1", CVAR_RENDERER | CVAR_BOOL | CVAR_ARCHIVE, "Animate wind-enabled models" );
idCVar r_windStrength( "r_windStrength", "1", CVAR_RENDERER | CVAR_FLOAT, "Vegetation displacement scale", 0.0f, 2.0f );
static idCVar r_windSpeed( "r_windSpeed", "1", CVAR_RENDERER | CVAR_FLOAT, "Vegetation wave speed", 0.0f, 5.0f );
static idCVar r_windPeriod( "r_windPeriod", "10", CVAR_RENDERER | CVAR_FLOAT, "Wind rotation period in seconds", 1.0f,
							120.0f );

static idCVar r_windFullRate( "r_windFullRate", "0", CVAR_RENDERER | CVAR_BOOL, "Sample wind at every new view time" );
static idCVar r_windTrace( "r_windTrace", "0", CVAR_RENDERER | CVAR_BOOL, "Trace local vegetation sources" );
static idCVar r_windInteraction( "r_windInteraction", "1", CVAR_RENDERER | CVAR_BOOL, "Local vegetation disturbances" );
static idCVar r_windInteractionStrength( "r_windInteractionStrength", "1", CVAR_RENDERER | CVAR_FLOAT,
										 "Local bend strength", 0, 2 );
static idCVar r_surfaceSprites( "r_surfaceSprites", "1", CVAR_RENDERER | CVAR_BOOL,
								"Display converted surface sprites" );
static idCVar r_surfaceSpriteDistance( "r_surfaceSpriteDistance", "2", CVAR_RENDERER | CVAR_FLOAT,
									   "Surface sprite range multiplier", 0.25f, 8.0f );
idCVar		  r_surfaceSpriteShadows( "r_surfaceSpriteShadows", "1", CVAR_RENDERER | CVAR_BOOL,
									  "Cast shadows from surface sprites" );

void idRenderWorldLocal::AddWindImpulse( const windImpulse_t &input ) {
	if ( !r_wind.GetBool( ) || !r_windInteraction.GetBool( ) || input.radius <= 0 ) {
		return;
	}
	R_RenderThread_SyncFrontEnd( "vegetation impulse" );
	if ( r_windTrace.GetBool( ) ) {
		common->Printf( "wind impulse time=%d kind=%d key=%d origin=%s radius=%.1f strength=%.2f\n", input.time,
						int( input.kind ), input.key, input.origin.ToString( 1 ), input.radius, input.strength );
	}
	int	  least = -1;
	float score = 1e10f;
	for ( int i = windImpulses.Num( ) - 1; i >= 0; i-- ) {
		windImpulse_t &old = windImpulses[ i ];
		const int	   age = input.time - old.time;
		if ( age < 0 || age > 1200 ) {
			windImpulses.RemoveIndex( i );
			continue;
		}
		if ( input.key >= 0 && old.kind == input.kind && old.key == input.key &&
			 ( age > 300 || ( old.origin - input.origin ).LengthSqr( ) < old.radius * old.radius * 0.15f ) ) {
			old = input;
			return;
		}
	}
	if ( windImpulses.Num( ) < windImpulses.Max( ) ) {
		windImpulses.Append( input );
		return;
	}
	for ( int i = 0; i < windImpulses.Num( ); i++ ) {
		const windImpulse_t &old	  = windImpulses[ i ];
		const float			 priority = old.strength * ( 1200 - ( input.time - old.time ) );
		if ( priority < score ) {
			least = i;
			score = priority;
		}
	}
	if ( input.strength * 1200 > score ) {
		windImpulses[ least ] = input;
	}
}

namespace {
struct windField_t {
	idStaticList<const windImpulse_t *, 128> sources;
	int										 time;

	void Gather( const viewDef_t *view, const idBounds &box, int now ) {
		time = now;
		if ( !view || !view->renderWorld || !r_wind.GetBool( ) || !r_windInteraction.GetBool( ) ||
			 r_windInteractionStrength.GetFloat( ) == 0 ) {
			return;
		}
		idRenderWorldLocal *world = view->renderWorld;
		for ( int i = 0; i < world->windImpulses.Num( ); i++ ) {
			const windImpulse_t &s = world->windImpulses[ i ];
			if ( now < s.time || now - s.time > 1200 || box.ShortestDistance( s.origin ) > s.radius ) {
				continue;
			}
			const int from = world->PointInArea( s.origin );
			const int to   = world->PointInArea( box.GetCenter( ) );
			if ( from >= 0 && to >= 0 && from != to && !world->AreasAreConnected( from, to, PS_BLOCK_VIEW ) ) {
				continue;
			}
			// Reject occluded model centers. Large cells can straddle walls so
			// use their nearest point rather than tracing to a distant centroid.
			idVec3 point = s.origin;
			for ( int axis = 0; axis < 3; axis++ ) {
				point[ axis ] = idMath::ClampFloat( box[ 0 ][ axis ], box[ 1 ][ axis ], point[ axis ] );
			}
			modelTrace_t trace;
			if ( ( point - s.origin ).LengthSqr( ) > 1 && world->FastWorldTrace( trace, s.origin, point ) ) {
				continue;
			}
			sources.Append( &s );
		}
	}

	idVec3 Bend( const idVec3 &point ) const {
		idVec3 result = vec3_origin;
		for ( int i = 0; i < sources.Num( ); i++ ) {
			const windImpulse_t &s		= *sources[ i ];
			idVec3				 radial = point - s.origin;
			const float			 d2		= radial.LengthSqr( );
			if ( d2 >= s.radius * s.radius ) {
				continue;
			}
			const float distance = radial.Normalize( );
			const bool	pulse	 = s.kind >= WIND_BLAST;
			const float age		 = ( time - s.time ) * 0.001f - ( pulse ? distance / 1600 : 0 );
			if ( age < 0 ) {
				continue;
			}
			const float t = age / ( pulse ? 0.76f : 0.42f );
			if ( t >= 1 ) {
				continue;
			}
			float  amount	 = ( 1 - distance / s.radius ) * s.strength * ( 1 - t ) * ( 1 - t ) * idMath::Cos( t * 5 );
			idVec3 direction = s.direction;
			if ( s.kind == WIND_PUSH || s.kind == WIND_PULL ) {
				amount *= idMath::ClampFloat( 0, 1, ( radial * s.direction - 0.55f ) * 4 );
				direction = radial * ( s.kind == WIND_PULL ? -1.0f : 1.0f );
			} else if ( s.kind == WIND_BLAST ) {
				direction = radial;
			} else if ( s.kind != WIND_SABER ) {
				direction = radial * 0.75f + direction * 0.5f;
			}
			result += direction * amount;
		}
		result.z = 0;
		result *= r_windInteractionStrength.GetFloat( );
		if ( result.LengthSqr( ) > 1 ) {
			result.Normalize( );
		}
		return result;
	}
};

struct windFrame_t {
	int				   frame;
	idVec3			   direction;
	float			   phase;
	int				   models;
	int				   cards;
	int				   vertices;
	unsigned long long micros;
};

windFrame_t windFrame;

void ReportCells( );
void WindReport( const idCmdArgs &args ) {
	if ( args.Argc( ) > 1 ) {
		ReportCells( );
	}
	if ( windFrame.frame == tr.frameCount && r_wind.GetBool( ) ) {
		common->Printf( "wind frame=%d models=%d vertices=%d vertexBytes=%d cpuUs=%llu\n", windFrame.frame,
						windFrame.models, windFrame.vertices, windFrame.vertices * int( sizeof( idDrawVert ) ),
						windFrame.micros );
		common->Printf( "foliage cards=%d\n", windFrame.cards );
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
	int capacity = 0;
	bool grouped  = false;
};

// Keep a single pose across the depth, shadow and color passes. Stagger the
// 32 ms sampling windows so updating one tree never invalidates the forest.
int WindSample( const renderEntity_t *ent, const viewDef_t *view, bool grouped = false ) {
	if ( r_windFullRate.GetBool( ) ) {
		return WindTime( view );
	}
	return ( WindTime( view ) + ( grouped ? 0 : ent->entityNum & 31 ) ) / 32;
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
	idRenderModelWind( const char *profile, const idVec4 &root ) : sharedRoot( root ) {
		const bool tree	 = sharedRoot.w > 0 || !idStr::Icmp( profile, "tree" );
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
		return bounds.Expand( 5.0f * amplitude * Max( sharedRoot.w, bounds[ 1 ].z - bounds[ 0 ].z ) );
	}

	idRenderModel *InstantiateDynamicModel( const renderEntity_t *ent, const viewDef_t *view,
											idRenderModel *cached ) override;

private:
	void BuildWeights( );
	idVec4		  sharedRoot;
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
	windField_t	  field;
	windImpulse_t pulse = { vec3_origin, direction, 200, 1, 100, -1, WIND_PUSH };
	field.sources.Append( &pulse );
	field.time			 = 100;
	const bool delayed	 = field.Bend( root ) == vec3_origin;
	field.time			 = 130;
	const bool outward	 = field.Bend( root ).x > 0 && field.Bend( -root ) == vec3_origin;
	pulse.kind			 = WIND_PULL;
	const bool inward	 = field.Bend( root ).x < 0;
	pulse.kind			 = WIND_BLAST;
	const bool radial	 = field.Bend( -root ).x < 0 && field.Bend( idVec3( 0, 0, 300 ) ) == vec3_origin;
	field.time			 = 1400;
	const bool recovered = field.Bend( root ) == vec3_origin;
	const bool ok		 = delayed && outward && inward && radial && recovered && WindWeight( root, 100, 0.02f ) == 0 &&
						   weight == 2 && WindPosition( tip, vec3_origin, weight, 1 ) == tip &&
						   peak.Compare( idVec3( 2, 0, 100 ), 0.001f ) &&
						   WindPosition( tip, direction, weight, -idMath::HALF_PI ).x < 0 &&
						   WindPosition( tip, direction, weight, idMath::HALF_PI ) == peak;
	common->Printf( "windSelfTest %s\n", ok ? "passed" : "failed" );
}

// X-Ray's vegetation exporter averages relative height and radial distance.
// Compute this after surface splitting, using the same root for every material.
void idRenderModelWind::BuildWeights( ) {
	idVec3 root		   = bounds.GetCenter( );
	root.z			   = bounds[ 0 ].z;
	// Split BSP pieces use the same tree-space pivot in their respective local coordinates.
	if ( sharedRoot.w > 0 ) {
		root = sharedRoot.ToVec3( );
	}
	const float height = sharedRoot.w > 0 ? sharedRoot.w : Max( 0.001f, bounds[ 1 ].z - root.z );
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
	snapshot->grouped = sharedRoot.w > 0;
	snapshot->sample  = WindSample( ent, view, snapshot->grouped );
	const idVec3 wave( 0.003f, 0.0033f, 0.0003f );
	const idVec3 localWave = wave * ent->axis;
	const idVec3 localWind = windFrame.direction * ent->axis;
	const float	 phase	   = windFrame.phase * frequency + wave * ent->origin;
	int			 index	   = 0;
	windField_t	 field;
	idBounds	 world;
	world.FromTransformedBounds( bounds, ent->origin, ent->axis );
	field.Gather( view, world, WindTime( view ) );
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
			if ( field.sources.Num( ) ) {
				tri->verts[ j ].xyz += ( field.Bend( ent->origin + rest * ent->axis ) * ent->axis.Transpose( ) ) *
									   ( weights[ index - 1 ] * 2.5f );
			}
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

// Compact world-space rest instances. A future vertex path can consume the
// same anchors, widths, signed heights and bounded field directly.
struct foliageCard_t {
	idVec3 anchor;
	idVec3 side;
	float  height;
	float  fade;
	byte   rgb[ 3 ];
};

class idRenderModelFoliage final : public idRenderModelStatic {
	idList<glIndex_t>	  topology;
	idList<foliageCard_t> cards;
	const idMaterial	 *material = NULL;
	float				  start;
	float				  end;
	float				  flex;
	float				  idle;

public:
	dynamicModel_t IsDynamicModel( ) const override {
		return DM_CONTINUOUS;
	}

	void PurgeModel( ) override {
		cards.Clear( );
		topology.Clear( );
		idRenderModelStatic::PurgeModel( );
	}

	void TouchData( ) override {
		if ( material ) {
			declManager->FindMaterial( material->GetName( ) );
		}
	}

	void InitFromFile( const char *file ) override {
		const idStr path = file;
		InitEmpty( path );
		reloadable = true;
		material   = NULL;
		idLexer input( LEXFL_NOERRORS | LEXFL_NOSTRINGCONCAT | LEXFL_ALLOWPATHNAMES );
		idToken token;
		if ( !input.LoadFile( path ) || !input.ReadToken( &token ) ) {
			MakeDefaultModel( );
			return;
		}
		material = declManager->FindMaterial( token );
		start	 = input.ParseFloat( );
		end		 = input.ParseFloat( );
		flex	 = input.ParseFloat( );
		idle	 = input.ParseFloat( );
		bounds.Clear( );
		while ( input.ReadToken( &token ) && cards.Num( ) < 8000 ) {
			input.UnreadToken( &token );
			foliageCard_t &card = cards.Alloc( );
			for ( int i = 0; i < 3; i++ ) {
				card.anchor[ i ] = input.ParseFloat( );
			}
			const float width = input.ParseFloat( );
			card.height		  = input.ParseFloat( );
			const float angle = input.ParseFloat( );
			card.side.Set( idMath::Cos( angle ), idMath::Sin( angle ), 0 );
			card.side *= width * 0.5f;
			card.fade = input.ParseFloat( );
			for ( int i = 0; i < 3; i++ ) {
				card.rgb[ i ] = byte( input.ParseInt( ) );
			}
			bounds += idBounds( card.anchor ).Expand( idMath::Fabs( width ) + idMath::Fabs( card.height ) * 2 );
			if ( input.HadError( ) ) {
				break;
			}
		}
		topology.SetNum( cards.Num( ) * 6 );
		for ( int i = 0; i < cards.Num( ); i++ ) {
			const int order[] = { 0, 1, 2, 0, 2, 3 };
			for ( int j = 0; j < 6; j++ ) {
				topology[ i * 6 + j ] = i * 4 + order[ j ];
			}
		}
		if ( !cards.Num( ) || input.HadError( ) || start <= 0 || end <= start ) {
			common->Warning( "Invalid sprite cell %s", file );
			MakeDefaultModel( );
		}
	}

	// A cell whose last card faded cannot publish an empty caster.
	// A failed caster cache sends the entire sun back to stencil shadows.
	bool Visible( const viewDef_t *view ) const {
		if ( !r_surfaceSprites.GetBool( ) || !view ) {
			return false;
		}
		const float	 scale	= r_surfaceSpriteDistance.GetFloat( );
		const float	 cutoff = end * scale;
		const idVec3 eye	= tr.primaryRenderView.vieworg;
		if ( bounds.ShortestDistance( eye ) >= cutoff ) {
			return false;
		}
		const float range = Min( 1.0f, 250 / ( ( end - start ) * scale ) );
		const float span  = ( end * end - start * start ) * scale * scale;
		for ( int i = 0; i < cards.Num( ); i++ ) {
			const foliageCard_t &card = cards[ i ];
			if ( ( card.anchor - eye ).LengthSqr( ) < cutoff * cutoff - span * ( 1 - range ) * card.fade ) {
				return true;
			}
		}
		return false;
	}

	idRenderModel *InstantiateDynamicModel( const renderEntity_t *ent, const viewDef_t *view,
											idRenderModel *cached ) override {
		const unsigned long long begin = R_RendererMetrics_CpuClock( );
		UpdateWind( view );
		idRenderModelWindSnapshot *snapshot = static_cast<idRenderModelWindSnapshot *>( cached );
		if ( snapshot && snapshot->capacity != cards.Num( ) ) {
			delete snapshot;
			snapshot = NULL;
		}
		if ( !snapshot ) {
			snapshot = new idRenderModelWindSnapshot;
			snapshot->InitEmpty( "_sprites" );
			snapshot->capacity	   = cards.Num( );
			modelSurface_t surface = { };
			surface.shader		   = material;
			surface.geometry	   = R_AllocStaticTriSurf( );
			R_AllocStaticTriSurfVerts( surface.geometry, cards.Num( ) * 4 );
			surface.geometry->deformedSurface = true;
			surface.geometry->indexes		  = topology.Ptr( );
			snapshot->surfaces.Append( surface );
		}
		snapshot->sample	= WindSample( ent, view );
		snapshot->bounds	= bounds;
		srfTriangles_t *tri = snapshot->surfaces[ 0 ].geometry;
		R_FreeStaticTriSurfVertexCaches( tri );
		tri->indexes			  = topology.Ptr( );
		tri->bounds				  = bounds;
		tri->numIndexes			  = 0;
		tri->numVerts			  = 0;
		tri->tangentsCalculated	  = true;
		tri->facePlanesCalculated = false;
		tri->deformedFrame		  = tr.frameCount;
		const float scale		  = r_surfaceSpriteDistance.GetFloat( );
		const float far2		  = end * end * scale * scale;
		const float inv			  = 1 / ( far2 - start * start * scale * scale );
		const float range		  = Min( 1.0f, 250 / ( ( end - start ) * scale ) );
		windField_t field;
		field.Gather( view, bounds, WindTime( view ) );
		for ( int i = 0; i < cards.Num( ); i++ ) {
			const foliageCard_t &card = cards[ i ];
			const float			 d2	  = ( card.anchor - tr.primaryRenderView.vieworg ).LengthSqr( );
			const float alpha = idMath::ClampFloat( 0, 1, ( ( far2 - d2 ) * inv - ( 1 - range ) * card.fade ) / range );
			if ( alpha <= 0 ) {
				continue;
			}
			idVec3 tip = card.anchor;
			tip.z += card.height;
			if ( r_wind.GetBool( ) && r_windStrength.GetFloat( ) > 0 ) {
				const float phase = windFrame.phase * ( card.height > 0 ? 3.8f : 1.9f ) +
									card.anchor * idVec3( 0.003f, 0.0033f, 0.0003f );
				tip				  = WindPosition( tip, windFrame.direction,
												  idMath::Fabs( card.height ) * ( flex * 0.36f + idle * 0.1f ), phase );
				tip += field.Bend( ( card.anchor + tip ) * 0.5f ) * ( idMath::Fabs( card.height ) * flex );
			}
			tri->numIndexes += 6;
			for ( int j = 0; j < 4; j++ ) {
				idDrawVert &v = tri->verts[ tri->numVerts++ ];
				v.Clear( );
				const bool right = j == 1 || j == 2;
				v.xyz			 = ( j < 2 ? card.anchor : tip ) + ( right ? card.side : -card.side ) * alpha;
				v.st.Set( right ? 1 : 0, j < 2 ? 1 : 0 );
				v.SetNormal( 0, 0, 1 );
				v.SetTangent( 1, 0, 0 );
				v.SetBiTangent( 0, 1, 0 );
				for ( int k = 0; k < 3; k++ ) {
					v.color[ k ] = card.rgb[ k ];
				}
				v.color[ 3 ] = 255;
			}
		}
		windFrame.cards += tri->numVerts / 4;
		windFrame.vertices += tri->numVerts;
		windFrame.micros += R_RendererMetrics_CpuClock( ) - begin;
		return snapshot;
	}
};

void ReportCells( ) {
	R_RenderThread_SyncFrontEnd( "wind counters" );
	int total	  = 0;
	int active	  = 0;
	int drawn	  = 0;
	int cards	  = 0;
	int displaced = 0;
	int tinted	  = 0;
	if ( !tr.primaryWorld ) {
		return;
	}
	for ( int i = 0; i < tr.primaryWorld->entityDefs.Num( ); i++ ) {
		const idRenderEntityLocal *def = tr.primaryWorld->entityDefs[ i ];
		if ( !def || !dynamic_cast<const idRenderModelFoliage *>( def->parms.hModel ) ) {
			continue;
		}
		total++;
		const renderEntity_t &cell = def->parms;
		if ( cell.origin != vec3_origin ) {
			displaced++;
		}
		if ( cell.brightSkinColor != vec4_origin || cell.rimlightColor != vec4_origin ||
			 cell.outlineColor != vec4_origin || cell.flatDiffuseColor != vec4_origin ) {
			tinted++;
		}
		if ( def->dynamicModel ) {
			active++;
			if ( def->dynamicModel->NumSurfaces( ) > 0 ) {
				const srfTriangles_t *tri = def->dynamicModel->Surface( 0 )->geometry;
				cards += tri->numVerts / 4;
				if ( tri->ambientViewCount == tr.viewCount ) {
					drawn++;
				}
			}
		}
	}
	common->Printf( "wind cell state displaced=%d tinted=%d\n", displaced, tinted );
	common->Printf( "wind cells=%d active=%d drawn=%d cachedCards=%d eye=%s enabled=%d range=%.1f\n", total, active,
					drawn, cards, tr.primaryRenderView.vieworg.ToString( ), r_surfaceSprites.GetBool( ),
					r_surfaceSpriteDistance.GetFloat( ) );
}
}

bool R_FoliageCulled( const idRenderModel *model, const viewDef_t *view, bool collision, renderEntity_t &parms ) {
	const idRenderModelFoliage *cell = dynamic_cast<const idRenderModelFoliage *>( model );
	if ( cell ) {
		parms.noShadow = !r_surfaceSpriteShadows.GetBool( );
	}
	return cell && ( collision || !cell->Visible( view ) );
}

bool R_WindSnapshotCurrent( const idRenderModel *model, const renderEntity_t *ent, const viewDef_t *view ) {
	const idRenderModelWindSnapshot *snapshot = dynamic_cast<const idRenderModelWindSnapshot *>( model );
	return snapshot && snapshot->sample == WindSample( ent, view, snapshot->grouped );
}

bool R_IsWindModel( const idRenderModel *model ) {
	return dynamic_cast<const idRenderModelWind *>( model ) != NULL;
}
