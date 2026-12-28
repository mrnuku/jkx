// Copyright (C) 2026 JKX
#pragma once

#include "Q3Shader.h"

namespace q3converter {

// A two-sided vertex-colored sprite can use the native runner material.
// Do not collapse additional stages, texture transforms or different blends.
inline bool SimpleRunnerShader( const shaderView_t &source, const char *name, bool alpha, char *image, int capacity ) {
	const int			  index	 = source.FindShader( name );
	const shaderRecord_t *record = source.Shader( index );
	if ( !record || record->stageCount != 1 || record->directiveCount != 4 || source.FindShader( name, index ) >= 0 ) {
		return false;
	}
	const int				 stage = record->firstStage;
	const shaderDirective_t *cull  = source.Directive( source.FindDirective( index, -1, "cull" ) );
	const shaderDirective_t *map   = source.Directive( source.FindDirective( index, stage, "map" ) );
	const shaderDirective_t *blend = source.Directive( source.FindDirective( index, stage, "blendFunc" ) );
	const shaderDirective_t *color = source.Directive( source.FindDirective( index, stage, "rgbGen" ) );
	return cull && cull->tokenCount == 2 &&
		   ( source.Equal( cull->firstToken + 1, "disable" ) || source.Equal( cull->firstToken + 1, "twosided" ) ) &&
		   color && color->tokenCount == 2 && source.Equal( color->firstToken + 1, "vertex" ) && blend &&
		   blend->tokenCount == 3 && source.Equal( blend->firstToken + 1, alpha ? "GL_SRC_ALPHA" : "GL_ONE" ) &&
		   source.Equal( blend->firstToken + 2, alpha ? "GL_ONE_MINUS_SRC_ALPHA" : "GL_ONE" ) && map &&
		   map->tokenCount == 2 && source.CopyToken( map->firstToken + 1, image, capacity );
}

} // namespace q3converter
