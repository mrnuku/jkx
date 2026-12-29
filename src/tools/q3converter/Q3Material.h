// Copyright (C) 2026 JKX
// Native lit-material planning and declaration output from retained Raven records.
#ifndef __Q3_CONVERTER_MATERIAL_H__
#define __Q3_CONVERTER_MATERIAL_H__
#include "Q3Shader.h"
#include "Q3Surface.h"
class idFile;

namespace q3converter {
class assetSet_t;

enum materialError_t {
	MATERIAL_OK,
	MATERIAL_BAD_SOURCE,
	MATERIAL_UNSUPPORTED,
	MATERIAL_MEMORY_LIMIT,
	MATERIAL_WORK_LIMIT,
	MATERIAL_CANCELLED,
	MATERIAL_WRITE_ERROR,
	MATERIAL_OUTPUT_LIMIT
};

enum materialBlend_t {
	MATERIAL_OPAQUE,
	MATERIAL_FILTER,
	MATERIAL_ADD,
	MATERIAL_ALPHA,
	MATERIAL_ALPHA_ADD,
	MATERIAL_CUSTOM
};

enum materialBlendFactor_t {
	FACTOR_ZERO,
	FACTOR_ONE,
	FACTOR_SRC_COLOR,
	FACTOR_ONE_MINUS_SRC_COLOR,
	FACTOR_DST_COLOR,
	FACTOR_ONE_MINUS_DST_COLOR,
	FACTOR_SRC_ALPHA,
	FACTOR_ONE_MINUS_SRC_ALPHA,
	FACTOR_DST_ALPHA,
	FACTOR_ONE_MINUS_DST_ALPHA,
	FACTOR_SRC_ALPHA_SATURATE,
	FACTOR_COUNT
};

enum materialAlpha_t {
	MATERIAL_ALPHA_NONE,
	MATERIAL_ALPHA_GE128,
	MATERIAL_ALPHA_GE192,
	MATERIAL_ALPHA_GT0,
	MATERIAL_ALPHA_LT128
};

struct materialWave_t {
	enum kind_t {
		NONE,
		SIN,
		NOISE,
		SQUARE,
		TRIANGLE,
		SAW,
		INVERSE_SAW,
		RANDOM_STEP
	};

	kind_t kind		   = NONE;
	float  values[ 4 ] = { 0, 0, 0, 0 };
};

enum {
	MAX_MATERIAL_FRAMES		  = 32,
	MAX_MATERIAL_IMAGE_STAGES = 128
};

struct materialStage_t {
	enum modifierKind_t {
		UV_SCROLL,
		UV_TRANSLATE,
		UV_SCALE,
		UV_ROTATE,
		UV_TURB,
		UV_STRETCH
	};

	struct modifier_t {
		modifierKind_t kind		   = UV_SCROLL;
		materialWave_t::kind_t wave		   = materialWave_t::NONE;
		float		   values[ 4 ] = { 0, 0, 0, 0 };
	};

	modifier_t			  modifiers[ 4 ];
	int					  modifierCount			= 0;
	materialBlendFactor_t sourceFactor			= FACTOR_ONE;
	materialBlendFactor_t destinationFactor		= FACTOR_ZERO;
	float				  color[ 4 ]			= { 1, 1, 1, 1 };
	materialWave_t		  rgbWave;
	materialWave_t		  alphaWave;
	bool				  constantRgb			= false;
	bool				  constantAlpha			= false;
	bool				  detail				= false;
	bool				  environment			= false;
	bool				  sourceLightingDiffuse							= false;
	bool				  tintMask										= false;
	bool				  entityTint									= false;
	bool				  sourceAlphaSpecular							= false;
	bool				  surfaceSprites								= false;
	float				  portalFadeDistance							= 0;
	int				sourceStage			  = -1;
	char			image[ 512 ]		  = { 0 };
	char				  frameImages[ MAX_MATERIAL_FRAMES - 1 ][ 512 ] = { { 0 } };
	int					  frameCount									= 1;
	float				  frameRate										= 0;
	bool				  animated										= false;
	bool				  oneShot										= false;
	bool				  video											= false;
	const char *FrameImage( int frame ) const;

