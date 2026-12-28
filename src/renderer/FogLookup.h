// Copyright (C) 2026 JKX
#pragma once

#include "RangedFog.h"

inline openq4::fogRamp_t R_FogRamp( const shaderStage_t &stage, const renderView_t &view, float depth ) {
	const float range = view.shaderParms[ openq4::FOG_RANGE_PARM ];
	if ( !range || !stage.texture.image || idStr::Icmp( stage.texture.image->GetName( ), "_rangedFog" ) ) {
		return { };
	}
	return openq4::FogRamp( depth, range, view.shaderParms[ openq4::FOG_END_PARM ] );
}
