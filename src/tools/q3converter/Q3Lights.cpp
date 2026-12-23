#include "Q3Lights.h"
#include "Q3SourceGrid.h"
#include "Q3TriangleTrace.h"
#include "Q3Geometry.h"
#include "Q3Proc.h"
#include "../../idlib/math/ProjectedLightRay.h"
#include <float.h>
#include <math.h>

namespace q3converter {
namespace {
constexpr double LIGHT_RAY_RECEIVER_MARGIN = 1.0;
constexpr double LIGHT_RAY_DEPTH_PADDING   = 8.0 + LIGHT_RAY_RECEIVER_MARGIN;

static bool Scalar( const entityView_t &source, int entity, const char *key, float &value ) {
	bool found;
	return source.Scalar( entity, key, value, found );
}

static bool Integer( const entityView_t &source, int entity, const char *key, int maximum, int &value ) {
	float number = float( value );
	if ( !Scalar( source, entity, key, number ) || double( number ) < 0 || double( number ) > double( maximum ) ) {
		return false;
	}
	const int converted = int( number );
	if ( number != float( converted ) ) {
		return false;
	}
	value = converted;
	return true;
}

static bool SameValue( const entityView_t &source, const entityString_t &left, const entityString_t &right ) {
	if ( left.length != right.length ) {
		return false;
	}
	const char *a = source.StringData( left );
	const char *b = source.StringData( right );
	for ( int i = 0; i < left.length; ++i ) {
		const unsigned char first  = static_cast<unsigned char>( a[ i ] );
		const unsigned char second = static_cast<unsigned char>( b[ i ] );
		if ( ( first >= 'A' && first <= 'Z' ? first + 'a' - 'A' : first ) !=
			 ( second >= 'A' && second <= 'Z' ? second + 'a' - 'A' : second ) ) {
			return false;
		}
	}
	return true;
}
} // namespace

static bool WorldLightBounds( const bspModel_t &world, float origin[ 3 ], float radius[ 3 ] ) {
	for ( int axis = 0; axis < 3; ++axis ) {
		const double lo		= world.minimum[ axis ];
		const double hi		= world.maximum[ axis ];
		const double extent = ( hi - lo ) * 0.5 + 64;
		if ( !( lo <= hi && lo >= -FLT_MAX && hi <= FLT_MAX && extent <= FLT_MAX ) ) {
			return false;
		}
		origin[ axis ] = float( ( lo + hi ) * 0.5 );
		radius[ axis ] = float( extent );
	}
	return true;
}

// Window shafts have vertical sides and sloped caps. Project up onto each cap
// to find the direction back to the opening, independent of face winding.
bool RecoverShaftSun( const bspView_t &bsp, const sourceGridView_t &grid, const bspModel_t &world,
					  const float anchor[ 3 ], uint64_t &work, sunLight_t &out, idList<int> &shafts ) {
	const int	   cells = grid.Layout( ).cellCount;
	const uint64_t cost	 = uint64_t( world.surfaceCount ) * 3 + cells;
	if ( cost > work ) {
		return false;
	}
	work -= cost;
	idList<int> faces;
	double		sum[ 3 ] = { };
	int			caps	 = 0;
	int			sides	 = 0;
	for ( int i = 0; i < world.surfaceCount; ++i ) {
		const int	 index = world.firstSurface + i;
		bspSurface_t surface;
		bspShader_t	 shader;
		if ( !bsp.ReadSurface( index, surface ) || !bsp.ReadShader( surface.shader, shader ) ) {
			return false;
		}
		if ( idStr::Icmp( shader.name, "textures/common/dark_dust" ) != 0 ) {
			continue;
		}
		bspVertex_t vertex;
		if ( surface.type != MST_PLANAR || surface.vertexCount < 3 || !bsp.ReadVertex( surface.firstVertex, vertex ) ) {
			return false;
		}
		faces.Append( index );
		const float *n = vertex.normal;
		if ( fabsf( n[ 2 ] ) < 0.01f ) {
			++sides;
			continue;
		}
		if ( fabsf( n[ 2 ] ) > 0.99f ) {
			continue;
		}
		const double horizontal = sqrt( n[ 0 ] * n[ 0 ] + n[ 1 ] * n[ 1 ] );
		if ( !( horizontal > 0 ) ) {
			return false;
		}
		const double ray[ 3 ] = { -n[ 0 ] * n[ 2 ] / horizontal, -n[ 1 ] * n[ 2 ] / horizontal, horizontal };
		if ( caps && ( ray[ 0 ] * sum[ 0 ] + ray[ 1 ] * sum[ 1 ] + ray[ 2 ] * sum[ 2 ] ) < 0.998 * caps ) {
			return false;
		}
		for ( int axis = 0; axis < 3; ++axis ) {
			sum[ axis ] += ray[ axis ];
		}
		++caps;
	}
	sunLight_t light;
	if ( caps < 3 || sides < 6 || !WorldLightBounds( world, light.origin, light.radius ) ) {
		return false;
	}
	const double length = sqrt( sum[ 0 ] * sum[ 0 ] + sum[ 1 ] * sum[ 1 ] + sum[ 2 ] * sum[ 2 ] );
	// Require independent grid evidence within five degrees. Window light varies
	// across cells, so use the matching direct samples rather than ambient.
	double color[ 3 ] = { };
	int	   matches	  = 0;
	for ( int i = 0; i < cells; ++i ) {
		sourceGridCell_t cell;
		if ( !grid.ReadCell( i, cell ) ) {
			return false;
		}
		if ( cell.styles[ 0 ] != 0 || !( cell.direct[ 0 ][ 0 ] || cell.direct[ 0 ][ 1 ] || cell.direct[ 0 ][ 2 ] ) ) {
			continue;
		}
		double d[ 3 ];
		cell.Direction( d );
		if ( d[ 0 ] * sum[ 0 ] + d[ 1 ] * sum[ 1 ] + d[ 2 ] * sum[ 2 ] < 0.9962 * length ) {
			continue;
		}
		for ( int axis = 0; axis < 3; ++axis ) {
			color[ axis ] += cell.direct[ 0 ][ axis ];
		}
		++matches;
	}
	if ( matches < 64 ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		light.radius[ axis ] += fabsf( anchor[ axis ] - light.origin[ axis ] );
		light.origin[ axis ]	= anchor[ axis ];
		light.direction[ axis ] = float( sum[ axis ] / length );
		light.color[ axis ]		= float( color[ axis ] / ( 510.0 * matches ) );
	}
	shafts.Swap( faces );
	out = light;
	return true;
}

// Count spatial samples, not unique palette entries. A repeated direction AND color
// can recover a baked sun even when its shader directive was stripped.
bool RecoverGridSun( const sourceGridView_t &grid, const bspModel_t &world, const float anchor[ 3 ], uint64_t &work,
					 sunLight_t &out ) {
	const sourceGridLayout_t &layout = grid.Layout( );
	sunLight_t				  light;
	if ( layout.cellCount < 64 || uint64_t( layout.cellCount ) * 2 > work ||
		 !WorldLightBounds( world, light.origin, light.radius ) ) {
		return false;
	}
	work -= uint64_t( layout.cellCount ) * 2;
	sourceGridCell_t candidate = { };
	int				 balance   = 0;
	int				 lit	   = 0;
	int				 matches   = 0;
	// Majority vote in constant space, then verify consensus.
	for ( int pass = 0; pass < 2; ++pass ) {
		for ( int i = 0; i < layout.cellCount; ++i ) {
			sourceGridCell_t cell;
			if ( !grid.ReadCell( i, cell ) ) {
				return false;
			}
			if ( cell.styles[ 0 ] != 0 ||
				 !( cell.direct[ 0 ][ 0 ] || cell.direct[ 0 ][ 1 ] || cell.direct[ 0 ][ 2 ] ) ) {
				continue;
			}
			const bool same = memcmp( candidate.latLong, cell.latLong, 2 ) == 0 &&
							  memcmp( candidate.direct[ 0 ], cell.direct[ 0 ], 3 ) == 0;
			if ( pass == 0 ) {
				++lit;
				if ( balance == 0 ) {
					candidate = cell;
					balance	  = 1;
				} else {
					balance += same ? 1 : -1;
				}
				continue;
			}
			if ( same ) {
				++matches;
			}
		}
	}
	double direction[ 3 ];
	candidate.Direction( direction );
	if ( matches < 64 || matches * 5LL < lit * 4LL || matches * 10LL < layout.cellCount || direction[ 2 ] <= 0 ) {
		return false;
	}
	// A parallel light's extent is independent of its direction. Anchor it at an
	// existing spawn so dmap never floods an otherwise empty sky compartment.
	for ( int axis = 0; axis < 3; ++axis ) {
		light.radius[ axis ] += fabsf( anchor[ axis ] - light.origin[ axis ] );
		light.origin[ axis ]	= anchor[ axis ];
		light.direction[ axis ] = float( direction[ axis ] );
		// Same gain as sky fills. Ambient remains a separate light.
		light.color[ axis ] = candidate.direct[ 0 ][ axis ] / 510.0f;
	}
	out = light;
	return true;
}

bool DecodeSunLight( const shaderView_t &source, int directive, const bspModel_t &world, sunLight_t &out ) {
	const shaderDirective_t *line = source.Directive( directive );
	if ( line == NULL || line->stage != -1 || line->tokenCount != 7 ||
		 source.LightingKind( directive ) != SHADER_LIGHT_SUN ) {
		return false;
	}
	float values[ 6 ];
	for ( int i = 0; i < 6; ++i ) {
		if ( !source.Number( line->firstToken + 1 + i, values[ i ] ) || ( i < 4 && values[ i ] < 0 ) ) {
			return false;
		}
	}
	double magnitudeSquared = 0;
	for ( int i = 0; i < 3; ++i ) {
		magnitudeSquared += double( values[ i ] ) * values[ i ];
	}
	sunLight_t light;
	if ( magnitudeSquared == 0 || !WorldLightBounds( world, light.origin, light.radius ) ) {
		return false;
	}
	const double gain = values[ 3 ] / ( 300.0 * sqrt( magnitudeSquared ) );
	for ( int i = 0; i < 3; ++i ) {
		light.color[ i ] = float( values[ i ] * gain );
	}
	const double radians   = 0.017453292519943295;
	const double azimuth   = fmod( values[ 4 ], 360.0 ) * radians;
	const double elevation = fmod( values[ 5 ], 360.0 ) * radians;
	light.direction[ 0 ]   = float( cos( azimuth ) * cos( elevation ) );
	light.direction[ 1 ]   = float( sin( azimuth ) * cos( elevation ) );
	light.direction[ 2 ]   = float( sin( elevation ) );
	out					   = light;
	return true;
}

bool BuildSkySurfaceFill( const surfaceMesh_t &mesh, const bspModel_t &world, float intensity, const float color[ 3 ],
						  const bspSettings_t &limits, uint64_t &remainingWork, sunLight_t &out ) {
	if ( !mesh.valid || mesh.sourceSurface < 0 || mesh.indices.Num( ) == 0 || mesh.indices.Num( ) % 3 != 0 ||
		 uint64_t( mesh.indices.Num( ) ) > remainingWork || !( intensity > 0 && intensity <= FLT_MAX ) ) {
		return false;
	}
	remainingWork -= uint64_t( mesh.indices.Num( ) );
	double weighted[ 3 ] = { };
	double largest[ 3 ]	 = { };
	double totalArea	 = 0;
	double largestArea	 = 0;
	for ( int first = 0; first < mesh.indices.Num( ); first += 3 ) {
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			return false;
		}
		for ( int corner = 0; corner < 3; ++corner ) {
			const int index = mesh.indices[ first + corner ];
			if ( index < 0 || index >= mesh.vertices.Num( ) ) {
				return false;
			}
		}
		const meshVertex_t &a = mesh.vertices[ mesh.indices[ first ] ];
		const meshVertex_t &b = mesh.vertices[ mesh.indices[ first + 1 ] ];
		const meshVertex_t &c = mesh.vertices[ mesh.indices[ first + 2 ] ];
		double				ab[ 3 ];
		double				ac[ 3 ];
		for ( int axis = 0; axis < 3; ++axis ) {
			ab[ axis ] = double( b.xyz[ axis ] ) - a.xyz[ axis ];
			ac[ axis ] = double( c.xyz[ axis ] ) - a.xyz[ axis ];
		}
		const double normal[ 3 ] = { ac[ 1 ] * ab[ 2 ] - ac[ 2 ] * ab[ 1 ], ac[ 2 ] * ab[ 0 ] - ac[ 0 ] * ab[ 2 ],
									 ac[ 0 ] * ab[ 1 ] - ac[ 1 ] * ab[ 0 ] };
		const double area = sqrt( normal[ 0 ] * normal[ 0 ] + normal[ 1 ] * normal[ 1 ] + normal[ 2 ] * normal[ 2 ] );
		if ( area <= 0.000002 ) {
			continue;
		}
		double facing = 0;
		for ( int axis = 0; axis < 3; ++axis ) {
			facing += normal[ axis ] * ( double( a.normal[ axis ] ) + b.normal[ axis ] + c.normal[ axis ] );
		}
		const double sign = facing < 0 ? -1 : 1;
		for ( int axis = 0; axis < 3; ++axis ) {
			weighted[ axis ] += sign * normal[ axis ];
			if ( area > largestArea ) {
				largest[ axis ] = sign * normal[ axis ];
			}
		}
		if ( area > largestArea ) {
			largestArea = area;
		}
		totalArea += area;
	}
	sunLight_t light;
	if ( !( totalArea > 0 && totalArea <= FLT_MAX ) || !WorldLightBounds( world, light.origin, light.radius ) ) {
		return false;
	}
	const double weightedLength =
		sqrt( weighted[ 0 ] * weighted[ 0 ] + weighted[ 1 ] * weighted[ 1 ] + weighted[ 2 ] * weighted[ 2 ] );
	const bool	  balanced = weightedLength < totalArea * 0.01;
	const double *normal   = balanced ? largest : weighted;
	const double  length   = balanced ? largestArea : weightedLength;
	light.sourceSkySurface = mesh.sourceSurface;
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( !( color[ axis ] >= 0 && color[ axis ] <= 1 ) ) {
			return false;
		}
		// The parallel Q4 light center points toward the sky, opposite to the receiver-facing normal.
		light.direction[ axis ] = normal[ axis ] == 0 ? 0 : float( -normal[ axis ] / length );
		light.color[ axis ]		= float( double( intensity ) * color[ axis ] / 510.0 );
	}
	out = light;
	return true;
}

bool SameSkySurfaceFill( const sunLight_t &first, const sunLight_t &second ) {
	if ( first.sourceSkySurface < 0 || second.sourceSkySurface < 0 ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( first.color[ axis ] != second.color[ axis ] ||
			 fabsf( first.direction[ axis ] - second.direction[ axis ] ) > 0.00001f ) {
			return false;
		}
	}
	return true;
}

bool DecodeAmbientLight( const entityView_t &source, const bspModel_t &world, ambientLight_t &out, bool academy ) {
	out = ambientLight_t( );
	if ( !source.IsValid( ) || source.Count( ) == 0 ) {
		return false;
	}
	float intensity = 0;
	bool  authored;
	if ( !source.Scalar( 0, "ambient", intensity, authored ) || intensity < 0 ) {
		return false;
	}
	// Academy compiles world minimum illumination into the BSP. Preserve that floor
	// as a native ambient contribution when there is no explicit ambient key.
	if ( academy && !authored && ( !source.Scalar( 0, "_minlight", intensity, authored ) || intensity < 0 ) ) {
		return false;
	}
	if ( !authored ) {
		return true;
	}
	float color[ 3 ] = { 1, 1, 1 };
	bool  found;
	if ( !source.Vector( 0, "_color", color, found ) ) {
		return false;
	}
	ambientLight_t light;
	if ( !WorldLightBounds( world, light.origin, light.radius ) ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		const double rgb = double( color[ axis ] ) * double( intensity ) / 255.0;
		if ( !( color[ axis ] >= 0 && rgb >= 0 && rgb <= FLT_MAX ) ) {
			return false;
		}
		light.color[ axis ] = float( rgb );
	}
	light.present = true;
	out			  = light;
	return true;
}