	materialBlend_t blend				  = MATERIAL_OPAQUE;
	materialAlpha_t alphaTest			  = MATERIAL_ALPHA_NONE;
	bool			clamp				  = false;
	bool			glow				  = false;
	bool			vertexColor			  = false;
	bool			sourceVertexLighting  = false;
	bool			inverseVertexColor	  = false;
	bool			depthEqual			  = false;
	bool			depthWrite			  = false;
	bool			ignoreAlphaTest		  = false;
	bool			diffuse				  = false;
	bool			inverseAlphaEmission  = false;
};

struct materialPlan_t {
	int						excludedSurfaceSpriteStages = 0;
	bool					sourcePortal				= false;
	float					portalFadeDistance			= 0;
	bool					sourceFog				  = false;
	float					fogColor[ 3 ]			  = { 0, 0, 0 };
	float					fogDepth				  = 0;
	bool					sourceSky				  = false;
	bool					sourceNoCompression		  = false;
	char					skyBox[ 512 ]				= { 0 };

	bool HasSkyCube( ) const {
		return sourceSky && !( skyBox[ 0 ] == '-' && skyBox[ 1 ] == '\0' );
	}
	float					sourceCloudHeight		  = 0;
	bool					sourceForcefield		  = false;
	bool					sourceForceSight			   = false;
	bool					sourceWater				  = false;
	bool					sourceLava					= false;
	bool					sourceSlime					   = false;
	char					sourceFlare[ 512 ]			= { 0 };
	bool					sourceNoVertexShadows	  = false;
	bool					sourceOpaqueSort			= false;
	bool					sourceDecalSort				   = false;
	bool					sourceSeeThroughSort	  = false;
	bool					sourceCrystalReflectionUv = false;
	bool					sourcePolygonOffset		  = false;
	char					mountedGlowImage[ 512 ]	  = { 0 };
	bool					sourceSprite			  = false;
	bool					terrainBlend				   = false;
	bool					sourceTube					   = false;
	bool					sourceWaveDeform		  = false;
	float					sourceWaveSpread		  = 0;
	float					sourceWave[ 4 ]			  = { 0, 0, 0, 0 };
	float					sourceTessellationSize	  = -1;
	bool					nativeSpecular			  = false;
	float					specularColor[ 3 ]		  = { 0.1f, 0.1f, 0.1f };
	char					nativeReflectionImage[ 512 ] = { 0 };
	float					reflectionScale[ 2 ]		   = { 1, 1 };
	float					reflectionScroll[ 2 ]		   = { };
	float					nativeReflectionGain		 = 0;
	float					reflectionInverseAlpha		   = -1;
	float					reflectionAlpha				   = -1;
	int						nativeReflectionStage		 = -1;
	bool					reflectionDoubleModulate	   = false;
	bool					reflectionModulatesDestination = false;
	bool					reflectionScreen			   = false;
	bool					nativeReflectionAlpha		 = false;
	int						replacedEnvironmentStages	 = 0;
	int						enabledDetailStages		  = 0;
	idList<materialStage_t> stages;
	nativeSurfaceProfile_t	surface;
	int						sourceMaterial			 = -1;
	bool					sourceMetalSteps		 = false;
	bool					sourceNoLightmap		 = false;
	bool					sourceOnlyVertexLighting = false;
	bool					sourceNonOpaque			 = false;
	bool					sourceDetail			 = false;
	bool					sourceNoDynamicLight	 = false;
	bool					implicitImage		   = false;
	bool					nativeBodyOverride		 = false;
	bool					valid				   = false;
	bool					translucent			   = false;
	bool					twoSided			   = false;
	bool					noShadows			   = false;
	bool					actorCutout				 = false;
	bool					noMarks				   = false;
	bool					nonSolid			   = false;
	bool					noPicMip			   = false;
	bool					noMipMaps			   = false;
	int						sourceShader		   = -1;
	int						excludedLightmapStages = 0;
	int						retainedLightingLines  = 0;
	int						editorOnlyLines		   = 0;
	int						approximations			 = 0;

