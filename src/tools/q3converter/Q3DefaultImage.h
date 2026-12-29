// Copyright (C) 2026 JKX
// Raven BSP renderer behavior for an unresolved shader.
#pragma once
#include "Q3Assets.h"
#include "Q3Material.h"
#include "RavenFlags.h"

namespace q3converter {

// ParseStage rejects a missing map before R_GetPortalOrientations runs.
// Check the first authored image against all active archives, including overrides.
// A malformed path or an unreadable present member must still fail conversion.
inline bool MissingPortalImage( const assetSet_t &assets, const shaderView_t &source, int shader,
								char ( &image )[ 512 ] ) {
	const shaderRecord_t *record = source.Shader( shader );
	if ( !assets.Count( ) || !record || !record->stageCount || !IsPortalShader( source, shader ) ) {
		return false;
	}
	const shaderStage_t *stage = source.Stage( record->firstStage );
	if ( !stage || !stage->directiveCount ) {
		return false;
	}
	const shaderDirective_t *map = source.Directive( stage->firstDirective );
	char					 path[ 512 ];
	if ( !map || map->tokenCount < 2 ||
		 ( !source.Equal( map->firstToken, "map" ) && !source.Equal( map->firstToken, "clampmap" ) ) ||
		 !source.CopyToken( map->firstToken + 1, path, sizeof( path ) ) || !archiveView_t::Normalize( path, image ) ||
		 strlen( image ) <= 9 || memcmp( image, "textures/", 9 ) || strchr( image, '.' ) ||
		 strlen( image ) + 4 >= sizeof( image ) ) {
		return false;
	}
	assetReference_t member;
	return !assets.Image( image, member );
}

inline void ApplyRendererDefault( materialPlan_t &plan ) {
	// CreateInternalShaders uses GLS_DEFAULT and no lightmap.
	plan.stages[ 0 ].diffuse	= false;
	plan.stages[ 0 ].depthWrite = true;
	plan.nativeSpecular			= false;
}

// ShaderForShaderNum maps a failed R_FindShader lookup to tr.defaultShader.
// Only admit extensionless BSP texture names after both the shader library
// and the effective image inventory miss. A failed read is never a miss.
inline bool PlanAcademyDefaultImage( bool academy, const bspShader_t *compiled, const char *implicitImage,
									 bool foundImage, materialPlan_t &plan ) {
	if ( !academy || !compiled || ( compiled->surfaceFlags & raven::SURF_SKY ) || !implicitImage || foundImage ||
		 !plan.valid || !plan.implicitImage || plan.nativeBodyOverride || plan.stages.Num( ) != 1 ||
		 strcmp( compiled->name, implicitImage ) || memcmp( plan.stages[ 0 ].image, "textures/", 9 ) ||
		 strchr( plan.stages[ 0 ].image, '.' ) ) {
		return false;
	}
	ApplyRendererDefault( plan );
	return true;
}

constexpr int ACADEMY_DEFAULT_EDGE = 16;
using academyDefaultPixels_t	   = unsigned char[ ACADEMY_DEFAULT_EDGE * ACADEMY_DEFAULT_EDGE * 4 ];

inline void AcademyDefaultPixels( academyDefaultPixels_t &rgba ) {
	// Raven's R_CreateDefaultImage is independent of the developer setting.
	for ( int y = 0; y < ACADEMY_DEFAULT_EDGE; ++y ) {
		for ( int x = 0; x < ACADEMY_DEFAULT_EDGE; ++x ) {
			const bool border = !x || !y || x == ACADEMY_DEFAULT_EDGE - 1 || y == ACADEMY_DEFAULT_EDGE - 1;
			memset( rgba + ( y * ACADEMY_DEFAULT_EDGE + x ) * 4, border ? 255 : 32, 4 );
		}
	}
}

} // namespace q3converter