const modelLightSettings_t *FindModelLightSettings( const char *sourceModel ) {
	// lightfaces: rgbGen wave sin 0.5 0.005 0 50 (shaders/models.shader).
	// Authored relative modulation is one percent; enhance it to five percent at the same 50 Hz.
	static const modelLightSettings_t fixtures[] = { { "models/map_objects/cairn/floorlight.md3",
													   "models/map_objects/imp_mine/minelamp_on.tga",
													   "models/map_objects/cairn/lightfaces",
													   2,
													   256,
													   1024,
													   30,
													   1,
													   { 1, 1, 1 },
													   true,
													   50,
													   0.05f,
													   0,
													   "models/map_objects/cairn/lightfacesglow",
													   1.0f,
													   1.0f,
													   0.1f },
													 { "models/map_objects/cairn/light.md3",
													   "models/map_objects/imp_mine/minelamp_on.tga",
													   "models/map_objects/cairn/lightfaces",
													   2,
													   256,
													   1024,
													   30,
													   1,
													   { 1, 1, 1 },
													   true,
													   50,
													   0.05f,
													   0,
													   "models/map_objects/cairn/lightfacesglow",
													   1.0f,
													   1.0f,
													   0.15f } };

	if ( sourceModel == NULL ) {
		return NULL;
	}
	for ( const modelLightSettings_t &fixture : fixtures ) {
		if ( idStr::Icmp( sourceModel, fixture.sourceModel ) == 0 ) {
			return &fixture;
		}
	}
	return NULL;
}

const modelLightSettings_t *FindSurfaceFixtureSettings( const char *sourceMaterial ) {
	static const modelLightSettings_t panel = {
		NULL, NULL, "textures/impdetention/deathconlight", 1, 32, 1024, 30,	  1,   { 1, 1, 1 }, true, 0,
		0,	  0,	"textures/impdetention/deathconlight", 1, 1,  .1f,	true, true };
	return sourceMaterial != NULL && idStr::Icmp( sourceMaterial, panel.glowMaterial ) == 0 ? &panel : NULL;
}

const mapLightRemovalSettings_t *FindMapLightRemovals( const char *title, const char *map ) {
	static const mapLightRemoval_t kejimPost[] = {
		{ 942, 261, "doorlight1", "Authored doorway spot duplicates the masked wall-fixture heads" },
		{ 943, 261, "doorlight2", "Authored doorway spot duplicates the masked wall-fixture heads" } };
	static const mapLightRemovalSettings_t maps[] = {
		{ "jk2", "kejim_post", "7758dd300182c96fc99bba3aa65ef2fba48daacf77d10a66af3c98429725fa48", kejimPost,
		  sizeof( kejimPost ) / sizeof( kejimPost[ 0 ] ) } };
	if ( title == NULL || map == NULL ) {
		return NULL;
	}
	for ( const mapLightRemovalSettings_t &settings : maps ) {
		if ( idStr::Icmp( title, settings.title ) == 0 && idStr::Icmp( map, settings.map ) == 0 ) {
			return &settings;
		}
	}
	return NULL;
}

float ModelLightPulse( const modelLightSettings_t &settings, float seconds ) {
	return 1 + settings.pulseFraction * sinf( 6.28318530718f * ( settings.pulsePhase + seconds * settings.pulseHz ) );
}

bool ApplyModelLightSettings( const modelLightSettings_t &settings, lightProjector_t &spot ) {
	if ( !bspView_t::FloatIsFinite( settings.range ) || settings.range <= spot.nearDepth ||
		 !bspView_t::FloatIsFinite( settings.halfAngleDegrees ) || settings.halfAngleDegrees <= 0 ||
		 settings.halfAngleDegrees >= 85 || !bspView_t::FloatIsFinite( settings.intensity ) || settings.intensity < 0 ||
		 !bspView_t::FloatIsFinite( settings.pulseHz ) || settings.pulseHz < 0 ||
		 !bspView_t::FloatIsFinite( settings.pulseFraction ) || settings.pulseFraction < 0 ||
		 settings.pulseFraction > 1 || !bspView_t::FloatIsFinite( settings.pulsePhase ) || !( spot.targetDepth > 0 ) ) {
		return false;
	}
	lightProjector_t adjusted	 = spot;
	const double	 extent		 = spot.targetDepth * tan( settings.halfAngleDegrees * 0.017453292519943295 );
	double			 rightLength = 0;
	double			 upLength	 = 0;
	for ( int axis = 0; axis < 3; ++axis ) {
		rightLength += double( spot.right[ axis ] ) * spot.right[ axis ];
		upLength += double( spot.up[ axis ] ) * spot.up[ axis ];
	}
	rightLength = sqrt( rightLength );
	upLength	= sqrt( upLength );
	if ( !( rightLength > 0 && upLength > 0 ) ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( !bspView_t::FloatIsFinite( settings.color[ axis ] ) || settings.color[ axis ] < 0 ) {
			return false;
		}
		adjusted.right[ axis ] *= float( extent / rightLength );
		adjusted.up[ axis ] *= float( extent / upLength );
		adjusted.end[ axis ] = adjusted.direction[ axis ] * settings.range;
	}
	adjusted.farDepth = settings.range;
	spot			  = adjusted;
	return true;
}

const emissionMaskSettings_t *FindEmissionMaskSettings( const char *sourceMaterial ) {
	static const emissionMaskSettings_t profiles[] = {
		{ "textures/impdetention/light_white", "textures/impdetention/light_white", 0.40f, 0.50f, 1.0f, 1.25f },
		{ "textures/impdetention/light_blue", "textures/impdetention/light_blue", 0.45f, 0.65f, 1.0f, 1.25f, true },
		{ "textures/impdetention/light_red", "textures/impdetention/light_red", 0.45f, 0.65f, 1.0f, 1.25f, true },
		{ "textures/impdetention/doortrim01", "textures/impdetention/doortrim01", 0.42f, 0.70f, 1.0f, 1.25f },
		{ "textures/doomgiver/light_whited", "textures/doomgiver/light_whited_glow", 0.35f, 0.60f, 1.0f, 1.25f, true,
		  160 },
		{ "textures/kejim/bluelights", "textures/kejim/bluelightsglow", 0.32f, 0.55f, 1.0f, 1.25f, true, 90, 3, true },
		{ "textures/kejim/wallpanel03", "textures/kejim/wallpanel03glow", 0.32f, 0.55f, 1.0f, 1.25f, true, 90, 3,
		  true },
		{ "textures/kejim/metal1", "textures/kejim/metal1glow", 0.35f, 0.60f, 1.0f, 1.25f, true, 120 },
		{ "textures/kejim/greenlights", "textures/kejim/greenlightsglow", 0.32f, 0.55f, 1.0f, 1.25f, true, 90 },
		{ "textures/kejim/redlights", "textures/kejim/redlightsglow", 0.32f, 0.55f, 1.0f, 1.25f, true, 90 },
		{ "textures/kejim/kej_lights", "textures/kejim/kej_lights_glow", 0.30f, 0.55f, 1.0f, 1.25f, true, 120, 2 },
		{ "textures/kejim/lightpanel", "textures/kejim/lightpanelglow", 0.35f, 0.60f, 1.0f, 1.25f, true, 120, 2 },
		{ "textures/kejim/lightpanel02", "textures/kejim/lightpanel02glow", 0.35f, 0.60f, 1.0f, 1.25f, true, 120, 2 },
		{ "textures/kejim/strutlight", "textures/kejim/strutlightglow", 0.35f, 0.60f, 1.0f, 1.25f, true, 100, 2 },
		{ "textures/imp_mine/lights1", "textures/imp_mine/lights1", 0.47f, 0.68f, 1.0f, 1.25f, true, 90 } };
	if ( sourceMaterial != NULL ) {
		for ( const emissionMaskSettings_t &profile : profiles ) {
			if ( idStr::Icmp( sourceMaterial, profile.sourceMaterial ) == 0 ) {
				return &profile;
			}
		}
	}
	return NULL;
}

bool GenerateEmissionMask( idList<unsigned char> &rgba, int width, int height, const emissionMaskSettings_t &settings,
						   const bspSettings_t &limits, uint64_t &work, float tint[ 3 ] ) {
	if ( width <= 0 || height <= 0 || uint64_t( width ) * height * 4 != uint64_t( rgba.Num( ) ) ||
		 size_t( rgba.Num( ) ) > limits.memoryLimit || !bspView_t::FloatIsFinite( settings.blackLevel ) ||
		 !bspView_t::FloatIsFinite( settings.whiteLevel ) || !bspView_t::FloatIsFinite( settings.exponent ) ||
		 !bspView_t::FloatIsFinite( settings.blurSigma ) || settings.blurSigma < 0 || settings.blurSigma > 4 ||
		 settings.blackLevel < 0 || settings.whiteLevel > 1 || settings.blackLevel >= settings.whiteLevel ||
		 settings.exponent <= 0 ) {
		return false;
	}
	const int	   radius = int( ceilf( settings.blurSigma * 3 ) );
	const int	   count  = rgba.Num( ) / 4;
	const uint64_t cost	  = uint64_t( count ) * ( radius > 0 ? 1 + 2 * ( radius * 2 + 1 ) : 1 );
	if ( cost > work || ( radius > 0 && uint64_t( rgba.NumAllocated( ) ) + uint64_t( count ) * sizeof( float ) >
											limits.memoryLimit ) ) {
		return false;
	}
	uint64_t tintSum[ 3 ] = { };
	for ( int i = 0; i < rgba.Num( ); i += 4 ) {
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			return false;
		}
		--work;
		// Saturated panels can be bright even when perceptual luminance is low.
		const float levelSource =
			( settings.usePeakChannel ? Max( rgba[ i ], Max( rgba[ i + 1 ], rgba[ i + 2 ] ) )
									  : .2126f * rgba[ i ] + .7152f * rgba[ i + 1 ] + .0722f * rgba[ i + 2 ] ) /
			255.0f;
		const float level = fminf(
			1, fmaxf( 0, ( levelSource - settings.blackLevel ) / ( settings.whiteLevel - settings.blackLevel ) ) );
		const float			smooth = level * level * ( 3 - 2 * level );
		const unsigned char value =
			static_cast<unsigned char>( powf( smooth, settings.exponent ) * rgba[ i + 3 ] + .5f );
		if ( tint != NULL ) {
			for ( int channel = 0; channel < 3; ++channel ) {
				tintSum[ channel ] += uint64_t( rgba[ i + channel ] ) * value;
			}
		}
		rgba[ i ]	  = value;
		rgba[ i + 1 ] = value;
		rgba[ i + 2 ] = value;
		rgba[ i + 3 ] = 255;
	}
	if ( tint != NULL ) {
		const uint64_t brightest = Max( tintSum[ 0 ], Max( tintSum[ 1 ], tintSum[ 2 ] ) );
		if ( brightest == 0 ) {
			return false;
		}
		for ( int channel = 0; channel < 3; ++channel ) {
			tint[ channel ] = float( double( tintSum[ channel ] ) / double( brightest ) );
		}
	}
	if ( radius == 0 ) {
		return true;
	}
	float		weights[ 25 ];
	float		sum		 = 0;
	const float variance = fmaxf( .0001f, settings.blurSigma * settings.blurSigma );
	for ( int offset = -radius; offset <= radius; ++offset ) {
		const float weight		   = expf( -float( offset * offset ) / ( 2 * variance ) );
		weights[ offset + radius ] = weight;
		sum += weight;
	}
	for ( int i = 0; i <= 2 * radius; ++i ) {
		weights[ i ] /= sum;
	}
	idList<float> horizontal;
	horizontal.SetNum( count );
	for ( int pass = 0; pass < 2; ++pass ) {
		for ( int y = 0; y < height; ++y ) {
			if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
				return false;
			}
			for ( int x = 0; x < width; ++x ) {
				float value = 0;
				for ( int offset = -radius; offset <= radius; ++offset ) {
					// Periodic filtering keeps the shared tile seamless under native UV repeat.
					int sx = pass == 0 ? ( x + offset ) % width : x;
					int sy = pass == 0 ? y : ( y + offset ) % height;
					if ( sx < 0 ) {
						sx += width;
					}
					if ( sy < 0 ) {
						sy += height;
					}
					const float source = pass == 0 ? rgba[ ( sy * width + sx ) * 4 ] : horizontal[ sy * width + sx ];
					value += source * weights[ offset + radius ];
					--work;
				}
				if ( pass == 0 ) {
					horizontal[ y * width + x ] = value;
				} else {
					const unsigned char filtered = static_cast<unsigned char>( fminf( 255, fmaxf( 0, value ) ) + .5f );
					const int			pixel	 = ( y * width + x ) * 4;
					rgba[ pixel ]				 = filtered;
					rgba[ pixel + 1 ]			 = filtered;
					rgba[ pixel + 2 ]			 = filtered;
				}
			}
		}
	}
	return true;
}

bool ComposeEmissionProjection( const idList<unsigned char> &mask, int maskWidth, int maskHeight,
								idList<unsigned char> &ramp, int width, int height, const float uv[ 2 ][ 3 ],
								const bspSettings_t &limits, uint64_t &work ) {
	if ( width <= 0 || height <= 0 || maskWidth <= 0 || maskHeight <= 0 || uv == NULL ||
		 uint64_t( width ) * height * 4 != uint64_t( ramp.Num( ) ) ||
		 uint64_t( maskWidth ) * maskHeight * 4 != uint64_t( mask.Num( ) ) ||
		 uint64_t( ramp.NumAllocated( ) ) + mask.NumAllocated( ) > limits.memoryLimit ||
		 uint64_t( width ) * height * 5 > work || &mask == &ramp ) {
		return false;
	}
	for ( int axis = 0; axis < 2; ++axis ) {
		for ( int term = 0; term < 3; ++term ) {
			if ( !bspView_t::FloatIsFinite( uv[ axis ][ term ] ) || fabsf( uv[ axis ][ term ] ) > 65536 ) {
				return false;
			}
		}
	}
	for ( int y = 0; y < height; ++y ) {
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			return false;
		}
		for ( int x = 0; x < width; ++x ) {
			work -= 5;
			const double s	   = ( x + .5 ) / width;
			const double t	   = ( y + .5 ) / height;
			const double u	   = uv[ 0 ][ 0 ] * s + uv[ 0 ][ 1 ] * t + uv[ 0 ][ 2 ];
			const double v	   = uv[ 1 ][ 0 ] * s + uv[ 1 ][ 1 ] * t + uv[ 1 ][ 2 ];
			const double px	   = ( u - floor( u ) ) * maskWidth - .5;
			const double py	   = ( v - floor( v ) ) * maskHeight - .5;
			const int	 ix	   = int( floor( px ) );
			const int	 iy	   = int( floor( py ) );
			const double fx	   = px - ix;
			const double fy	   = py - iy;
			double		 value = 0;
			for ( int row = 0; row < 2; ++row ) {
				for ( int col = 0; col < 2; ++col ) {
					const int sx = ( ix + col + maskWidth ) % maskWidth;
					const int sy = ( iy + row + maskHeight ) % maskHeight;
					value += mask[ ( sy * maskWidth + sx ) * 4 ] / 255.0 * ( col == 0 ? 1 - fx : fx ) *
							 ( row == 0 ? 1 - fy : fy );
				}
			}
			if ( x == 0 || y == 0 || x == width - 1 || y == height - 1 ) {
				value = 0;
			}
			const int pixel = ( y * width + x ) * 4;
			for ( int channel = 0; channel < 3; ++channel ) {
				ramp[ pixel + channel ] = static_cast<unsigned char>( ramp[ pixel + channel ] * value + .5 );
			}
		}
	}
	return true;
}

