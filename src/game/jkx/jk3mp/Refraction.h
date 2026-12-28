// Copyright (C) 2026 JKX
#pragma once
#include "RepeaterOrb.h"

namespace jkx {

// RB_RenderDrawSurfList copies this exact square from the bottom-up
// framebuffer. Select it directly on Q4's existing _currentRender copy.
inline bool RefractionCropJK3MP( renderEntity_t &shell, const renderView_t &view, int radius ) {
	if ( radius <= 0 ) {
		return false;
	}
	const idVec3 offset = shell.origin - view.vieworg;
	const float	 depth	= offset * view.viewaxis[ 0 ];
	const int	 width	= renderSystem->GetScreenWidth( );
	const int	 height = renderSystem->GetScreenHeight( );
	if ( depth < 0.01f || width < radius || height < radius || view.fov_x <= 0 || view.fov_y <= 0 ) {
		return false;
	}
	const int	x		   = width / 2;
	const int	y		   = height / 2;
	const float screenX	   = x + ( offset * view.viewaxis[ 1 ] ) * ( x / depth * ( 90.0f / view.fov_x ) );
	const float screenY	   = y - ( offset * view.viewaxis[ 2 ] ) * ( y / depth * ( 90.0f / view.fov_y ) );
	shell.shaderParms[ 4 ] = float( jkx::RepeaterCornerJK3MP( width, radius, screenX ) ) / width;
	shell.shaderParms[ 5 ] = float( jkx::RepeaterCornerJK3MP( height, radius, screenY ) ) / height;
	shell.shaderParms[ 6 ] = float( radius ) / width;
	shell.shaderParms[ 7 ] = float( radius ) / height;
	return true;
}

} // namespace jkx
