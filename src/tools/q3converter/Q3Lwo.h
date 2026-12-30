// Copyright (C) 2026 JKX
// Native LWO2 serialization, using the engine's existing model format.
#ifndef __Q3_CONVERTER_LWO_H__
#define __Q3_CONVERTER_LWO_H__
#include "Q3Geometry.h"
class idFile;

namespace q3converter {
enum lwoError_t {
	LWO_OK,
	LWO_BAD_MODEL,
	LWO_BAD_MATERIAL,
	LWO_GEOMETRY_ERROR,
	LWO_MEMORY_LIMIT,
	LWO_FORMAT_LIMIT,
	LWO_WRITE_ERROR,
	LWO_BAD_SPRITE
};

enum siblingUV_t : unsigned char {
	SIBLING_UV_UNSUPPORTED,
	SIBLING_UV_EXACT,
	SIBLING_UV_REPEAT
};

// Source triangle selection for draws that also have editable brush sides.
// Offsets are per draw, since different BSP draws can share index ranges.
struct lwoFacetSelection_t {
	idList<int>	 offsets;
	idList<bool> include;
};

struct lwoSettings_t {
	const lwoFacetSelection_t *facets			= NULL;
	int				   requiredShader	= -1;
	bool			   triangleSoupOnly = false;
	geometrySettings_t geometry;
	uint64_t		   outputLimit	  = 512u * 1024u * 1024u;
	const char		  *materialPrefix = "";
	// Optional complete source-shader-index table. Used entries must name native
	// materials; NULL unused entries are allowed. No implicit fallback in this mode.
	const char *const *materialNames	 = NULL;
	int				   materialNameCount = 0;
	const bool		  *spriteMaterials	 = NULL;
	const char		  *requiredShaderNamePart = NULL;
	const idList<bool>			*nativeSurfaces			= NULL;
	const idList<unsigned char> *siblingOwners			= NULL;
	const siblingUV_t			*siblingMaterials		= NULL;
	bool			   omitFogBoundaries = false;
};

struct lwoReport_t {
	lwoError_t			 error = LWO_OK;
	geometryDiagnostic_t geometry;
	uint64_t			 bytesWritten		= 0;
	uint64_t			 vertices			= 0;
	uint64_t			 triangles			= 0;
	uint64_t			 references			= 0;
	uint64_t			 peakMemoryBytes	= 0;
	int					 materials			= 0;
	int					 flares				= 0;
	int					 nonDrawingSurfaces = 0;
};

// Writes one complete BSP model. Uses one derived surface at a time. The caller
// owns the destination transaction and must discard a failed/partial stream.
bool WriteLwoModel( const bspView_t &bsp, int modelIndex, idFile &file, const lwoSettings_t &settings,
					lwoReport_t &report );
// Serializes validated static geometry with the same material and vertex rules
// as the BSP writer. Optional materialNames is indexed by mesh, not BSP shader.
bool WriteLwoStaticMeshes( const idList<surfaceMesh_t> &meshes, idFile &file, const lwoSettings_t &settings,
						   lwoReport_t &report );
} // namespace q3converter
#endif