const surfaceLightSettings_t &FindSurfaceLightSettings( const char *sourceMaterial ) {
	static const surfaceLightSettings_t defaultSettings = { NULL, 30.0f, { } };
	static const surfaceLightSettings_t fixtures[]		= {
		{ "textures/kejim/flatwhite",
		  defaultSettings.projectorSpreadDegrees,
		  { "fixture_flare", 8.0f, 0.25f, 0.875f, 4.0f, true } },
		{ "textures/kejim/flatwhite_half",
		  defaultSettings.projectorSpreadDegrees,
		  { "fixture_flare_half", 8.0f, 0.25f / 3.0f, 0.875f, 4.0f, true } },
		{ "textures/impdetention/light_white",
		  defaultSettings.projectorSpreadDegrees,
		  { },
		  0.0f,
		  0.65f,
		  18.0f,
		  0.40f } };
	for ( const surfaceLightSettings_t &fixture : fixtures ) {
		if ( idStr::Icmp( sourceMaterial, fixture.sourceMaterial ) == 0 ) {
			return fixture;
		}
	}
	return defaultSettings;
}

bool PlaceBoundSurfaceLight( mapSurfaceLight_t &light, int moverEntity, const float origin[ 3 ] ) {
	if ( light.boundMoverEntity >= 0 || moverEntity <= 0 || origin == NULL ) {
		return false;
	}
	mapSurfaceLight_t placed = light;
	for ( int axis = 0; axis < 3; ++axis ) {
		placed.origin[ axis ] += origin[ axis ];
		placed.projector.origin[ axis ] += origin[ axis ];
		if ( !bspView_t::FloatIsFinite( placed.origin[ axis ] ) ||
			 !bspView_t::FloatIsFinite( placed.projector.origin[ axis ] ) ) {
			return false;
		}
	}
	placed.boundMoverEntity = moverEntity;
	light					= placed;
	return true;
}

lightProjector_t SpotlightProjector( const retainedLight_t &light ) {
	lightProjector_t spot		= { };
	const float		 x			= light.direction[ 0 ];
	const float		 y			= light.direction[ 1 ];
	const float		 z			= light.direction[ 2 ];
	float			 right[ 3 ] = { y, -x, 0 };
	if ( fabsf( z ) > 0.99f ) {
		right[ 0 ] = -z;
		right[ 1 ] = 0;
		right[ 2 ] = x;
	}
	const float length = sqrtf( right[ 0 ] * right[ 0 ] + right[ 1 ] * right[ 1 ] + right[ 2 ] * right[ 2 ] );
	for ( int axis = 0; axis < 3; ++axis ) {
		right[ axis ]		   = right[ axis ] / length * light.targetRadius;
		spot.origin[ axis ]	   = light.origin[ axis ];
		spot.direction[ axis ] = light.direction[ axis ];
		spot.target[ axis ]	   = light.targetVector[ axis ];
		spot.right[ axis ]	   = right[ axis ];
		spot.end[ axis ]	   = light.direction[ axis ] * light.nativeRadius;
	}
	spot.up[ 0 ]	 = right[ 1 ] * z - right[ 2 ] * y;
	spot.up[ 1 ]	 = right[ 2 ] * x - right[ 0 ] * z;
	spot.up[ 2 ]	 = right[ 0 ] * y - right[ 1 ] * x;
	spot.targetDepth = light.targetDistance;
	spot.farDepth	 = light.nativeRadius;
	return spot;
}

static double ProjectorDot( const float a[ 3 ], const float b[ 3 ] ) {
	return double( a[ 0 ] ) * b[ 0 ] + double( a[ 1 ] ) * b[ 1 ] + double( a[ 2 ] ) * b[ 2 ];
}

bool SurfaceRectangleMaskBounds( const mapSurfaceLight_t &light, int bounds[ 2 ][ 2 ] ) {
	const lightProjector_t &spot = light.projector;
	float					relative[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		relative[ axis ] = light.flareCenter[ axis ] - spot.origin[ axis ];
	}
	const double faceDepth	 = ProjectorDot( relative, spot.direction );
	const double targetDepth = ProjectorDot( spot.target, spot.direction );
	if ( !( faceDepth > 0 && targetDepth > 0 ) ) {
		return false;
	}
	const double scale	= targetDepth / faceDepth;
	const float *axes[] = { spot.right, spot.up };
	for ( int axis = 0; axis < 2; ++axis ) {
		const float *basis			 = axes[ axis ];
		const double diameterSquared = 2 * ProjectorDot( basis, basis );
		if ( !( diameterSquared > 0 ) ) {
			return false;
		}
		const double sign = axis == 0 ? 1 : -1;
		const double center =
			.5 +
			sign * ( scale * ProjectorDot( relative, basis ) - ProjectorDot( spot.target, basis ) ) / diameterSquared;
		const double halfSpan =
			scale * ( fabs( ProjectorDot( light.flareRight, basis ) ) + fabs( ProjectorDot( light.flareUp, basis ) ) ) /
			diameterSquared;
		const double low  = fmax( 0, center - halfSpan );
		const double high = fmin( 1, center + halfSpan );
		if ( !( high - low >= 4.0 / surfaceRectangleMask_t::SIZE ) ) {
			return false;
		}
		const int begin = int( ceil( low * surfaceRectangleMask_t::SIZE ) );
		const int end	= int( floor( high * surfaceRectangleMask_t::SIZE ) );
		// Inset by three percent on each side, with at least a one-texel border.
		const int border	= Max( 1, int( ( end - begin ) * .03 + .5 ) );
		bounds[ axis ][ 0 ] = begin + border;
		bounds[ axis ][ 1 ] = end - border;
	}
	return true;
}

void GenerateSurfaceRectangleMask( surfaceRectangleMask_t &mask ) {
	// The Gaussian blur of a rectangle is separable. Cache the horizontal
	// and vertical coverage instead of storing a full image for every shape.
	constexpr int	radius = 6;
	constexpr float sigma  = 2;
	float			weights[ 2 * radius + 1 ];
	float			normalization = 0;
	for ( int offset = -radius; offset <= radius; ++offset ) {
		const float weight		   = expf( -float( offset * offset ) / ( 2 * sigma * sigma ) );
		weights[ offset + radius ] = weight;
		normalization += weight;
	}
	for ( int axis = 0; axis < 2; ++axis ) {
		for ( int x = 0; x < surfaceRectangleMask_t::SIZE; ++x ) {
			float sum = 0;
			for ( int offset = -radius; offset <= radius; ++offset ) {
				if ( x + offset >= mask.bounds[ axis ][ 0 ] && x + offset < mask.bounds[ axis ][ 1 ] ) {
					sum += weights[ offset + radius ];
				}
			}
			mask.coverage[ axis ][ x ] = static_cast<unsigned char>( sum * 255 / normalization + .5f );
		}
	}
}

bool SetSurfaceLightSourceOffset( mapSurfaceLight_t &light, float distance, const float wallAim[ 3 ],
								  float wallAperturePadding ) {
	lightProjector_t &spot		  = light.projector;
	const double	  oldDepth	  = ProjectorDot( spot.target, spot.direction );
	const double	  sourceDepth = light.apexOffset;
	if ( !( distance > 0 && distance <= 10000 && sourceDepth > 0 && oldDepth > 0 ) ) {
		return false;
	}
	float aim[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		aim[ axis ] = spot.direction[ axis ] + wallAim[ axis ];
	}
	const double aimLength = sqrt( ProjectorDot( aim, aim ) );
	const bool	 padRight  = ProjectorDot( spot.right, spot.right ) < ProjectorDot( spot.up, spot.up );
	const double shortLength =
		sqrt( padRight ? ProjectorDot( spot.right, spot.right ) : ProjectorDot( spot.up, spot.up ) );
	if ( !( aimLength > 0 && shortLength > 0 ) ) {
		return false;
	}
	const double scale		  = sourceDepth / oldDepth;
	const double paddingScale = 1 + wallAperturePadding / ( shortLength * scale );
	float		 move[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		const float target = float( distance * aim[ axis ] / aimLength );
		move[ axis ]	   = target - float( spot.target[ axis ] * scale );
		spot.origin[ axis ] -= move[ axis ];
		spot.target[ axis ] = target;
		spot.start[ axis ] += move[ axis ];
		spot.end[ axis ] += move[ axis ];
		spot.right[ axis ] *= float( scale * ( padRight ? paddingScale : 1 ) );
		spot.up[ axis ] *= float( scale * ( padRight ? 1 : paddingScale ) );
	}
	const float change = float( ProjectorDot( move, spot.direction ) );
	spot.targetDepth   = float( ProjectorDot( spot.target, spot.direction ) );
	spot.nearDepth += change;
	spot.farDepth += change;
	light.apexOffset += change;
	light.sourceOffsetApplied = true;
	return spot.targetDepth > 0 && spot.nearDepth > 0 && spot.farDepth > spot.nearDepth;
}

bool WidenSurfaceLightProjector( mapSurfaceLight_t &light, float spreadDegrees ) {
	if ( spreadDegrees == 0 ) {
		return true;
	}
	lightProjector_t &spot		  = light.projector;
	const double	  targetDepth = ProjectorDot( spot.target, spot.direction );
	if ( !( spreadDegrees > 0 && spreadDegrees < 180 && targetDepth > 0 && spot.nearDepth > 0 &&
			spot.farDepth > spot.nearDepth ) ) {
		return false;
	}
	const double apertureScale = spot.nearDepth / targetDepth;
	const double halfWidth =
		apertureScale * sqrt( fmin( ProjectorDot( spot.right, spot.right ), ProjectorDot( spot.up, spot.up ) ) );
	if ( !( halfWidth > 0 ) ) {
		return false;
	}
	// Keep the aperture at the near cap. Move the virtual apex toward it so
	// the short cross-section opens by half the requested angle on each side.
	constexpr double degreesToHalfRadians = 3.14159265358979323846 / 360.0;
	const double	 angle				  = atan( halfWidth / spot.nearDepth ) + spreadDegrees * degreesToHalfRadians;
	if ( angle >= 3.14159265358979323846 * 0.5 ) {
		return false;
	}
	// Recess clearance can place the near cap well in front of the lens.
	// The projection apex still needs to remain behind the source texture.
	const double apexShift =
		fmin( spot.nearDepth - halfWidth / tan( angle ), fmax( 0, double( light.apexOffset ) - 1 ) );
	double		 capAxis[ 3 ];
	double		 capLengthSquared = 0;
	double		 capAxial		  = 0;
	double		 capStart		  = 0;
	for ( int axis = 0; axis < 3; ++axis ) {
		capAxis[ axis ] = double( spot.end[ axis ] ) - spot.start[ axis ];
		capLengthSquared += capAxis[ axis ] * capAxis[ axis ];
		capAxial += capAxis[ axis ] * spot.direction[ axis ];
		capStart += capAxis[ axis ] * spot.start[ axis ];
	}
	if ( !( capLengthSquared > 0 ) ) {
		return false;
	}
	const double capShift = apexShift * capAxial / capLengthSquared;
	if ( !( capStart > apexShift * capAxial ) ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		const double offset = apexShift * spot.direction[ axis ];
		spot.origin[ axis ] += float( offset );
		spot.target[ axis ] = float( spot.target[ axis ] * apertureScale - offset );
		spot.right[ axis ] *= float( apertureScale );
		spot.up[ axis ] *= float( apertureScale );
		spot.start[ axis ] -= float( capShift * capAxis[ axis ] );
		spot.end[ axis ] -= float( capShift * capAxis[ axis ] );
	}
	spot.targetDepth = spot.nearDepth - float( apexShift );
	spot.nearDepth -= float( apexShift );
	spot.farDepth -= float( apexShift );
	light.apexOffset -= float( apexShift );
	return true;
}

static double FixtureLengthSquared( const float point[ 3 ], const float origin[ 3 ] ) {
	double length = 0;
	for ( int axis = 0; axis < 3; ++axis ) {
		const double delta = double( point[ axis ] ) - origin[ axis ];
		length += delta * delta;
	}
	return length;
}

static float NormalizeFixtureAxis( float axis[ 3 ] ) {
	const double length = sqrt( ProjectorDot( axis, axis ) );
	if ( length > 0 ) {
		for ( int component = 0; component < 3; ++component ) {
			axis[ component ] = float( axis[ component ] / length );
		}
	}
	return float( length );
}

