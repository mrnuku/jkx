// Copyright (C) 2026 JKX
#ifndef __Q3_CONVERTER_LIGHT_LAYOUT_H__
#define __Q3_CONVERTER_LIGHT_LAYOUT_H__

#include "Q3Lights.h"

namespace q3converter {
struct bespinLayoutLight_t {
	float origin[ 3 ];
	float emitter[ 3 ];
	float radius[ 3 ];
	float color[ 3 ];
	int	  firstSource;
	int	  sourceCount;
	bool  shadows;
	bool  direct;
	bool  key;
};

struct bespinLightLayout_t {
	idList<bespinLayoutLight_t> lights;
	idList<int>					sources;
};

enum bespinLayoutError_t {
	BESPIN_LAYOUT_OK,
	BESPIN_LAYOUT_SYNTAX,
	BESPIN_LAYOUT_IDENTITY,
	BESPIN_LAYOUT_SOURCE,
	BESPIN_LAYOUT_UNSUPPORTED_RECIPE,
	BESPIN_LAYOUT_LIMIT,
	BESPIN_LAYOUT_CANCELLED
};

struct bespinLightRecipe_t {
	float groupDistance = 0;
	int	  maxDirect		= 370;
	float coverage		= 1;
	float shadowless	= 0;
};

struct bespinLayoutDiagnostic_t {
	bespinLayoutError_t error = BESPIN_LAYOUT_OK;
	int					line  = 1;
};

bool ReadBespinLightLayout( const char *text, int length, const char *expectedSha256,
							const retainedLightSet_t &retained, const bspSettings_t &limits,
							bespinLightLayout_t &layout, bespinLayoutDiagnostic_t &diagnostic );
bool ReadBespinLightRecipe( const char *text, int length, const char *expectedSha256,
							const retainedLightSet_t &retained, const bspSettings_t &limits,
							bespinLightRecipe_t &recipe, bespinLayoutDiagnostic_t &diagnostic );
}

#endif