	bool ForceOpaque( ) const {
		if ( translucent || !stages.Num( ) || stages[ 0 ].alphaTest != MATERIAL_ALPHA_NONE ) {
			return false;
		}
		const materialStage_t &base = stages[ 0 ];
		if ( base.depthWrite && !base.diffuse ) {
			return true;
		}
		// Raven can mask a panel over an opaque backing. Q4's alphaTest also changes
		// material coverage, so restore it after the stages without removing the mask.
		if ( base.blend == MATERIAL_OPAQUE && base.frameCount == 1 && !base.inverseAlphaEmission ) {
			for ( int i = 1; i < stages.Num( ); ++i ) {
				if ( stages[ i ].alphaTest != MATERIAL_ALPHA_NONE ) {
					return true;
				}
			}
		}
		return false;
	}
	void Clear( );
};

struct materialDiagnostic_t {
	materialError_t error		  = MATERIAL_OK;
	int				token		  = -1;
	int				line		  = 0;
	uint64_t		references	  = 0;
	uint64_t		requiredBytes = 0;
	uint64_t		bytesWritten  = 0;
};

struct materialSettings_t {
	const assetSet_t *modelAssets = NULL;
	// Generated tint passes stay with the clothing material even when
	// the unmodified editor image belongs to a retail media pack.
	const char	 *tintLayerSource = NULL;
	bool		  academyWater = false;
	bool		  academySky   = false;
	bspSettings_t limits;
	int			  maximumStages					= 64;
	uint64_t	  outputLimit					= 1024u * 1024u;
	bool		  boundWorldMirror				= false;
	// A validated portal plane may instead be bound to a target camera.
	bool		  remotePortal					= false;
	bool		  surfaceFlare					= false;
	bool		  actorImages					= false;
	bool		  actorFill						= false;
	bool		  entityModeFrames				= false;
	bool		  entityShaderClock				= false;
	bool		  assumeZeroEntityTextureOffset = false;
	// Caller has verified opaque alpha on the exported geometry using this material.
	bool brushBlendWeights	 = false;
	bool vertexAlphaIsOpaque = false;
	bool vertexColorIsWhite	 = false;
	const float *brushVertexLight	 = NULL;
	// First-person weapon receivers ignore local actor shadows without hiding world casters.
	bool noSelfShadow = false;
};

bool PlanMaterial( const shaderView_t &source, int shader, const materialSettings_t &settings, materialPlan_t &plan,
				   materialDiagnostic_t &diagnostic );
const char *SourceSkyFaceName( int index );
const char *NativeSkyFaceName( int index );
// No authored shader exists. The caller must still resolve/read the retail image.
bool PlanImplicitMaterial( const char *image, const materialSettings_t &settings, materialPlan_t &plan,
						   materialDiagnostic_t &diagnostic );
// Flattened native image names follow stage order, then each stage frame. Built-ins
// use native _white; source lightmaps are never reused as runtime illumination.
int MaterialImageCount( const materialPlan_t &plan );
constexpr int MOUNTED_GLOW_FRAMES = 16;

struct mountedGlowFrame_t {
	const unsigned char *rgba;
	int					 width;
	int					 height;
	int					 phase;
};

bool WriteInverseAlphaEmission( idFile &file, const unsigned char *rgba, size_t length, int width, int height,
								const materialSettings_t &settings, materialDiagnostic_t &diagnostic,
								const mountedGlowFrame_t *glow = NULL );
bool IsPortalShader( const shaderView_t &source, int shader );
bool WriteMaterial( const shaderView_t &source, const materialPlan_t &plan, const char *nativeName,
					const char *const *resolvedImages, int resolvedCount, idFile &file,
					const materialSettings_t &settings, materialDiagnostic_t &diagnostic );
} // namespace q3converter
#endif
