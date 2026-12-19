// Authored Raven light records. No fitting, visibility or renderer dependency.
#ifndef __Q3_CONVERTER_LIGHTS_H__
#define __Q3_CONVERTER_LIGHTS_H__
#include "Q3Entities.h"
#include "Q3Shader.h"

namespace q3converter {
struct ambientLight_t {
	bool  present	  = false;
	float origin[ 3 ] = { };
	float radius[ 3 ] = { };
	float color[ 3 ]  = { };
};

bool DecodeAmbientLight( const entityView_t &source, const bspModel_t &world, ambientLight_t &out,
						 bool academy = false );

struct surfaceMesh_t;
class procAreaView_t;

struct sunLight_t {
	int	  sourceSkySurface = -1;
	float origin[ 3 ];
	float radius[ 3 ];
	float color[ 3 ];
	float direction[ 3 ];
};

class sourceGridView_t;
bool RecoverShaftSun( const bspView_t &bsp, const sourceGridView_t &grid, const bspModel_t &world,
					  const float anchor[ 3 ], uint64_t &work, sunLight_t &out, idList<int> &shafts );
bool RecoverGridSun( const sourceGridView_t &grid, const bspModel_t &world, const float anchor[ 3 ], uint64_t &work,
					 sunLight_t &out );

bool DecodeSunLight( const shaderView_t &source, int directive, const bspModel_t &world, sunLight_t &out );
bool BuildSkySurfaceFill( const surfaceMesh_t &mesh, const bspModel_t &world, float intensity, const float color[ 3 ],
						  const bspSettings_t &limits, uint64_t &remainingWork, sunLight_t &out );
bool SameSkySurfaceFill( const sunLight_t &first, const sunLight_t &second );


struct lightRaySettings_t {
	double spacing		  = 8;
	double referenceDepth = 64;
};

struct pointLightBounds_t {
	float origin[ 3 ]  = { };
	float radius[ 3 ]  = { };
	float center[ 3 ]  = { };
	int	  rays		   = 0;
	int	  escapedFaces = 0;
	bool  trimmed	   = false;
	int	  parentEntity	= -1;
	float parentOverlap = 0;
};

enum lightError_t {
	LIGHT_OK,
	LIGHT_BAD_SOURCE,
	LIGHT_BAD_NUMBER,
	LIGHT_BAD_STYLE,
	LIGHT_MISSING_TARGET,
	LIGHT_AMBIGUOUS_TARGET,
	LIGHT_DEGENERATE_TARGET,
	LIGHT_MEMORY_LIMIT,
	LIGHT_WORK_LIMIT,
	LIGHT_COUNT_LIMIT,
	LIGHT_CANCELLED
};

struct retainedLight_t {
	int			 sourceEntity		= -1;
	int			 targetEntity		= -1;
	int			 style				= 0;
	unsigned int spawnFlags			= 0;
	float		 origin[ 3 ]		= { 0, 0, 0 };
	float		 sourceColor[ 3 ]	= { 1, 1, 1 };
	float		 styleColor[ 3 ]	= { 1, 1, 1 };
	float		 timeZeroColor[ 3 ] = { 1, 1, 1 };
	float		 intensity			= 300;
	float		 scale				= 1;
	float		 nativeRadius		= 64;
	float		 targetVector[ 3 ]	= { 0, 0, 0 };
	float		 direction[ 3 ]		= { 0, 0, 1 };
	float		 targetDistance		= 0;
	float		 targetRadius		= 64;
	bool		 startOff			= false;
	bool		 protectedSource	= false;
	bool		 zeroContribution	= false;
	bool		 subtractive		= false;
	bool		 missingTargetFallback	 = false;
	bool		 ambiguousTargetResolved = false;
};

struct lightProjector_t {
	float origin[ 3 ];
	float direction[ 3 ];
	float target[ 3 ];
	float right[ 3 ];
	float up[ 3 ];
	float start[ 3 ];
	float end[ 3 ];
	float targetDepth;
	float nearDepth;
	float farDepth;
};

// Model-derived fixture orientation and aperture.
struct fixtureBeam_t {
	lightProjector_t projector	   = { };
	float			 planeResidual = 0;
};

bool BuildFixtureBeam( const surfaceMesh_t &mesh, const bspSettings_t &limits, uint64_t &work, fixtureBeam_t &out,
					   float maximumResidualFraction = 0.1f );

// Enhancement profiles describe the fixture, independently of nearby authored brightness.
struct modelLightSettings_t {
	const char *sourceModel;
	const char *beamMaterial;
	const char *glowMaterial;
	int			headCount;
	float		associationDistance;
	float		range;
	float		halfAngleDegrees;
	float		intensity;
	float		color[ 3 ];
	bool		shadows;
	float		pulseHz;
	float		pulseFraction;
	float		pulsePhase;
	const char *maskImage;
	float		emitterClearance;
	float		maskContrast;
	float		maximumBeamResidualFraction;
	bool		repeatMask		= false;
	bool		rectangularMask = false;
};

const modelLightSettings_t *FindModelLightSettings( const char *sourceModel );
const modelLightSettings_t *FindSurfaceFixtureSettings( const char *sourceMaterial );
bool ApplyModelLightSettings( const modelLightSettings_t &settings, lightProjector_t &spot );
float ModelLightPulse( const modelLightSettings_t &settings, float seconds );

// Explicit, reviewed map exceptions; never selected by proximity or world coordinates.
struct mapLightRemoval_t {
	int			sourceEntity;
	int			replacementFixture;
	const char *expectedTarget;
	const char *reason;
};

struct mapLightRemovalSettings_t {
	const char				*title;
	const char				*map;
	const char				*sourceBspSha256;
	const mapLightRemoval_t *lights;
	int						 count;
};

const mapLightRemovalSettings_t *FindMapLightRemovals( const char *title, const char *map );

struct fixtureLens_t {
	int	  mesh			 = -1;
	float right[ 3 ]	 = { };
	float up[ 3 ]		 = { };
	float minimum[ 2 ]	 = { };
	float maximum[ 2 ]	 = { };
	float tangent		 = 0;
	float upTangent		 = 0;
	float emitterAdvance = 0;
};

bool PlaceModelFixtureEmitter( const idList<surfaceMesh_t> &meshes, const modelLightSettings_t &settings,
							   const bspSettings_t &limits, uint64_t &work, lightProjector_t &spot,
							   fixtureLens_t &lens );
bool BuildSurfaceFixtureProjector( const surfaceMesh_t &mesh, const modelLightSettings_t &settings,
								   const bspSettings_t &limits, uint64_t &work, lightProjector_t &spot,
								   fixtureLens_t &lens );

bool FixtureLensUv( const surfaceMesh_t &mesh, const fixtureLens_t &lens, const lightProjector_t &spot, float s,
					float t, float uv[ 2 ] );

struct mapSurfaceLight_t {
	int									 sourceSurface;
	int									 boundMoverEntity = -1;
	bool								 supplementalGlow = false;
	int									 surfaceDetail	  = 1;
	bool								 scopedToOwner	  = false;
	float								 origin[ 3 ];
	lightProjector_t					 projector;
	float								 color[ 3 ];
	float								 emittingArea;
	float								 apexOffset;
	bool								 sourceOffsetApplied = false;
	float								 flareCenter[ 3 ] = { };
	float								 flareRight[ 3 ]  = { };
	float								 flareUp[ 3 ]	  = { };
	float								 flareOffset	  = 0;
	const struct fixtureFlareSettings_t *fixtureFlare	  = NULL;
};

struct surfaceRectangleMask_t {
	static constexpr int SIZE = 256;
	int					 bounds[ 2 ][ 2 ];
	unsigned char		 coverage[ 2 ][ SIZE ];
};

bool SurfaceRectangleMaskBounds( const mapSurfaceLight_t &light, int bounds[ 2 ][ 2 ] );
void GenerateSurfaceRectangleMask( surfaceRectangleMask_t &mask );

struct fixtureFlareSettings_t {
	const char *materialSuffix;
	float		spread;
	float		intensity;
	float		clearance;
	float		fallbackRecess;
	bool		deriveRecess;
};

struct surfaceLightSettings_t {
	const char			  *sourceMaterial;
	float				   projectorSpreadDegrees;
	fixtureFlareSettings_t flare;
	float				   sourceOffset		   = 0;
	float				   wallAimSlope		   = 0;
	float				   wallAperturePadding = 0;
	float				   wallBrightnessScale = 1;
};

// Image-space emission only: dark housings remain black independently of face UV tiling.
struct emissionMaskSettings_t {
	const char *sourceMaterial;
	const char *sourceImage;
	float		blackLevel;
	float		whiteLevel;
	float		exponent;
	float		blurSigma			  = 0; // Source-mask texels; zero disables smoothing.
	bool		usePeakChannel		  = false;
	float		supplementalIntensity = 0; // Art-directed light for a visible lamp with no q3map_surfacelight.
	int			surfaceDetail		  = 3;
	bool		stripFalloff		  = false; // Keep repeated lamps at equal strength along the long axis.
};

const emissionMaskSettings_t *FindEmissionMaskSettings( const char *sourceMaterial );
bool GenerateEmissionMask( idList<unsigned char> &rgba, int width, int height, const emissionMaskSettings_t &settings,
						   const bspSettings_t &limits, uint64_t &work, float tint[ 3 ] = NULL );
// Bake repeated source UVs into a finite, black-bordered native projection.
bool ComposeEmissionProjection( const idList<unsigned char> &mask, int maskWidth, int maskHeight,
								idList<unsigned char> &ramp, int width, int height, const float uv[ 2 ][ 3 ],
								const bspSettings_t &limits, uint64_t &work );

const surfaceLightSettings_t &FindSurfaceLightSettings( const char *sourceMaterial );
bool SetSurfaceLightSourceOffset( mapSurfaceLight_t &light, float distance, const float wallAim[ 3 ],
								  float wallAperturePadding );
bool FitSurfaceLightSourceOffset( mapSurfaceLight_t &light, float requested, const float wallAim[ 3 ], float padding,
								  const procAreaView_t &areas, const bspSettings_t &limits, uint64_t &work,
								  float &applied );
bool WidenSurfaceLightProjector( mapSurfaceLight_t &light, float spreadDegrees );
bool ClearSurfaceLightHousing( mapSurfaceLight_t &light );

// The decoded BSP inline surface is mover-local; serialize world spawn origins.
bool PlaceBoundSurfaceLight( mapSurfaceLight_t &light, int moverEntity, const float origin[ 3 ] );

struct projectorTrim_t {
	int	 rays	 = 0;
	bool trimmed = false;
	bool tilted	 = false;
};

class worldTriangleTrace_t;

lightProjector_t SpotlightProjector( const retainedLight_t &light );
bool TrimProjectorDepth( const bspView_t &bsp, const bspModel_t &world, const lightRaySettings_t &settings,
						 const bspSettings_t &limits, uint64_t &remainingWork, lightProjector_t &projector,
						 projectorTrim_t &out, const worldTriangleTrace_t *triangles = NULL, int ignoredSurface = -1,
						 float emitterApexOffset = 0, bool keepCapNormal = false );


// Keep the apex fixed. Fit side planes within the owning render area,
// clipping the center ray's depth caps if the original span crosses it. Optional
// source world brushes can also constrain the transverse side rays.
bool FitProjectorAreaSides( const procAreaView_t &areas, const bspSettings_t &limits, uint64_t &remainingWork,
							lightProjector_t &projector, bool &trimmed, const bspView_t *sourceBsp = NULL,
							const bspModel_t *sourceWorld = NULL, const worldTriangleTrace_t *triangles = NULL,
							int ignoredSurface = -1, bool preserveReceiverDepth = false );

struct lightSettings_t {
	bspSettings_t limits;
	int			  maximumLights = 65536;
	// Scene-only approximation of GtkRadiant q3map2's missing and duplicate target rules.
	bool q3map2TargetCompatibility = false;
};

int PointTrimSegments( const lightRaySettings_t &settings );
bool TrimPointLight( const bspView_t &bsp, const bspModel_t &world, const retainedLight_t &light,
					 const lightRaySettings_t &settings, const bspSettings_t &limits, uint64_t &remainingWork,
					 pointLightBounds_t &out, const worldTriangleTrace_t *triangles = NULL );

struct lightDiagnostic_t {
	lightError_t error		   = LIGHT_OK;
	int			 sourceEntity  = -1;
	int			 targetEntity  = -1;
	uint64_t	 references	   = 0;
	uint64_t	 requiredBytes = 0;
};

class retainedLightSet_t {
public:
	// sourceBytes includes the borrowed BSP/entity payload. No source is modified.
	bool Open( const entityView_t &source, uint64_t sourceBytes, const lightSettings_t &options = lightSettings_t( ) );
	bool IsValid( ) const;
	int Count( ) const;
	const retainedLight_t *Light( int index ) const;
	const lightDiagnostic_t &Diagnostic( ) const;

private:
	idList<retainedLight_t> lights;
	lightSettings_t			settings;
	lightDiagnostic_t		diagnostic;
	bool					valid = false;
	bool Fail( lightError_t error );
	bool Step( uint64_t references );
	bool Decode( const entityView_t &source, int entity, retainedLight_t &light );
};

// Bounds are in retained source order. Only static additive point lights participate.
bool GroupAuthoredLights( const retainedLightSet_t &lights, const idList<lightProjector_t> &projectors,
						  idList<pointLightBounds_t> &bounds, const bspSettings_t &limits, uint64_t &work );
} // namespace q3converter
#endif