bool BuildFixtureBeam( const surfaceMesh_t &mesh, const bspSettings_t &limits, uint64_t &work, fixtureBeam_t &out,
					   float maximumResidualFraction ) {
	if ( !bspView_t::FloatIsFinite( maximumResidualFraction ) || maximumResidualFraction <= 0 ||
		 maximumResidualFraction > .25f || mesh.vertices.Num( ) != 16 || mesh.indices.Num( ) != 24 ||
		 uint64_t( mesh.vertices.Num( ) ) * sizeof( meshVertex_t ) > limits.memoryLimit || work < 64 ||
		 ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
		return false;
	}
	work -= 64;
	float corners[ 8 ][ 3 ];
	int	  count = 0;
	for ( int index = 0; index < mesh.vertices.Num( ); ++index ) {
		const meshVertex_t &vertex = mesh.vertices[ index ];
		const float		   *point  = vertex.xyz;
		for ( int axis = 0; axis < 3; ++axis ) {
			if ( !bspView_t::FloatIsFinite( point[ axis ] ) ) {
				return false;
			}
		}
		int found = 0;
		while ( found < count && FixtureLengthSquared( corners[ found ], point ) > 0.000001f ) {
			++found;
		}
		if ( found == count ) {
			if ( count == 8 ) {
				return false;
			}
			memcpy( corners[ count++ ], point, sizeof( corners[ 0 ] ) );
		}
	}
	if ( count != 8 ) {
		return false;
	}
	double equations[ 3 ][ 4 ] = { };
	float  normals[ 4 ][ 3 ];
	double distances[ 4 ];
	for ( int face = 0; face < 4; ++face ) {
		float triangle[ 3 ][ 3 ];
		for ( int j = 0; j < 6; ++j ) {
			const int index = mesh.indices[ face * 6 + j ];
			if ( index < 0 || index >= mesh.vertices.Num( ) ) {
				return false;
			}
			if ( j < 3 ) {
				const meshVertex_t &vertex = mesh.vertices[ index ];
				memcpy( triangle[ j ], vertex.xyz, sizeof( triangle[ j ] ) );
			}
		}
		for ( int k = 0; k < 3; ++k ) {
			const int next = ( k + 1 ) % 3;
			const int last = ( k + 2 ) % 3;
			normals[ face ][ k ] =
				( triangle[ 1 ][ next ] - triangle[ 0 ][ next ] ) * ( triangle[ 2 ][ last ] - triangle[ 0 ][ last ] ) -
				( triangle[ 1 ][ last ] - triangle[ 0 ][ last ] ) * ( triangle[ 2 ][ next ] - triangle[ 0 ][ next ] );
		}
		if ( NormalizeFixtureAxis( normals[ face ] ) < 0.0001f ) {
			return false;
		}
		distances[ face ] = ProjectorDot( normals[ face ], triangle[ 0 ] );
		for ( int row = 0; row < 3; ++row ) {
			for ( int col = 0; col < 3; ++col ) {
				equations[ row ][ col ] += double( normals[ face ][ row ] ) * normals[ face ][ col ];
			}
			equations[ row ][ 3 ] += normals[ face ][ row ] * distances[ face ];
		}
	}
	for ( int col = 0; col < 3; ++col ) {
		int pivot = col;
		for ( int row = col + 1; row < 3; ++row ) {
			if ( fabs( equations[ row ][ col ] ) > fabs( equations[ pivot ][ col ] ) ) {
				pivot = row;
			}
		}
		if ( fabs( equations[ pivot ][ col ] ) < 0.00000001 ) {
			return false;
		}
		for ( int j = col; j < 4; ++j ) {
			const double value		= equations[ col ][ j ];
			equations[ col ][ j ]	= equations[ pivot ][ j ];
			equations[ pivot ][ j ] = value;
		}
		const double divisor = equations[ col ][ col ];
		for ( int j = col; j < 4; ++j ) {
			equations[ col ][ j ] /= divisor;
		}
		for ( int row = 0; row < 3; ++row ) {
			if ( row == col ) {
				continue;
			}
			const double factor = equations[ row ][ col ];
			for ( int j = col; j < 4; ++j ) {
				equations[ row ][ j ] -= factor * equations[ col ][ j ];
			}
		}
	}
	const float apex[ 3 ] = { float( equations[ 0 ][ 3 ] ), float( equations[ 1 ][ 3 ] ),
							  float( equations[ 2 ][ 3 ] ) };
	for ( int i = 0; i < 8; ++i ) {
		for ( int j = i + 1; j < 8; ++j ) {
			if ( FixtureLengthSquared( corners[ j ], apex ) < FixtureLengthSquared( corners[ i ], apex ) ) {
				float point[ 3 ];
				memcpy( point, corners[ i ], sizeof( point ) );
				memcpy( corners[ i ], corners[ j ], sizeof( point ) );
				memcpy( corners[ j ], point, sizeof( point ) );
			}
		}
	}
	float direction[ 3 ];
	for ( int k = 0; k < 3; ++k ) {
		direction[ k ] =
			( corners[ 0 ][ k ] + corners[ 1 ][ k ] + corners[ 2 ][ k ] + corners[ 3 ][ k ] ) * 0.25f - apex[ k ];
	}
	const float depth = NormalizeFixtureAxis( direction );
	if ( depth <= 0.01f ) {
		return false;
	}
	// The longest aperture edge supplies roll, independent of world axes.
	float right[ 3 ]  = { };
	float longestEdge = 0;
	for ( int i = 1; i < 4; ++i ) {
		float edge[ 3 ];
		for ( int k = 0; k < 3; ++k ) {
			edge[ k ] = corners[ i ][ k ] - corners[ 0 ][ k ];
		}
		const double axial = ProjectorDot( edge, direction );
		for ( int k = 0; k < 3; ++k ) {
			edge[ k ] -= float( direction[ k ] * axial );
		}
		if ( ProjectorDot( edge, edge ) > longestEdge ) {
			longestEdge = ProjectorDot( edge, edge );
		}
	}
	for ( int i = 1; i < 4; ++i ) {
		float edge[ 3 ];
		for ( int k = 0; k < 3; ++k ) {
			edge[ k ] = corners[ i ][ k ] - corners[ 0 ][ k ];
		}
		const double axial = ProjectorDot( edge, direction );
		for ( int k = 0; k < 3; ++k ) {
			edge[ k ] -= float( direction[ k ] * axial );
		}
		if ( ProjectorDot( edge, edge ) < longestEdge && ProjectorDot( edge, edge ) > ProjectorDot( right, right ) ) {
			memcpy( right, edge, sizeof( right ) );
		}
	}
	if ( NormalizeFixtureAxis( right ) <= 0.01f ) {
		return false;
	}
	float up[ 3 ];
	for ( int k = 0; k < 3; ++k ) {
		up[ k ] =
			right[ ( k + 1 ) % 3 ] * direction[ ( k + 2 ) % 3 ] - right[ ( k + 2 ) % 3 ] * direction[ ( k + 1 ) % 3 ];
	}
	double lo[ 2 ]	 = { 1e30, 1e30 };
	double hi[ 2 ]	 = { -1e30, -1e30 };
	float  nearDepth = 0;
	float  farDepth	 = 0;
	for ( int i = 0; i < 8; ++i ) {
		float delta[ 3 ];
		for ( int k = 0; k < 3; ++k ) {
			delta[ k ] = corners[ i ][ k ] - apex[ k ];
		}
		const double axial = ProjectorDot( delta, direction );
		if ( axial <= 0.01 ) {
			return false;
		}
		if ( i < 4 ) {
			nearDepth = fmaxf( nearDepth, float( axial ) );
		}
		farDepth				= fmaxf( farDepth, float( axial ) );
		const double slope[ 2 ] = { ProjectorDot( delta, right ) / axial, ProjectorDot( delta, up ) / axial };
		for ( int j = 0; j < 2; ++j ) {
			lo[ j ] = fmin( lo[ j ], slope[ j ] );
			hi[ j ] = fmax( hi[ j ], slope[ j ] );
		}
	}
	fixtureBeam_t candidate;
	double		  residual = 0;
	for ( int face = 0; face < 4; ++face ) {
		const double error = ProjectorDot( normals[ face ], apex ) - distances[ face ];
		residual += error * error;
	}
	candidate.planeResidual = float( sqrt( residual / 4 ) );
	if ( candidate.planeResidual > depth * maximumResidualFraction || nearDepth + 1 >= farDepth ) {
		return false;
	}
	candidate.projector.nearDepth	= nearDepth + 1;
	candidate.projector.targetDepth = depth;
	candidate.projector.farDepth	= farDepth;
	for ( int axis = 0; axis < 3; ++axis ) {
		candidate.projector.origin[ axis ]	  = apex[ axis ];
		candidate.projector.direction[ axis ] = direction[ axis ];
		candidate.projector.target[ axis ] =
			float( depth * ( direction[ axis ] + right[ axis ] * ( hi[ 0 ] + lo[ 0 ] ) * 0.5 +
							 up[ axis ] * ( hi[ 1 ] + lo[ 1 ] ) * 0.5 ) );
		candidate.projector.right[ axis ] = float( depth * right[ axis ] * ( hi[ 0 ] - lo[ 0 ] ) * 0.5 );
		candidate.projector.up[ axis ]	  = float( depth * up[ axis ] * ( hi[ 1 ] - lo[ 1 ] ) * 0.5 );
		candidate.projector.start[ axis ] = direction[ axis ] * candidate.projector.nearDepth;
		candidate.projector.end[ axis ]	  = direction[ axis ] * farDepth;
	}
	out = candidate;
	return true;
}

static bool FixtureMaterialMatches( const char *material, const char *expected ) {
	if ( material == NULL || expected == NULL || strlen( material ) >= 512 || strlen( expected ) >= 512 ) {
		return false;
	}
	char first[ 512 ];
	char second[ 512 ];
	memcpy( first, material, strlen( material ) + 1 );
	memcpy( second, expected, strlen( expected ) + 1 );
	char *extension = strrchr( first, '.' );
	if ( extension != NULL && strchr( extension, '/' ) == NULL ) {
		*extension = 0;
	}
	extension = strrchr( second, '.' );
	if ( extension != NULL && strchr( extension, '/' ) == NULL ) {
		*extension = 0;
	}
	return idStr::Icmp( first, second ) == 0;
}

bool PlaceModelFixtureEmitter( const idList<surfaceMesh_t> &meshes, const modelLightSettings_t &settings,
							   const bspSettings_t &limits, uint64_t &work, lightProjector_t &spot,
							   fixtureLens_t &out ) {
	if ( !bspView_t::FloatIsFinite( settings.emitterClearance ) || settings.emitterClearance <= 0 ||
		 !( spot.targetDepth > 0 ) ) {
		return false;
	}
	fixtureLens_t lens;
	double		  nearest = 1e30;
	double		  advance = 0;
	for ( int m = 0; m < meshes.Num( ); ++m ) {
		const surfaceMesh_t &mesh = meshes[ m ];
		if ( FixtureMaterialMatches( mesh.shader.name, settings.beamMaterial ) ) {
			continue;
		}
		float center[ 3 ] = { };
		for ( int v = 0; v < mesh.vertices.Num( ); ++v ) {
			if ( work == 0 || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
				return false;
			}
			--work;
			double depth = 0;
			for ( int axis = 0; axis < 3; ++axis ) {
				const float coordinate = mesh.vertices[ v ].xyz[ axis ];
				if ( !bspView_t::FloatIsFinite( coordinate ) ) {
					return false;
				}
				center[ axis ] += coordinate / mesh.vertices.Num( );
				depth += ( double( coordinate ) - spot.origin[ axis ] ) * spot.direction[ axis ];
			}
			advance = fmax( advance, depth );
		}
		if ( mesh.vertices.Num( ) > 0 && FixtureMaterialMatches( mesh.shader.name, settings.glowMaterial ) ) {
			double distance = 0;
			for ( int axis = 0; axis < 3; ++axis ) {
				const double delta = center[ axis ] - spot.origin[ axis ] - spot.start[ axis ];
				distance += delta * delta;
			}
			if ( distance < nearest ) {
				nearest	  = distance;
				lens.mesh = m;
			}
		}
	}
	if ( lens.mesh < 0 || !( advance + settings.emitterClearance < settings.range ) ) {
		return false;
	}
	lens.tangent			 = float( tan( settings.halfAngleDegrees * 0.017453292519943295 ) );
	lens.emitterAdvance		 = float( advance + settings.emitterClearance );
	const double rightLength = sqrt( ProjectorDot( spot.right, spot.right ) );
	const double upLength	 = sqrt( ProjectorDot( spot.up, spot.up ) );
	if ( !( rightLength > 0 && upLength > 0 && lens.tangent > 0 ) ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		lens.right[ axis ] = float( spot.right[ axis ] / rightLength );
		lens.up[ axis ]	   = float( spot.up[ axis ] / upLength );
	}
	for ( int axis = 0; axis < 2; ++axis ) {
		lens.minimum[ axis ] = FLT_MAX;
		lens.maximum[ axis ] = -FLT_MAX;
	}
	const surfaceMesh_t &mesh = meshes[ lens.mesh ];
	for ( int v = 0; v < mesh.vertices.Num( ); ++v ) {
		const double point[ 2 ] = { ProjectorDot( mesh.vertices[ v ].xyz, lens.right ),
									ProjectorDot( mesh.vertices[ v ].xyz, lens.up ) };
		for ( int axis = 0; axis < 2; ++axis ) {
			lens.minimum[ axis ] = fminf( lens.minimum[ axis ], float( point[ axis ] ) );
			lens.maximum[ axis ] = fmaxf( lens.maximum[ axis ], float( point[ axis ] ) );
		}
	}
	if ( lens.maximum[ 0 ] - lens.minimum[ 0 ] < .01f || lens.maximum[ 1 ] - lens.minimum[ 1 ] < .01f ) {
		return false;
	}
	lightProjector_t placed = spot;
	placed.nearDepth		= settings.emitterClearance;
	for ( int axis = 0; axis < 3; ++axis ) {
		placed.origin[ axis ] += spot.direction[ axis ] * lens.emitterAdvance;
		placed.start[ axis ]  = spot.direction[ axis ] * placed.nearDepth;
		placed.target[ axis ] = spot.direction[ axis ] * placed.targetDepth;
	}
	spot = placed;
	out	 = lens;
	return true;
}

bool BuildSurfaceFixtureProjector( const surfaceMesh_t &mesh, const modelLightSettings_t &settings,
								   const bspSettings_t &limits, uint64_t &work, lightProjector_t &out,
								   fixtureLens_t &lensOut ) {
	if ( mesh.vertices.Num( ) != 4 || mesh.indices.Num( ) != 6 || work < 64 ||
		 limits.memoryLimit < 4 * sizeof( meshVertex_t ) ||
		 ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ||
		 !( settings.halfAngleDegrees > 0 && settings.halfAngleDegrees < 85 && settings.emitterClearance > 0 ) ) {
		return false;
	}
	work -= 64;
	float center[ 3 ] = { };
	float normal[ 3 ] = { };
	float right[ 3 ];
	float up[ 3 ];
	for ( int v = 0; v < 4; ++v ) {
		for ( int a = 0; a < 3; ++a ) {
			if ( !bspView_t::FloatIsFinite( mesh.vertices[ v ].xyz[ a ] ) ||
				 !bspView_t::FloatIsFinite( mesh.vertices[ v ].normal[ a ] ) ) {
				return false;
			}
			center[ a ] += mesh.vertices[ v ].xyz[ a ] * .25f;
			normal[ a ] += mesh.vertices[ v ].normal[ a ];
		}
	}
	if ( NormalizeFixtureAxis( normal ) < .001f ) {
		return false;
	}
	for ( int a = 0; a < 3; ++a ) {
		right[ a ] = mesh.vertices[ 1 ].xyz[ a ] - mesh.vertices[ 0 ].xyz[ a ];
	}
	if ( NormalizeFixtureAxis( right ) < .01f || fabs( ProjectorDot( right, normal ) ) > .001 ) {
		return false;
	}
	for ( int a = 0; a < 3; ++a ) {
		int b	= ( a + 1 ) % 3;
		int c	= ( a + 2 ) % 3;
		up[ a ] = right[ b ] * normal[ c ] - right[ c ] * normal[ b ];
	}
	fixtureLens_t lens;
	lens.mesh = 0;
	memcpy( lens.right, right, sizeof( right ) );
	memcpy( lens.up, up, sizeof( up ) );
	for ( int a = 0; a < 2; ++a ) {
		lens.minimum[ a ] = FLT_MAX;
		lens.maximum[ a ] = -FLT_MAX;
	}
	for ( int v = 0; v < 4; ++v ) {
		float delta[ 3 ];
		for ( int a = 0; a < 3; ++a ) {
			delta[ a ] = mesh.vertices[ v ].xyz[ a ] - center[ a ];
		}
		if ( fabs( ProjectorDot( delta, normal ) ) > .01 ) {
			return false;
		}
		for ( int a = 0; a < 2; ++a ) {
			float value		  = float( ProjectorDot( mesh.vertices[ v ].xyz, a == 0 ? right : up ) );
			lens.minimum[ a ] = fminf( lens.minimum[ a ], value );
			lens.maximum[ a ] = fmaxf( lens.maximum[ a ], value );
		}
	}
	float half[ 2 ] = { ( lens.maximum[ 0 ] - lens.minimum[ 0 ] ) * .5f,
						( lens.maximum[ 1 ] - lens.minimum[ 1 ] ) * .5f };
	if ( !( half[ 0 ] > .01f && half[ 1 ] > .01f ) ) {
		return false;
	}
	// Every corner must lie on the rectangular aperture, not merely inside its bounds.
	for ( int v = 0; v < 4; ++v ) {
		for ( int a = 0; a < 2; ++a ) {
			double value = ProjectorDot( mesh.vertices[ v ].xyz, a == 0 ? right : up );
			if ( fmin( fabs( value - lens.minimum[ a ] ), fabs( value - lens.maximum[ a ] ) ) > .01 ) {
				return false;
			}
		}
	}
	for ( int i = 0; i < 6; ++i ) {
		if ( mesh.indices[ i ] < 0 || mesh.indices[ i ] >= 4 ) {
			return false;
		}
	}
	const float tangent = float( tan( settings.halfAngleDegrees * 0.017453292519943295 ) );
	const float depth	= fminf( half[ 0 ], half[ 1 ] ) / tangent;
	if ( !( settings.range > depth + settings.emitterClearance ) ) {
		return false;
	}
	lightProjector_t spot = { };
	spot.nearDepth		  = depth + settings.emitterClearance;
	spot.targetDepth	  = spot.nearDepth;
	spot.farDepth		  = settings.range;
	lens.tangent		  = half[ 0 ] / spot.targetDepth;
	lens.upTangent		  = half[ 1 ] / spot.targetDepth;
	for ( int a = 0; a < 3; ++a ) {
		spot.origin[ a ]	= center[ a ] - normal[ a ] * depth;
		spot.direction[ a ] = normal[ a ];
		spot.target[ a ]	= normal[ a ] * spot.targetDepth;
		spot.start[ a ]		= spot.target[ a ];
		spot.end[ a ]		= normal[ a ] * settings.range;
		spot.right[ a ]		= right[ a ] * half[ 0 ];
		spot.up[ a ]		= up[ a ] * half[ 1 ];
	}
	out		= spot;
	lensOut = lens;
	return true;
}

