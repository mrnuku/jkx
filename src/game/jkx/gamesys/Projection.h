// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// OpenJK codemp CG_WorldCoordToScreenCoordFloat uses the camera frustum rather
// than Raven's 96/102 FOV estimates. Leave partially visible indicators to the
// renderer and keep distant Academy fighter hits beyond the campaign cutoff.
// Match the projected reticle of Raven's JK2 CG_DrawCrosshair / CG_ScanForCrosshairEntity.
// Source reference 85f58467344d3ccbc6e2501a9af573ff4488a898, code/cgame/cg_draw.cpp.
inline bool WorldCoordToScreenCoordFloat( const renderView_t &view, const idVec3 &worldCoord, idVec2 &screen,
										  bool academyArena ) {
	const idVec3 trans	 = worldCoord - view.vieworg;
	const float	 forward = trans * view.viewaxis[ 0 ];
	if ( !( ( academyArena ? forward > 0.001f : forward > 0.01f && forward <= 65536.0f ) && view.fov_x > 0.0f &&
			view.fov_x < 179.0f && view.fov_y > 0.0f && view.fov_y < 179.0f ) ) {
		return false;
	}
	const float x = -( trans * view.viewaxis[ 1 ] ) / ( forward * idMath::Tan( DEG2RAD( view.fov_x ) * 0.5f ) );
	const float y = -( trans * view.viewaxis[ 2 ] ) / ( forward * idMath::Tan( DEG2RAD( view.fov_y ) * 0.5f ) );
	if ( !academyArena && !( x >= -1.0f && x <= 1.0f && y >= -1.0f && y <= 1.0f ) ) {
		return false;
	}
	screen.Set( ( 1.0f + x ) * ( SCREEN_WIDTH * 0.5f ), ( 1.0f + y ) * ( SCREEN_HEIGHT * 0.5f ) );
	return true;
}
}
