// Native compiler-input export. Source brush planes remain in world coordinates.
#ifndef __Q3_CONVERTER_MAP_H__
#define __Q3_CONVERTER_MAP_H__
#include "Q3Geometry.h"
#include "Q3Entities.h"
class idFile;

namespace q3converter {

class worldTriangleTrace_t;
class retainedLightSet_t;
class procAreaView_t;
struct ambientLight_t;
struct sunLight_t;
struct mapSurfaceLight_t;
struct lightRaySettings_t;
enum mapError_t {
	MAP_OK,
	MAP_BAD_INPUT,
	MAP_GEOMETRY_ERROR,
	MAP_WRITE_ERROR,
	MAP_OUTPUT_LIMIT,
	MAP_STRUCTURAL_ERROR,
	MAP_LIGHT_ROLE_CONFLICT
};

struct mapFog_t {
	int	  sourceFog;
	float origin[ 3 ];
	float radius[ 3 ];
	float rotation[ 9 ];
	float color[ 3 ];
	float depth;
};

struct mapScriptRunner_t {
	int	  sourceEntity;
	float origin[ 3 ];
	char  targetName[ 128 ];
	char  scriptTargetName[ 128 ];
	char  relayTarget[ 128 ];
	int	  count;
	float delay;
	float wait;
	bool  inactive;
	bool  runOnActivator;
	int usableModel;
	bool scriptedMover;
};

struct mapSettings_t {
	bool inlineWorld = false;
	// Optional source metadata for typed collision-helper declarations. When set,
	// WriteCollisionMap requires the same BSP instance used by this declaration set.
	const bspView_t	   *surfaceSource	= NULL;
	const char		   *sourceBspSha256 = NULL;
	geometrySettings_t geometry;
	uint64_t		   outputLimit	  = 512u * 1024u * 1024u;
	const char		  *materialPrefix = "textures/q3convert/collision";
	const char		  *renderModel	  = NULL;
	const entityView_t *entities	   = NULL;
	// Borrowed native poses, in strictly increasing source-entity order.
	const struct mapStart_t *starts		= NULL;
	int						 startCount = 0;
	const mapFog_t			*fogs		= NULL;
	int						 fogCount	= 0;
	bool					 structuralCells = false;
	const retainedLightSet_t *retainedLights  = NULL;
	const ambientLight_t	 *ambient		  = NULL;
	const sunLight_t		 *suns			  = NULL;
	int						  sunCount		  = 0;
	const lightRaySettings_t *pointTrim		  = NULL;
	const procAreaView_t	 *projectorAreas	 = NULL;
	const worldTriangleTrace_t *worldTriangles	   = NULL;
	const lightRaySettings_t *spotTrim		  = NULL;
	const mapSurfaceLight_t	 *surfaceLights		= NULL;
	int						  surfaceLightCount = 0;
	const char				 *surfaceLightPrefix = NULL;
	bool					  bakeOnlyPoints	 = false;
	bool					  groupPoints		 = false;
	const mapScriptRunner_t	 *scriptRunners		 = NULL;
	int						  scriptRunnerCount	 = 0;
	bool					  jk2Campaign		 = false;
};

struct mapStart_t {
	int	  sourceEntity;
	float origin[ 3 ];
	float rotation[ 9 ];
};

struct mapReport_t {
	mapError_t			 error = MAP_OK;
	geometryDiagnostic_t geometry;
	uint64_t			 bytesWritten		 = 0;
	uint64_t			 references			 = 0;
	uint64_t			 peakMemoryBytes	 = 0;
	int					 brushes			 = 0;
	int					 opaqueBrushes		 = 0;
	int					 nonOpaqueBrushes	 = 0;
	int					 filteredBrushes	 = 0;
	int					 sourceAreaPortals	 = 0;
	int					 nonCollisionBrushes = 0;
	int					 playerStarts		 = 0;
	int					 sourceEntities		 = 0;
	int					 structuralBrushes	 = 0;
	int surfaceLightsRefreshed = 0;
	int					 retainedLights		 = 0;
	int					 trimmedPointLights	 = 0;
	uint64_t			 pointRays			 = 0;
	int					 failedLightEntity	 = -1;
	int					 bakeOnlyPointLights   = 0;
	int					 areaTrimmedSpotlights = 0;
	int					 trimmedSpotlights	 = 0;
	int					 tiltedSpotlights	 = 0;
	uint64_t			 spotlightRays		 = 0;
	int					 groupedAuthoredLights = 0;
};

// Writes a world collision map and optional zero-origin static render model.
// Activates supplied player-start markers, not source campaign logic or portals.
// The caller owns transactions and must discard partial output on failure.
bool WriteRetainedMapLights( const bspView_t &bsp, idFile &file, const mapSettings_t &settings, mapReport_t &report );
bool WriteSurfaceMapLights( idFile &file, const mapSettings_t &settings, mapReport_t &report );
bool WriteSurfaceLightMaterials( idFile &file, const mapSettings_t &settings, mapReport_t &report );

struct bespinLightLayout_t;
bool ValidateBespinBakeMap( const char *source, int size, const mapSettings_t &settings, mapReport_t &report );
bool WriteBespinDirectLights( idFile &entities, idFile &material, const bespinLightLayout_t &layout, const char *prefix,
							  const mapSettings_t &settings, mapReport_t &report );

bool WriteCollisionMap( const bspView_t &bsp, int modelIndex, idFile &file, const mapSettings_t &settings,
						mapReport_t &report );
bool SpliceRetainedMapLights( const char *original, int originalSize, const char *replacement, int replacementSize,
							  idFile &output, const mapSettings_t &settings, mapReport_t &report );
bool SpliceSurfaceMapLights( const char *original, int originalSize, const char *replacement, int replacementSize,
							 idFile &output, const mapSettings_t						 &settings,
							 bool ( *validateRampMaterial )( const char * ), mapReport_t &report );

bool WriteCollisionMaterials( idFile &file, const mapSettings_t &settings, mapReport_t &report );
bool WriteEntityProvenance( idFile &file, const mapSettings_t &settings, mapReport_t &report );
} // namespace q3converter
#endif