bool FixtureLensUv( const surfaceMesh_t &mesh, const fixtureLens_t &lens, const lightProjector_t &spot, float s,
					float t, float uv[ 2 ] ) {
	float ray[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		ray[ axis ] = spot.target[ axis ] + ( 2 * s - 1 ) * spot.right[ axis ] + ( 2 * t - 1 ) * spot.up[ axis ];
	}
	const double depth = ProjectorDot( ray, spot.direction ) * lens.tangent;
	const double upDepth = ProjectorDot( ray, spot.direction ) * ( lens.upTangent > 0 ? lens.upTangent : lens.tangent );
	if ( !( depth > .00001 && upDepth > .00001 ) ) {
		return false;
	}
	const double position[ 2 ] = {
		.5 * ( lens.minimum[ 0 ] + lens.maximum[ 0 ] ) +
			ProjectorDot( ray, lens.right ) / depth * .5 * ( lens.maximum[ 0 ] - lens.minimum[ 0 ] ),
		.5 * ( lens.minimum[ 1 ] + lens.maximum[ 1 ] ) +
			ProjectorDot( ray, lens.up ) / upDepth * .5 * ( lens.maximum[ 1 ] - lens.minimum[ 1 ] ) };
	for ( int i = 0; i + 2 < mesh.indices.Num( ); i += 3 ) {
		double points[ 3 ][ 2 ];
		for ( int j = 0; j < 3; ++j ) {
			const int index = mesh.indices[ i + j ];
			if ( index < 0 || index >= mesh.vertices.Num( ) ) {
				return false;
			}
			points[ j ][ 0 ] = ProjectorDot( mesh.vertices[ index ].xyz, lens.right );
			points[ j ][ 1 ] = ProjectorDot( mesh.vertices[ index ].xyz, lens.up );
		}
		const double determinant = ( points[ 1 ][ 1 ] - points[ 2 ][ 1 ] ) * ( points[ 0 ][ 0 ] - points[ 2 ][ 0 ] ) +
								   ( points[ 2 ][ 0 ] - points[ 1 ][ 0 ] ) * ( points[ 0 ][ 1 ] - points[ 2 ][ 1 ] );
		if ( fabs( determinant ) < 1e-10 ) {
			continue;
		}
		const double weights[ 3 ] = {
			( ( points[ 1 ][ 1 ] - points[ 2 ][ 1 ] ) * ( position[ 0 ] - points[ 2 ][ 0 ] ) +
			  ( points[ 2 ][ 0 ] - points[ 1 ][ 0 ] ) * ( position[ 1 ] - points[ 2 ][ 1 ] ) ) /
				determinant,
			( ( points[ 2 ][ 1 ] - points[ 0 ][ 1 ] ) * ( position[ 0 ] - points[ 2 ][ 0 ] ) +
			  ( points[ 0 ][ 0 ] - points[ 2 ][ 0 ] ) * ( position[ 1 ] - points[ 2 ][ 1 ] ) ) /
				determinant,
			0 };
		if ( weights[ 0 ] >= -.00001 && weights[ 1 ] >= -.00001 && weights[ 0 ] + weights[ 1 ] <= 1.00001 ) {
			for ( int axis = 0; axis < 2; ++axis ) {
				uv[ axis ] =
					float( weights[ 0 ] * mesh.vertices[ mesh.indices[ i ] ].st[ axis ] +
						   weights[ 1 ] * mesh.vertices[ mesh.indices[ i + 1 ] ].st[ axis ] +
						   ( 1 - weights[ 0 ] - weights[ 1 ] ) * mesh.vertices[ mesh.indices[ i + 2 ] ].st[ axis ] );
			}
			return true;
		}
	}
	return false;
}

bool ClearSurfaceLightHousing( mapSurfaceLight_t &light ) {
	if ( light.fixtureFlare == NULL ) {
		return true;
	}
	lightProjector_t &spot = light.projector;
	double			  capAxis[ 3 ];
	double			  lengthSquared = 0;
	double			  axial			= 0;
	double			  current		= 0;
	double			  required		= 0;
	double			  right			= 0;
	double			  up			= 0;
	if ( !bspView_t::FloatIsFinite( light.flareOffset ) || light.flareOffset < 0 ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		capAxis[ axis ] = double( spot.end[ axis ] ) - spot.start[ axis ];
		lengthSquared += capAxis[ axis ] * capAxis[ axis ];
		axial += capAxis[ axis ] * spot.direction[ axis ];
		current += capAxis[ axis ] * spot.start[ axis ];
		required += capAxis[ axis ] * ( double( light.flareCenter[ axis ] ) - spot.origin[ axis ] +
										double( spot.direction[ axis ] ) * light.flareOffset );
		right += capAxis[ axis ] * light.flareRight[ axis ];
		up += capAxis[ axis ] * light.flareUp[ axis ];
	}
	// Clear the entire housing aperture when the fitted caps are tilted.
	required += fabs( right ) + fabs( up );
	if ( !( lengthSquared > 0 && axial > 0 ) ) {
		return false;
	}
	const double advance = required - current;
	if ( advance <= 0 ) {
		return true;
	}
	if ( !( advance < lengthSquared && spot.nearDepth + advance / axial < spot.farDepth ) ) {
		return false;
	}
	// Keep the cap axis parallel: Q4 derives both cap normals from end-start.
	// Only the start plane moves; the emitter, sides and far plane stay fixed.
	for ( int axis = 0; axis < 3; ++axis ) {
		spot.start[ axis ] += float( capAxis[ axis ] * advance / lengthSquared );
	}
	spot.nearDepth += float( advance / axial );
	return true;
}

static bool ProjectorStartInSourceSpace( const bspView_t &bsp, const double point[ 3 ], const bspSettings_t &limits,
										 uint64_t &work, bool &inside ) {
	if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
		return false;
	}
	int nodeIndex = 0;
	for ( int depth = 0; nodeIndex >= 0; ++depth ) {
		bspNode_t  node;
		bspPlane_t plane;
		if ( depth >= limits.maximumDepth || work == 0 || !bsp.ReadNode( nodeIndex, node ) ||
			 !bsp.ReadPlane( node.plane, plane ) ) {
			return false;
		}
		--work;
		const double distance = plane.normal[ 0 ] * point[ 0 ] + plane.normal[ 1 ] * point[ 1 ] +
								plane.normal[ 2 ] * point[ 2 ] - plane.distance;
		nodeIndex			  = node.children[ distance >= 0 ? 0 : 1 ];
	}
	bspLeaf_t leaf;
	if ( !bsp.ReadLeaf( -1 - nodeIndex, leaf ) ) {
		return false;
	}
	inside = leaf.cluster >= 0;
	return true;
}

bool TrimProjectorDepth( const bspView_t &bsp, const bspModel_t &world, const lightRaySettings_t &settings,
						 const bspSettings_t &limits, uint64_t &remainingWork, lightProjector_t &spot,
						 projectorTrim_t &out, const worldTriangleTrace_t *triangles, int ignoredSurface,
						 float emitterApexOffset, bool keepCapNormal ) {
	out = projectorTrim_t( );
	if ( !( settings.spacing > 0 && settings.spacing <= FLT_MAX && settings.referenceDepth > 0 &&
			settings.referenceDepth <= FLT_MAX && spot.targetDepth > 0 && spot.nearDepth >= 0 ) ) {
		return false;
	}
	const double rayStartDepth = fmax( 1, spot.nearDepth );
	if ( spot.farDepth <= rayStartDepth ) {
		return true;
	}
	const bool	 surface   = emitterApexOffset > 0;
	const double expansion = fmax( rayStartDepth, emitterApexOffset + settings.referenceDepth ) / spot.targetDepth;
	const double width	   = sqrt( ProjectorDot( spot.right, spot.right ) ) * expansion * 2;
	const double height	   = sqrt( ProjectorDot( spot.up, spot.up ) ) * expansion * 2;
	const double minimumSegments = surface ? 1 : 4;
	const double columns		 = fmax( minimumSegments, ceil( width / settings.spacing ) );
	const double rows			 = fmax( minimumSegments, ceil( height / settings.spacing ) );
	// A curved emitting patch may project a very wide grid. It is traversed
	// incrementally. Bound the refined sample counter and the first pass by
	// available work, then charge actual BSP and triangle visits on both passes.
	if ( ( !surface && ( columns > 127 || rows > 127 ) ) || ( columns + 1 ) * ( rows + 1 ) > double( remainingWork ) ||
		 ( 2 * columns + 1 ) * ( 2 * rows + 1 ) > INT32_MAX ) {
		return false;
	}
	int				nx			= int( columns );
	int				ny			= int( rows );
	double			nearest		= spot.farDepth;
	double			furthest	= 0;
	int				commonPlane = -1;
	bool			flat		= true;
	bool			invalidStart = false;
	projectorTrim_t result;
	for ( int pass = 0; pass < 2; ++pass ) {
		for ( int y = 0; y <= ny; ++y ) {
			for ( int x = 0; x <= nx; ++x ) {
				if ( pass == 1 && ( ( x | y ) & 1 ) == 0 ) {
					continue;
				}
				const double u = ( 2.0 * x / nx - 1 ) / spot.targetDepth;
				const double v = ( 2.0 * y / ny - 1 ) / spot.targetDepth;
				double		 start[ 3 ];
				double		 end[ 3 ];
				for ( int axis = 0; axis < 3; ++axis ) {
					const double ray = spot.direction[ axis ] + u * spot.right[ axis ] + v * spot.up[ axis ];
					start[ axis ]	 = spot.origin[ axis ] + rayStartDepth * ray;
					end[ axis ]		 = spot.origin[ axis ] + spot.farDepth * ray;
				}
				++result.rays;
				if ( surface ) {
					bool inside;
					if ( !ProjectorStartInSourceSpace( bsp, start, limits, remainingWork, inside ) ) {
						return false;
					}
					if ( !inside ) {
						invalidStart = true;
						continue;
					}
				}
				worldRay_t hit;
				if ( !TraceWorldRay( bsp, world, start, end, limits, remainingWork, hit ) ) {
					return false;
				}
				if ( surface && hit.startSolid ) {
					invalidStart = true;
					continue;
				}
				worldTriangleHit_t triangle;
				if ( !hit.startSolid && triangles != NULL &&
					 !triangles->Trace( start, end, ignoredSurface, limits, remainingWork, triangle ) ) {
					return false;
				}
				const bool triangleFirst =
					triangle.surface >= 0 && ( surface || hit.brush < 0 || triangle.fraction < hit.fraction );
				const double fraction = triangleFirst ? triangle.fraction : hit.fraction;
				if ( ( hit.brush < 0 && !triangleFirst ) || hit.startSolid ||
					 fraction * ( spot.farDepth - rayStartDepth ) <= 0.01 ) {
					out = result;
					return true;
				}
				if ( triangleFirst ) {
					// Mixed or triangle-backed samples use the conservative axial cap.
					flat = false;
				} else {
					bspBrushSide_t side;
					if ( !bsp.ReadBrushSide( hit.side, side ) ) {
						return false;
					}
					if ( commonPlane < 0 ) {
						commonPlane = side.plane;
					}
					flat = flat && commonPlane == side.plane;
				}
				const double depth = rayStartDepth + fraction * ( spot.farDepth - rayStartDepth );
				nearest			   = fmin( nearest, depth );
				furthest		   = fmax( furthest, depth );
			}
		}
		// Measure variation from the emitted beam, excluding the virtual apex
		// behind the fixture. Otherwise even a whole staircase can look flat.
		const double receiverSpan		 = furthest - rayStartDepth;
		const double refinementThreshold = surface ? fmax( 2, receiverSpan * 0.05 ) : fmax( 16, furthest * 0.2 );
		if ( !invalidStart && furthest - nearest <= refinementThreshold ) {
			break;
		}
		if ( pass == 0 ) {
			nx *= 2;
			ny *= 2;
		}
	}
	if ( furthest == 0 ) {
		out = result;
		return true;
	}
	double		 cap	 = fmin( spot.farDepth, furthest + LIGHT_RAY_DEPTH_PADDING );
	double		 nearCap = spot.nearDepth;
	const float *normal	 = spot.direction;
	float		 receiverNormal[ 3 ];
	if ( flat && !keepCapNormal ) {
		bspPlane_t plane;
		if ( !bsp.ReadPlane( commonPlane, plane ) ) {
			return false;
		}
		const double length = sqrt( ProjectorDot( plane.normal, plane.normal ) );
		const double scale	= ( ProjectorDot( plane.normal, spot.direction ) < 0 ? -1 : 1 ) / length;
		for ( int axis = 0; axis < 3; ++axis ) {
			receiverNormal[ axis ] = float( plane.normal[ axis ] * scale );
		}
		const double axial = ProjectorDot( receiverNormal, spot.direction );
		const double lateral =
			( fabs( ProjectorDot( receiverNormal, spot.right ) ) + fabs( ProjectorDot( receiverNormal, spot.up ) ) ) /
			spot.targetDepth;
		const double planeNear = ( axial + lateral ) * spot.nearDepth;
		const double planeFar =
			scale * ( plane.distance - ProjectorDot( plane.normal, spot.origin ) ) + LIGHT_RAY_DEPTH_PADDING;
		if ( axial - lateral > 0.01 && planeFar > planeNear + 0.01 && planeFar <= ( axial - lateral ) * spot.farDepth &&
			 planeFar / axial <= cap ) {
			normal		  = receiverNormal;
			cap			  = planeFar;
			nearCap		  = planeNear;
			result.tilted = axial < 0.9999;
		}
	}
	result.trimmed = normal != spot.direction || cap < spot.farDepth - 0.01;
	if ( result.trimmed ) {
		for ( int axis = 0; axis < 3; ++axis ) {
			spot.start[ axis ] = float( normal[ axis ] * nearCap );
			spot.end[ axis ]   = float( normal[ axis ] * cap );
		}
	}
	out = result;
	return true;
}

static bool ProjectorCorners( const lightProjector_t &spot, const double bounds[ 4 ], double corners[ 8 ][ 3 ] ) {
	const double depth = ProjectorDot( spot.target, spot.direction );
	float		 capNormal[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		capNormal[ axis ] = spot.end[ axis ] - spot.start[ axis ];
	}
	const double nearPlane = ProjectorDot( capNormal, spot.start );
	const double farPlane  = ProjectorDot( capNormal, spot.end );
	if ( !( depth > 0 && nearPlane >= 0 && farPlane > nearPlane ) ) {
		return false;
	}
	for ( int i = 0; i < 8; ++i ) {
		double ray[ 3 ];
		ProjectedLightRay( spot.target, spot.right, spot.up, depth, bounds[ i & 1 ], bounds[ 2 + ( ( i >> 1 ) & 1 ) ],
						   ray );
		double slope = 0;
		for ( int axis = 0; axis < 3; ++axis ) {
			slope += ray[ axis ] * capNormal[ axis ];
		}
		if ( !( slope > 0 ) ) {
			return false;
		}
		const double distance = ( i < 4 ? nearPlane : farPlane ) / slope;
		for ( int axis = 0; axis < 3; ++axis ) {
			corners[ i ][ axis ] = spot.origin[ axis ] + distance * ray[ axis ];
		}
	}
	return true;
}

struct projectorSideWall_t {
	double normal[ 3 ];
	double offset;
};

static double ProjectorSideDot( const double a[ 3 ], const double b[ 3 ] ) {
	return a[ 0 ] * b[ 0 ] + a[ 1 ] * b[ 1 ] + a[ 2 ] * b[ 2 ];
}

static bool ProjectorInsideSideWalls( const double corners[ 8 ][ 3 ], const projectorSideWall_t walls[ 4 ],
									  int wallCount ) {
	for ( int wall = 0; wall < wallCount; ++wall ) {
		for ( int corner = 0; corner < 8; ++corner ) {
			if ( ProjectorSideDot( walls[ wall ].normal, corners[ corner ] ) > walls[ wall ].offset ) {
				return false;
			}
		}
	}
	return true;
}

bool FitSurfaceLightSourceOffset( mapSurfaceLight_t &light, float requested, const float wallAim[ 3 ], float padding,
								  const procAreaView_t &areas, const bspSettings_t &limits, uint64_t &work,
								  float &applied ) {
	applied							 = requested;
	const mapSurfaceLight_t original = light;
	if ( !SetSurfaceLightSourceOffset( light, requested, wallAim, padding ) ) {
		return false;
	}
	if ( areas.AreaCount( ) <= 1 ) {
		return true;
	}

	const double center[ 4 ] = { 0, 0, 0, 0 };
	double		 corners[ 8 ][ 3 ];
	if ( !ProjectorCorners( light.projector, center, corners ) ) {
		return false;
	}
	int			 owner		 = procAreaView_t::SOLID;
	const double fractions[] = { 0.02, 0.125, 0.25, 0.5 };
	for ( const double fraction : fractions ) {
		double point[ 3 ];
		for ( int axis = 0; axis < 3; ++axis ) {
			point[ axis ] = corners[ 0 ][ axis ] + fraction * ( corners[ 4 ][ axis ] - corners[ 0 ][ axis ] );
		}
		owner = areas.AreaAt( point );
		if ( owner >= 0 ) {
			break;
		}
	}
	const double requestedOrigin[ 3 ] = { light.projector.origin[ 0 ], light.projector.origin[ 1 ],
										  light.projector.origin[ 2 ] };
	const int	 sourceArea			  = areas.AreaAt( requestedOrigin );
	if ( owner < 0 || sourceArea == owner || sourceArea == procAreaView_t::SOLID ) {
		return true;
	}

	// The renderer uses the apex for area culling. Walk back toward the
	// emitter until the source lands in its own area or in solid housing.
	const double direction[ 3 ] = { light.projector.target[ 0 ] / requested, light.projector.target[ 1 ] / requested,
									light.projector.target[ 2 ] / requested };
	const double sampleStep		= 4;
	for ( double advance = sampleStep; advance < requested - 2; advance += sampleStep ) {
		if ( work < 128 || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
			return false;
		}
		work -= 128;
		double point[ 3 ];
		for ( int axis = 0; axis < 3; ++axis ) {
			point[ axis ] = requestedOrigin[ axis ] + advance * direction[ axis ];
		}
		const int area = areas.AreaAt( point );
		if ( area == owner || area == procAreaView_t::SOLID ) {
			applied = float( requested - advance );
			light	= original;
			return SetSurfaceLightSourceOffset( light, applied, wallAim, padding );
		}
	}
	// Keep the existing local projector when there is no safe virtual origin.
	applied = 0;
	light	= original;
	return true;
}

static bool TraceProjectorSideRay( const procAreaView_t &areas, const bspSettings_t &limits, uint64_t &remainingWork,
								   const double anchor[ 3 ], const double target[ 3 ], int owner,
								   const bspView_t *sourceBsp, const bspModel_t *sourceWorld,
								   const worldTriangleTrace_t *triangles, int ignoredSurface, procAreaExit_t &exit ) {
	procAreaDiagnostic_t diagnostic;
	if ( !areas.FirstExit( anchor, target, owner, limits, remainingWork, exit, diagnostic, true ) ) {
		// Preserve the existing conservative handling of ambiguous native rays.
		return diagnostic.error == PROC_AREA_BAD_QUERY;
	}
	if ( sourceBsp != NULL ) {
		worldRay_t hit;
		if ( !TraceWorldRay( *sourceBsp, *sourceWorld, anchor, target, limits, remainingWork, hit ) ) {
			return false;
		}
		if ( hit.startSolid ) {
			return true;
		}
		if ( hit.brush >= 0 && hit.fraction < exit.fraction ) {
			bspBrushSide_t side;
			bspPlane_t	   plane;
			if ( !sourceBsp->ReadBrushSide( hit.side, side ) || !sourceBsp->ReadPlane( side.plane, plane ) ) {
				return false;
			}
			const double length = sqrt( ProjectorDot( plane.normal, plane.normal ) );
			if ( !( length > 0 ) ) {
				return false;
			}
			exit.hit	  = true;
			exit.fraction = hit.fraction;
			for ( int component = 0; component < 3; ++component ) {
				exit.normal[ component ] = -plane.normal[ component ] / length;
				exit.point[ component ] =
					anchor[ component ] + hit.fraction * ( target[ component ] - anchor[ component ] );
			}
		}
	}
	if ( triangles != NULL ) {
		worldTriangleHit_t hit;
		if ( !triangles->Trace( anchor, target, ignoredSurface, limits, remainingWork, hit ) ) {
			return false;
		}
		if ( hit.surface >= 0 && hit.fraction < exit.fraction ) {
			exit.hit	  = true;
			exit.fraction = hit.fraction;
			for ( int component = 0; component < 3; ++component ) {
				exit.normal[ component ] = hit.normal[ component ];
				exit.point[ component ] =
					anchor[ component ] + hit.fraction * ( target[ component ] - anchor[ component ] );
			}
		}
	}
	return true;
}

static bool SampleProjectorSideWalls( const procAreaView_t &areas, const bspSettings_t &limits, uint64_t &remainingWork,
									  const lightProjector_t &spot, const double anchor[ 3 ], int owner,
									  const double corners[ 8 ][ 3 ], projectorSideWall_t walls[ 4 ], int &wallCount,
									  const bspView_t *sourceBsp, const bspModel_t *sourceWorld,
									  const worldTriangleTrace_t *triangles, int ignoredSurface ) {
	const float *vectors[ 3 ] = { spot.right, spot.up, spot.direction };
	double		 basis[ 3 ][ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		const double length = sqrt( ProjectorDot( vectors[ axis ], vectors[ axis ] ) );
		if ( !( length > 0 ) ) {
			return true;
		}
		for ( int component = 0; component < 3; ++component ) {
			basis[ axis ][ component ] = vectors[ axis ][ component ] / length;
		}
	}
	const int segments = 4;
	for ( int side = 0; side < 4; ++side ) {
		const int	 axis = side / 2;
		const int	 base = ( side & 1 ) << axis;
		const int	 step = 1 << ( 1 - axis );
		const double sign = side & 1 ? 1 : -1;
		double		 firstNormal[ 3 ];
		double		 firstOffset = 0;
		double		 flatOffset	 = DBL_MAX;
		double		 nearest	 = DBL_MAX;
		bool		 flat		 = true;
		int			 hits		 = 0;
		for ( int row = 0; row <= segments; ++row ) {
			const double v = double( row ) / segments;
			for ( int col = 0; col <= segments; ++col ) {
				const double u = double( col ) / segments;
				double		 target[ 3 ];
				for ( int component = 0; component < 3; ++component ) {
					const double nearEdge =
						corners[ base ][ component ] * ( 1 - u ) + corners[ base + step ][ component ] * u;
					const double farEdge =
						corners[ base + 4 ][ component ] * ( 1 - u ) + corners[ base + step + 4 ][ component ] * u;
					target[ component ] = nearEdge * ( 1 - v ) + farEdge * v;
				}
				procAreaExit_t exit;
				if ( !TraceProjectorSideRay( areas, limits, remainingWork, anchor, target, owner, sourceBsp,
											 sourceWorld, triangles, ignoredSurface, exit ) ) {
					return false;
				}
				if ( !exit.hit ) {
					continue;
				}
				const double facing = sign * ProjectorSideDot( exit.normal, basis[ axis ] );
				// End caps and adjacent walls do not support this side.
				if ( facing < 0.5 || facing + 1e-5 < fabs( ProjectorSideDot( exit.normal, basis[ 1 - axis ] ) ) ||
					 facing + 1e-5 < fabs( ProjectorSideDot( exit.normal, basis[ 2 ] ) ) ) {
					continue;
				}
				const double offset = ProjectorSideDot( exit.normal, exit.point );
				if ( hits == 0 ) {
					memcpy( firstNormal, exit.normal, sizeof( firstNormal ) );
					firstOffset = offset;
				}
				flat &= ProjectorSideDot( exit.normal, firstNormal ) >= 0.9999 &&
						fabs( ProjectorSideDot( firstNormal, exit.point ) - firstOffset ) <= 0.01;
				flatOffset = fmin( flatOffset, ProjectorSideDot( firstNormal, exit.point ) );
				nearest	   = fmin( nearest, sign * ProjectorSideDot( basis[ axis ], exit.point ) );
				++hits;
			}
		}
		if ( hits == 0 ) {
			continue;
		}
		projectorSideWall_t &wall = walls[ wallCount ];
		for ( int component = 0; component < 3; ++component ) {
			wall.normal[ component ] = flat ? firstNormal[ component ] : sign * basis[ axis ][ component ];
		}
		wall.offset = ( flat ? flatOffset : nearest ) - 0.02;
		if ( ProjectorSideDot( wall.normal, anchor ) < wall.offset ) {
			++wallCount;
		}
	}
	return true;
}

static lightProjector_t EncodeProjectorSides( const lightProjector_t &projector, const double bounds[ 4 ] ) {
	lightProjector_t candidate	 = projector;
	const double	 centerRight = ( bounds[ 0 ] + bounds[ 1 ] ) * 0.5;
	const double	 centerUp	 = ( bounds[ 2 ] + bounds[ 3 ] ) * 0.5;
	for ( int axis = 0; axis < 3; ++axis ) {
		candidate.target[ axis ] =
			float( projector.target[ axis ] + centerRight * projector.right[ axis ] + centerUp * projector.up[ axis ] );
		candidate.right[ axis ] = float( projector.right[ axis ] * ( bounds[ 1 ] - bounds[ 0 ] ) * 0.5 );
		candidate.up[ axis ]	= float( projector.up[ axis ] * ( bounds[ 3 ] - bounds[ 2 ] ) * 0.5 );
	}
	return candidate;
}

bool FitProjectorAreaSides( const procAreaView_t &areas, const bspSettings_t &limits, uint64_t &remainingWork,
							lightProjector_t &spot, bool &trimmed, const bspView_t *sourceBsp,
							const bspModel_t *sourceWorld, const worldTriangleTrace_t *triangles, int ignoredSurface,
							bool preserveReceiverDepth ) {
	trimmed = false;
	if ( areas.AreaCount( ) == 0 ) {
		return true;
	}
	if ( ( sourceBsp == NULL ) != ( sourceWorld == NULL ) ) {
		return false;
	}
	const double full[ 4 ]	 = { -1, 1, -1, 1 };
	const double center[ 4 ] = { 0, 0, 0, 0 };
	double		 corners[ 8 ][ 3 ];
	if ( !ProjectorCorners( spot, center, corners ) ) {
		return true;
	}
	double endpoints[ 2 ][ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		endpoints[ 0 ][ axis ] = corners[ 0 ][ axis ];
		endpoints[ 1 ][ axis ] = corners[ 4 ][ axis ];
	}
	double		 anchor[ 3 ];
	int			 owner			= procAreaView_t::SOLID;
	double		 anchorFraction = 0;
	const double fractions[]	= { 0.125, 0.25, 0.5, 0.75, 0.875 };
	for ( int i = 0; i < 5 && owner < 0; ++i ) {
		anchorFraction = fractions[ i ];
		for ( int axis = 0; axis < 3; ++axis ) {
			anchor[ axis ] =
				endpoints[ 0 ][ axis ] + anchorFraction * ( endpoints[ 1 ][ axis ] - endpoints[ 0 ][ axis ] );
		}
		owner = areas.AreaAt( anchor );
		if ( owner >= 0 && sourceBsp != NULL ) {
			worldRay_t hit;
			if ( !TraceWorldRay( *sourceBsp, *sourceWorld, anchor, anchor, limits, remainingWork, hit ) ) {
				return false;
			}
			if ( hit.startSolid ) {
				owner = procAreaView_t::SOLID;
			}
		}
	}
	if ( owner < 0 || !ProjectorCorners( spot, full, corners ) ) {
		return true;
	}
	procAreaContainment_t volume;
	procAreaDiagnostic_t  diagnostic;
	// Portal planes divide open space for visibility. The physical fit can span
	// those leaves and is bounded by the first solid leaf or source surface.
	bool openAreas[ procAreaView_t::MAX_AREAS ];
	for ( int area = 0; area < areas.AreaCount( ); ++area ) {
		openAreas[ area ] = true;
	}
	if ( !areas.ContainsFrustum( corners, owner, limits, remainingWork, volume, diagnostic, false, openAreas ) ) {
		return diagnostic.error == PROC_AREA_BAD_QUERY;
	}
	const bool originalContained = volume.contained;
	if ( originalContained && sourceBsp == NULL && triangles == NULL ) {
		return true;
	}

	// Start with a narrow central volume. Only shorten the caps if it
	// intersects solid even with this small aperture.
	lightProjector_t fitted		 = spot;
	double bounds[ 4 ] = { -0.05, 0.05, -0.05, 0.05 };
	if ( !ProjectorCorners( spot, bounds, corners ) ) {
		return true;
	}
	if ( !areas.ContainsFrustum( corners, owner, limits, remainingWork, volume, diagnostic, false, openAreas ) ) {
		return diagnostic.error == PROC_AREA_BAD_QUERY;
	}
	if ( !volume.contained ) {
		double capFraction[ 2 ]	 = { 0, 1 };
		double axisLengthSquared = 0;
		for ( int axis = 0; axis < 3; ++axis ) {
			const double span = endpoints[ 1 ][ axis ] - endpoints[ 0 ][ axis ];
			axisLengthSquared += span * span;
		}
		const double axisLength = sqrt( axisLengthSquared );
		if ( !( axisLength > 0.04 ) ) {
			return true;
		}
		for ( int cap = 0; cap < 2; ++cap ) {
			procAreaExit_t exit;
			if ( !areas.FirstExit( anchor, endpoints[ cap ], owner, limits, remainingWork, exit, diagnostic, true ) ) {
				return diagnostic.error == PROC_AREA_BAD_QUERY;
			}
			if ( exit.hit ) {
				const double span	= cap - anchorFraction;
				const double margin = fmin( fabs( span ) * exit.fraction, 0.02 / axisLength );
				capFraction[ cap ]	= anchorFraction + span * exit.fraction + ( cap == 0 ? margin : -margin );
			}
		}
		if ( ( capFraction[ 1 ] - capFraction[ 0 ] ) * axisLength < 0.04 ) {
			return true;
		}
		fitted.nearDepth = 0;
		fitted.farDepth	 = 0;
		for ( int axis = 0; axis < 3; ++axis ) {
			const double span	 = double( spot.end[ axis ] ) - spot.start[ axis ];
			fitted.start[ axis ] = float( spot.start[ axis ] + capFraction[ 0 ] * span );
			fitted.end[ axis ]	 = float( spot.start[ axis ] + capFraction[ 1 ] * span );
			const double raySpan = endpoints[ 1 ][ axis ] - endpoints[ 0 ][ axis ];
			fitted.nearDepth += float( ( endpoints[ 0 ][ axis ] - spot.origin[ axis ] + capFraction[ 0 ] * raySpan ) *
									   spot.direction[ axis ] );
			fitted.farDepth += float( ( endpoints[ 0 ][ axis ] - spot.origin[ axis ] + capFraction[ 1 ] * raySpan ) *
									  spot.direction[ axis ] );
		}
		if ( !ProjectorCorners( fitted, bounds, corners ) ) {
			return true;
		}
		if ( !areas.ContainsFrustum( corners, owner, limits, remainingWork, volume, diagnostic, false, openAreas ) ) {
			return diagnostic.error == PROC_AREA_BAD_QUERY;
		}
		if ( !volume.contained ) {
			return true;
		}
	}
	projectorSideWall_t walls[ 4 ];
	int					wallCount = 0;
	if ( !ProjectorCorners( fitted, full, corners ) ) {
		return true;
	}
	if ( !SampleProjectorSideWalls( areas, limits, remainingWork, fitted, anchor, owner, corners, walls, wallCount,
									sourceBsp, sourceWorld, triangles, ignoredSurface ) ) {
		return false;
	}
	if ( originalContained && ProjectorInsideSideWalls( corners, walls, wallCount ) ) {
		return true;
	}
	if ( !ProjectorCorners( fitted, bounds, corners ) ) {
		return true;
	}
	if ( !ProjectorInsideSideWalls( corners, walls, wallCount ) ) {
		// A transverse support that leaves no central beam cannot seed this fit.
		wallCount = 0;
		if ( originalContained ) {
			return true;
		}
	}
	for ( int side = 0; side < 4; ++side ) {
		double outside = full[ side ];
		for ( int iteration = 0; iteration < 8; ++iteration ) {
			const double inside = bounds[ side ];
			bounds[ side ]		= iteration == 0 ? outside : ( inside + outside ) * 0.5;
			if ( !ProjectorCorners( fitted, bounds, corners ) ) {
				return true;
			}
			if ( !ProjectorInsideSideWalls( corners, walls, wallCount ) ) {
				volume.contained = false;
			} else if ( !areas.ContainsFrustum( corners, owner, limits, remainingWork, volume, diagnostic, false,
												openAreas ) ) {
				if ( diagnostic.error != PROC_AREA_BAD_QUERY ) {
					return false;
				}
				volume.contained = false;
			}
			if ( volume.contained && iteration == 0 ) {
				break;
			}
			if ( !volume.contained ) {
				outside		   = bounds[ side ];
				bounds[ side ] = inside;
			}
		}
	}

	lightProjector_t candidate								   = EncodeProjectorSides( fitted, bounds );
	bool			 reachedAreas[ procAreaView_t::MAX_AREAS ] = { };
	// Check the actual float values written to the map after encoding the
	// asymmetric cone as a shifted target and scaled right/up vectors.
	if ( !ProjectorCorners( candidate, full, corners ) || !ProjectorInsideSideWalls( corners, walls, wallCount ) ) {
		return true;
	}
	if ( !areas.ContainsFrustum( corners, owner, limits, remainingWork, volume, diagnostic, false, openAreas,
								 reachedAreas ) ) {
		return diagnostic.error == PROC_AREA_BAD_QUERY;
	}
	if ( !volume.contained ) {
		return true;
	}

	// The strict fit supplies the boundary. Extend each fitted face a little into
	// solid to keep receivers off the black falloff border. Padding alone must
	// never add a render area beyond those reached by the unpadded volume.
	const lightProjector_t strict = fitted;
	double				   fullCorners[ 8 ][ 3 ];
	if ( !ProjectorCorners( strict, full, fullCorners ) ) {
		return true;
	}
	for ( int face = 0; face < 6; ++face ) {
		lightProjector_t padded = fitted;
		double			 paddedBounds[ 4 ];
		memcpy( paddedBounds, bounds, sizeof( paddedBounds ) );
		if ( face < 2 ) {
			const float *originalCap = face == 0 ? spot.start : spot.end;
			float		*cap		 = face == 0 ? padded.start : padded.end;
			double		 delta[ 3 ];
			double		 lengthSquared = 0;
			for ( int axis = 0; axis < 3; ++axis ) {
				delta[ axis ] = double( originalCap[ axis ] ) - cap[ axis ];
				lengthSquared += delta[ axis ] * delta[ axis ];
			}
			if ( lengthSquared <= 1e-12 ) {
				continue;
			}
			const double distance = fmin( LIGHT_RAY_RECEIVER_MARGIN + 0.02, sqrt( lengthSquared ) );
			const double fraction = distance / sqrt( lengthSquared );
			for ( int axis = 0; axis < 3; ++axis ) {
				cap[ axis ] = float( cap[ axis ] + fraction * delta[ axis ] );
			}
		} else {
			const int side = face - 2;
			if ( bounds[ side ] == full[ side ] ) {
				continue;
			}
			const int opposite	   = 1 << ( side / 2 );
			double	  widthSquared = 0;
			for ( int axis = 0; axis < 3; ++axis ) {
				const double width = fullCorners[ 4 + opposite ][ axis ] - fullCorners[ 4 ][ axis ];
				widthSquared += width * width;
			}
			if ( widthSquared <= 1e-12 ) {
				continue;
			}
			const double margin	 = 2 * ( LIGHT_RAY_RECEIVER_MARGIN + 0.02 ) / sqrt( widthSquared );
			paddedBounds[ side ] = side & 1 ? fmin( 1, bounds[ side ] + margin ) : fmax( -1, bounds[ side ] - margin );
		}
		const lightProjector_t trial = EncodeProjectorSides( padded, paddedBounds );
		if ( !ProjectorCorners( trial, full, corners ) ) {
			continue;
		}
		if ( !areas.ContainsFrustum( corners, owner, limits, remainingWork, volume, diagnostic, true, reachedAreas ) ) {
			if ( diagnostic.error != PROC_AREA_BAD_QUERY ) {
				return false;
			}
			continue;
		}
		if ( volume.contained ) {
			fitted = padded;
			memcpy( bounds, paddedBounds, sizeof( bounds ) );
			candidate = trial;
		}
	}
	// A center ray can hit an upper tread while the fitted aperture reaches
	// lower ones. Trace that aperture before restoring any of the measured cap.
	if ( preserveReceiverDepth && memcmp( fitted.end, spot.end, sizeof( spot.end ) ) != 0 ) {
		lightProjector_t receiverFit = fitted;
		memcpy( receiverFit.end, spot.end, sizeof( receiverFit.end ) );
		double nearestHit		 = 1;
		double furthestHit		 = 0;
		double spanLengthSquared = 0;
		for ( int axis = 0; axis < 3; ++axis ) {
			const double span = double( receiverFit.end[ axis ] ) - receiverFit.start[ axis ];
			spanLengthSquared += span * span;
		}
		const double spanLength = sqrt( spanLengthSquared );
		for ( int y = 0; y <= 4; ++y ) {
			for ( int x = 0; x <= 4; ++x ) {
				const double u		  = bounds[ 0 ] + ( bounds[ 1 ] - bounds[ 0 ] ) * x * 0.25;
				const double v		  = bounds[ 2 ] + ( bounds[ 3 ] - bounds[ 2 ] ) * y * 0.25;
				const double ray[ 4 ] = { u, u, v, v };
				if ( !ProjectorCorners( receiverFit, ray, corners ) ) {
					continue;
				}
				double rayAnchor[ 3 ];
				for ( int axis = 0; axis < 3; ++axis ) {
					rayAnchor[ axis ] =
						corners[ 0 ][ axis ] + anchorFraction * ( corners[ 4 ][ axis ] - corners[ 0 ][ axis ] );
				}
				const int rayArea = areas.AreaAt( rayAnchor );
				if ( rayArea < 0 || !reachedAreas[ rayArea ] ) {
					continue;
				}
				procAreaExit_t exit;
				if ( !areas.FirstExit( rayAnchor, corners[ 4 ], rayArea, limits, remainingWork, exit, diagnostic,
									   true ) ) {
					if ( diagnostic.error != PROC_AREA_BAD_QUERY ) {
						return false;
					}
					continue;
				}
				const double hit = exit.hit ? anchorFraction + ( 1 - anchorFraction ) * exit.fraction : 1;
				nearestHit		 = fmin( nearestHit, hit );
				furthestHit		 = fmax( furthestHit, hit );
			}
		}
		if ( ( furthestHit - nearestHit ) * spanLength > LIGHT_RAY_RECEIVER_MARGIN ) {
			const double capFraction = fmin( 1, furthestHit + LIGHT_RAY_DEPTH_PADDING / spanLength );
			for ( int axis = 0; axis < 3; ++axis ) {
				const double start		= receiverFit.start[ axis ];
				receiverFit.end[ axis ] = float( start + capFraction * ( receiverFit.end[ axis ] - start ) );
			}
			const lightProjector_t trial = EncodeProjectorSides( receiverFit, bounds );
			if ( capFraction > 0 && ProjectorCorners( trial, full, corners ) ) {
				if ( !areas.ContainsFrustum( corners, owner, limits, remainingWork, volume, diagnostic, true,
											 reachedAreas ) ) {
					if ( diagnostic.error != PROC_AREA_BAD_QUERY ) {
						return false;
					}
				} else if ( volume.contained ) {
					fitted	  = receiverFit;
					candidate = trial;
				}
			}
		}
	}
	if ( memcmp( fitted.start, spot.start, sizeof( spot.start ) ) == 0 &&
		 memcmp( fitted.end, spot.end, sizeof( spot.end ) ) == 0 && memcmp( bounds, full, sizeof( bounds ) ) == 0 ) {
		return true;
	}
	// Recalculate axial depths from the accepted near and far cap centers.
	if ( !ProjectorCorners( candidate, center, corners ) ) {
		return false;
	}
	candidate.nearDepth = 0;
	candidate.farDepth	= 0;
	for ( int axis = 0; axis < 3; ++axis ) {
		candidate.nearDepth +=
			float( ( corners[ 0 ][ axis ] - candidate.origin[ axis ] ) * candidate.direction[ axis ] );
		candidate.farDepth +=
			float( ( corners[ 4 ][ axis ] - candidate.origin[ axis ] ) * candidate.direction[ axis ] );
	}
	spot	= candidate;
	trimmed = true;
	return true;
}

int PointTrimSegments( const lightRaySettings_t &settings ) {
	if ( !( settings.spacing > 0 && settings.spacing <= FLT_MAX && settings.referenceDepth > 0 &&
			settings.referenceDepth <= FLT_MAX ) ) {
		return 0;
	}
	const double segments = ceil( 2 * settings.referenceDepth / settings.spacing );
	return segments <= 51 ? ( segments >= 1 ? int( segments ) : 1 ) : 0;
}

bool TrimPointLight( const bspView_t &bsp, const bspModel_t &world, const retainedLight_t &light,
					 const lightRaySettings_t &settings, const bspSettings_t &limits, uint64_t &remainingWork,
					 pointLightBounds_t &out, const worldTriangleTrace_t *triangles ) {
	out				   = pointLightBounds_t( );
	const int segments = PointTrimSegments( settings );
	if ( segments == 0 || !( light.nativeRadius > 0 && light.nativeRadius <= 4096 ) ) {
		return false;
	}
	if ( light.protectedSource || light.targetEntity >= 0 || light.zeroContribution ) {
		return true;
	}
	const double	   start[ 3 ]	= { light.origin[ 0 ], light.origin[ 1 ], light.origin[ 2 ] };
	const double	   original		= light.nativeRadius;
	double			   minimum[ 3 ] = { };
	double			   maximum[ 3 ] = { };
	pointLightBounds_t result;
	for ( int face = 0; face < 6; ++face ) {
		const int	 axis	  = face / 2;
		const int	 u		  = ( axis + 1 ) % 3;
		const int	 v		  = ( axis + 2 ) % 3;
		const double sign	  = ( face & 1 ) != 0 ? 1 : -1;
		int			 hits	  = 0;
		int			 misses	  = 0;
		double		 nearest  = original;
		double		 furthest = 0;
		int			 count	  = segments;
		for ( int pass = 0; pass < 2; ++pass ) {
			for ( int y = 0; y <= count; ++y ) {
				for ( int x = 0; x <= count; ++x ) {
					if ( pass == 1 && ( ( x | y ) & 1 ) == 0 ) {
						continue;
					}
					double delta[ 3 ];
					delta[ axis ]		  = sign * original;
					delta[ u ]			  = ( 2.0 * x / count - 1 ) * original;
					delta[ v ]			  = ( 2.0 * y / count - 1 ) * original;
					const double end[ 3 ] = { start[ 0 ] + delta[ 0 ], start[ 1 ] + delta[ 1 ],
											  start[ 2 ] + delta[ 2 ] };
					worldRay_t	 hit;
					if ( !TraceWorldRay( bsp, world, start, end, limits, remainingWork, hit ) ) {
						return false;
					}
					++result.rays;
					if ( hit.startSolid || hit.fraction <= 0.01 / original ) {
						out.rays = result.rays;
						return true;
					}
					worldTriangleHit_t triangle;
					if ( triangles != NULL && !triangles->Trace( start, end, -1, limits, remainingWork, triangle ) ) {
						return false;
					}
					const bool	 triangleFirst = triangle.surface >= 0 && triangle.fraction < hit.fraction;
					const double fraction	   = triangleFirst ? triangle.fraction : hit.fraction;
					if ( fraction <= 0.01 / original ) {
						out.rays = result.rays;
						return true;
					}
					if ( hit.brush < 0 && !triangleFirst ) {
						result.escapedFaces |= 1 << face;
						++misses;
					} else {
						const double depth = fraction * original;
						nearest			   = depth < nearest ? depth : nearest;
						furthest		   = depth > furthest ? depth : furthest;
						++hits;
					}
					for ( int component = 0; component < 3; ++component ) {
						const double distance = delta[ component ] * fraction;
						minimum[ component ]  = distance < minimum[ component ] ? distance : minimum[ component ];
						maximum[ component ]  = distance > maximum[ component ] ? distance : maximum[ component ];
					}
				}
			}
			if ( hits == 0 || ( misses == 0 && furthest - nearest <= fmax( 16, furthest * 0.2 ) ) ) {
				break;
			}
			count *= 2;
		}
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		const double lo		  = ( result.escapedFaces & ( 1 << ( axis * 2 ) ) ) != 0
									? -original
									: fmax( -original, minimum[ axis ] - LIGHT_RAY_DEPTH_PADDING );
		const double hi		  = ( result.escapedFaces & ( 2 << ( axis * 2 ) ) ) != 0
									? original
									: fmin( original, maximum[ axis ] + LIGHT_RAY_DEPTH_PADDING );
		result.radius[ axis ] = float( ( hi - lo ) * 0.5 );
		result.origin[ axis ] = float( start[ axis ] + ( hi + lo ) * 0.5 );
		result.center[ axis ] = light.origin[ axis ] - result.origin[ axis ];
		result.trimmed		  = result.trimmed || lo > -original + 0.01 || hi < original - 0.01;
	}
	out = result;
	return true;
}

bool retainedLightSet_t::Fail( lightError_t error ) {
	diagnostic.error = error;
	valid			 = false;
	lights.Clear( );
	return false;
}

bool retainedLightSet_t::Step( uint64_t references ) {
	if ( settings.limits.cancelled != NULL && settings.limits.cancelled( settings.limits.context ) ) {
		return Fail( LIGHT_CANCELLED );
	}
	if ( references > settings.limits.maximumReferences - diagnostic.references ) {
		return Fail( LIGHT_WORK_LIMIT );
	}
	diagnostic.references += references;
	return true;
}

bool retainedLightSet_t::Decode( const entityView_t &source, int entity, retainedLight_t &light ) {
	diagnostic.sourceEntity = entity;
	diagnostic.targetEntity = -1;
	if ( !Step( uint64_t( source.Entity( entity )->pairCount ) * 16 + 1 ) ) {
		return false;
	}
	light.sourceEntity = entity;
	bool found;
	int	 flags = 0;
	if ( !source.Vector( entity, "origin", light.origin, found ) || !found ||
		 !source.Vector( entity, "_color", light.sourceColor, found ) ||
		 !Scalar( source, entity, "light", light.intensity ) || !Scalar( source, entity, "scale", light.scale ) ||
		 !Integer( source, entity, "spawnflags", 2147483647, flags ) ) {
		return Fail( LIGHT_BAD_NUMBER );
	}
	if ( light.scale < 0 ) {
		return Fail( LIGHT_BAD_NUMBER );
	}
	if ( !Integer( source, entity, "style", 253, light.style ) ) {
		return Fail( LIGHT_BAD_STYLE );
	}
	light.spawnFlags  = unsigned( flags );
	light.startOff	  = ( flags & 4 ) != 0;
	light.subtractive = light.intensity < 0;
	double radius	  = sqrt( fabs( double( light.intensity ) ) ) * 32.0;
	if ( radius < 64 ) {
		radius = 64;
	} else if ( radius > 4096 ) {
		radius = 4096;
	}
	light.nativeRadius		= float( radius );
	const double brightness = double( light.intensity ) * double( light.scale ) / 300.0;
	light.zeroContribution	= true;
	bool emptyPattern		= false;
	bool hasSamples			= false;
	for ( int channel = 0; channel < 3; ++channel ) {
		if ( light.sourceColor[ channel ] < 0 ) {
			return Fail( LIGHT_BAD_NUMBER );
		}
		if ( light.style != 0 ) {
			if ( !Step( uint64_t( source.Entity( 0 )->pairCount ) + 1 ) ) {
				return false;
			}
			char key[ 32 ];
			idStr::snPrintf( key, sizeof( key ), "ls_%d%c", light.style, "rgb"[ channel ] );
			const entityString_t *pattern = source.Find( 0, key );
			if ( pattern != NULL ) {
				if ( !Step( uint64_t( pattern->length ) + 1 ) ) {
					return false;
				}
				const char *text = source.StringData( *pattern );
				for ( int i = 0; i < pattern->length; ++i ) {
					if ( text[ i ] < 'a' || text[ i ] > 'z' ) {
						return Fail( LIGHT_BAD_STYLE );
					}
				}
				if ( pattern->length ) {
					hasSamples					= true;
					light.styleColor[ channel ] = float( text[ 0 ] - 'a' ) / 12.0f;
				} else {
					// CG_RunLightStyles uses white when a worldspawn explicitly
					// clears a preset. Keep the unmodulated source intensity.
					emptyPattern = true;
				}
			} else if ( light.style <= 13 ) {
				// A missing channel inherits the preset, unlike an empty one.
				hasSamples = true;
			}
		}
		const double color =
			brightness * double( light.sourceColor[ channel ] ) * double( light.styleColor[ channel ] );
		if ( color > FLT_MAX || color < -FLT_MAX ) {
			return Fail( LIGHT_BAD_NUMBER );
		}
		light.timeZeroColor[ channel ] = float( color );
		light.zeroContribution		   = light.zeroContribution && color == 0;
	}
	// All three channels share one length. Only 1..31 are world styles.
	if ( emptyPattern && ( hasSamples || light.style >= 32 ) ) {
		return Fail( LIGHT_BAD_STYLE );
	}
	light.protectedSource = light.style != 0 || light.startOff || light.subtractive;
	for ( int i = 0; i < source.Entity( entity )->pairCount; ++i ) {
		const entityPair_t *pair = source.Pair( entity, i );
		if ( !Step( uint64_t( pair->key.length ) + 1 ) ) {
			return false;
		}
		if ( pair->value.length == 0 ) {
			continue;
		}
		const char *key	   = source.StringData( pair->key );
		const int	length = pair->key.length;
		bool		script = length >= 6;
		for ( int character = 0; character < 6 && script; ++character ) {
			const unsigned char value = static_cast<unsigned char>( key[ length - 6 + character ] );
			script = ( value >= 'A' && value <= 'Z' ? value + 'a' - 'A' : value ) == "script"[ character ];
		}
		light.protectedSource = light.protectedSource || script || source.Equal( pair->key, "targetname" ) ||
								source.Equal( pair->key, "script_targetname" );
	}
	const entityString_t *target = source.Find( entity, "target" );
	if ( target != NULL && target->length != 0 ) {
		int	 firstExactTarget = -1;
		bool ambiguous		  = false;
		for ( int candidate = 0; candidate < source.Count( ); ++candidate ) {
			if ( !Step( uint64_t( source.Entity( candidate )->pairCount ) + uint64_t( target->length ) + 1 ) ) {
				return false;
			}
			const entityString_t *name = source.Find( candidate, "targetname" );
			if ( name != NULL && SameValue( source, *target, *name ) ) {
				if ( light.targetEntity != -1 ) {
					if ( !settings.q3map2TargetCompatibility ) {
						return Fail( LIGHT_AMBIGUOUS_TARGET );
					}
					ambiguous = true;
				} else {
					light.targetEntity		= candidate;
					diagnostic.targetEntity = candidate;
				}
				if ( settings.q3map2TargetCompatibility && firstExactTarget == -1 ) {
					if ( !Step( target->length ) ) {
						return false;
					}
					if ( memcmp( source.StringData( *target ), source.StringData( *name ), target->length ) == 0 ) {
						firstExactTarget = candidate;
					}
				}
			}
		}
		if ( ambiguous ) {
			if ( firstExactTarget == -1 ) {
				return Fail( LIGHT_AMBIGUOUS_TARGET );
			}
			light.targetEntity			  = firstExactTarget;
			diagnostic.targetEntity		  = firstExactTarget;
			light.ambiguousTargetResolved = true;
		}
		if ( light.targetEntity == -1 ) {
			if ( !settings.q3map2TargetCompatibility ) {
				return Fail( LIGHT_MISSING_TARGET );
			}
			if ( !Scalar( source, entity, "radius", light.targetRadius ) || light.targetRadius <= 0 ) {
				return Fail( LIGHT_BAD_NUMBER );
			}
			light.missingTargetFallback = true;
			light.protectedSource		= true;
			return true;
		}
		float point[ 3 ];
		if ( !Step( uint64_t( source.Entity( light.targetEntity )->pairCount ) + 1 ) ||
			 !source.Vector( light.targetEntity, "origin", point, found ) || !found ||
			 !Scalar( source, entity, "radius", light.targetRadius ) || light.targetRadius <= 0 ) {
			return diagnostic.error != LIGHT_OK ? false : Fail( LIGHT_BAD_NUMBER );
		}
		double distanceSquared = 0;
		for ( int axis = 0; axis < 3; ++axis ) {
			const double delta = double( point[ axis ] ) - double( light.origin[ axis ] );
			if ( delta > FLT_MAX || delta < -FLT_MAX ) {
				return Fail( LIGHT_BAD_NUMBER );
			}
			light.targetVector[ axis ] = float( delta );
			distanceSquared += delta * delta;
		}
		const double distance = sqrt( distanceSquared );
		if ( distance < 0.01 || distance > FLT_MAX ) {
			return Fail( LIGHT_DEGENERATE_TARGET );
		}
		light.targetDistance = float( distance );
		for ( int axis = 0; axis < 3; ++axis ) {
			light.direction[ axis ] = float( double( light.targetVector[ axis ] ) / distance );
		}
	}
	return true;
}

bool retainedLightSet_t::Open( const entityView_t &source, uint64_t sourceBytes, const lightSettings_t &options ) {
	lights.Clear( );
	valid	   = false;
	settings   = options;
	diagnostic = lightDiagnostic_t( );
	if ( !source.IsValid( ) || sourceBytes > 512u * 1024u * 1024u || settings.maximumLights < 0 ||
		 settings.maximumLights > 65536 ) {
		return Fail( LIGHT_BAD_SOURCE );
	}
	// The caller's borrowed input and entity index coexist with the output.
	if ( sourceBytes > settings.limits.memoryLimit ||
		 source.MemoryBytes( ) > settings.limits.memoryLimit - sourceBytes ) {
		return Fail( LIGHT_MEMORY_LIMIT );
	}
	const uint64_t base	 = sourceBytes + source.MemoryBytes( ) + sizeof( retainedLightSet_t ) + 4096;
	int			   count = 0;
	for ( int entity = 0; entity < source.Count( ); ++entity ) {
		diagnostic.sourceEntity = entity;
		if ( !Step( uint64_t( source.Entity( entity )->pairCount ) + 1 ) ) {
			return false;
		}
		const entityString_t *classname = source.Find( entity, "classname" );
		if ( classname != NULL && source.Equal( *classname, "light" ) ) {
			if ( count == settings.maximumLights ) {
				return Fail( LIGHT_COUNT_LIMIT );
			}
			++count;
		}
	}
	diagnostic.requiredBytes = base + uint64_t( count + 16 ) * sizeof( retainedLight_t );
	if ( diagnostic.requiredBytes > settings.limits.memoryLimit ) {
		return Fail( LIGHT_MEMORY_LIMIT );
	}
	lights.SetNum( count );
	int written = 0;
	for ( int entity = 0; entity < source.Count( ); ++entity ) {
		diagnostic.sourceEntity = entity;
		if ( !Step( uint64_t( source.Entity( entity )->pairCount ) + 1 ) ) {
			return false;
		}
		const entityString_t *classname = source.Find( entity, "classname" );
		if ( classname != NULL && source.Equal( *classname, "light" ) ) {
			// Decode a local record because a failed Step clears owned storage.
			retainedLight_t light;
			if ( !Decode( source, entity, light ) ) {
				return false;
			}
			lights[ written++ ] = light;
		}
	}
	valid = true;
	return true;
}

bool retainedLightSet_t::IsValid( ) const {
	return valid;
}

int retainedLightSet_t::Count( ) const {
	return valid ? lights.Num( ) : 0;
}

const retainedLight_t *retainedLightSet_t::Light( int index ) const {
	return valid && index >= 0 && index < lights.Num( ) ? &lights[ index ] : NULL;
}

const lightDiagnostic_t &retainedLightSet_t::Diagnostic( ) const {
	return diagnostic;
}

namespace {
struct lightOverlap_t {
	int	   index;
	int	   entity;
	double volume;
	double minimum[ 3 ];
	double maximum[ 3 ];
	double corners[ 8 ][ 3 ];
	bool   projected;
};

static int CompareLightVolumes( const lightOverlap_t *a, const lightOverlap_t *b ) {
	if ( a->volume != b->volume ) {
		return a->volume > b->volume ? -1 : 1;
	}
	return a->entity - b->entity;
}

static bool SameAuthoredLightColor( const retainedLight_t &parent, const retainedLight_t &child ) {
	const float parentPeak =
		fmaxf( parent.sourceColor[ 0 ], fmaxf( parent.sourceColor[ 1 ], parent.sourceColor[ 2 ] ) );
	const float childPeak = fmaxf( child.sourceColor[ 0 ], fmaxf( child.sourceColor[ 1 ], child.sourceColor[ 2 ] ) );
	if ( parentPeak <= 0 || childPeak <= 0 ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( fabsf( parent.sourceColor[ axis ] / parentPeak - child.sourceColor[ axis ] / childPeak ) > 0.00001f ) {
			return false;
		}
	}
	return true;
}
} // namespace

bool GroupAuthoredLights( const retainedLightSet_t &lights, const idList<lightProjector_t> &projectors,
						  idList<pointLightBounds_t> &bounds, const bspSettings_t &limits, uint64_t &work ) {
	const int	   count   = lights.Count( );
	const uint64_t storage = uint64_t( count + 16 ) *
							 ( sizeof( lightOverlap_t ) + sizeof( pointLightBounds_t ) + sizeof( lightProjector_t ) );
	if ( !lights.IsValid( ) || count != bounds.Num( ) || count != projectors.Num( ) || count > 4096 ||
		 storage >= limits.memoryLimit ) {
		return false;
	}
	bspSettings_t hullLimits = limits;
	hullLimits.memoryLimit -= size_t( storage );
	idList<lightOverlap_t> sorted;
	sorted.Resize( count );
	for ( int i = 0; i < count; ++i ) {
		const retainedLight_t	 &light = *lights.Light( i );
		const pointLightBounds_t &box	= bounds[ i ];
		if ( light.protectedSource || light.zeroContribution || light.subtractive || light.targetEntity >= 0 ) {
			continue;
		}
		lightOverlap_t shape;
		shape.index		= i;
		shape.entity	= light.sourceEntity;
		shape.volume	= 1;
		shape.projected = light.targetEntity >= 0;
		if ( shape.projected ) {
			const double footprint[ 4 ] = { -1, 1, -1, 1 };
			if ( !ProjectorCorners( projectors[ i ], footprint, shape.corners ) ||
				 !ConvexFrustumVolume( shape.corners, NULL, hullLimits, work, shape.volume ) ||
				 !( shape.volume > 0 ) ) {
				return false;
			}
		}
		for ( int axis = 0; axis < 3; ++axis ) {
			if ( shape.projected ) {
				shape.minimum[ axis ] = shape.corners[ 0 ][ axis ];
				shape.maximum[ axis ] = shape.corners[ 0 ][ axis ];
				for ( int j = 1; j < 8; ++j ) {
					shape.minimum[ axis ] = fmin( shape.minimum[ axis ], shape.corners[ j ][ axis ] );
					shape.maximum[ axis ] = fmax( shape.maximum[ axis ], shape.corners[ j ][ axis ] );
				}
				continue;
			}
			const double origin	  = box.trimmed ? box.origin[ axis ] : light.origin[ axis ];
			const double radius	  = box.trimmed ? box.radius[ axis ] : light.nativeRadius;
			shape.minimum[ axis ] = origin - radius;
			shape.maximum[ axis ] = origin + radius;
			shape.volume *= 2 * radius;
			for ( int corner = 0; corner < 8; ++corner ) {
				shape.corners[ corner ][ axis ] =
					( corner & ( 1 << axis ) ) != 0 ? shape.maximum[ axis ] : shape.minimum[ axis ];
			}
		}
		sorted.Append( shape );
	}
	const uint64_t comparisons = uint64_t( sorted.Num( ) ) * uint64_t( sorted.Num( ) );
	if ( comparisons > work ) {
		return false;
	}
	work -= comparisons;
	sorted.Sort( CompareLightVolumes );
	for ( int i = 0; i < sorted.Num( ); ++i ) {
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			return false;
		}
		const lightOverlap_t &parent = sorted[ i ];
		if ( bounds[ parent.index ].parentEntity >= 0 ) {
			continue;
		}
		for ( int j = i + 1; j < sorted.Num( ); ++j ) {
			const lightOverlap_t &child = sorted[ j ];
			pointLightBounds_t	 &link	= bounds[ child.index ];
			if ( link.parentEntity >= 0 ||
				 !SameAuthoredLightColor( *lights.Light( parent.index ), *lights.Light( child.index ) ) ) {
				continue;
			}
			double shared = 1;
			for ( int axis = 0; axis < 3; ++axis ) {
				const double width = fmin( parent.maximum[ axis ], child.maximum[ axis ] ) -
									 fmax( parent.minimum[ axis ], child.minimum[ axis ] );
				shared *= fmax( 0, width );
			}
			if ( shared > 0 && ( parent.projected || child.projected ) &&
				 !ConvexFrustumVolume( child.corners, parent.corners, hullLimits, work, shared ) ) {
				return false;
			}
			shared = fmin( shared, fmin( parent.volume, child.volume ) );
			if ( shared > fmax( 0.000001, parent.volume * 0.0000000001 ) ) {
				link.parentEntity  = parent.entity;
				link.parentOverlap = float( shared / parent.volume );
			}
		}
	}
	return true;
}
} // namespace q3converter
