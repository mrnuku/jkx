// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int PANEL_USE_DELAY	= 200;
constexpr int PANEL_START_DELAY = 150;
constexpr int PANEL_THINK_DELAY = 50;

constexpr bool PanelExit( bool academy, int time, int debounce, bool use, bool blocking, bool movement ) {
	return debounce < time && ( use || movement || ( !academy && blocking ) );
}

constexpr bool PanelShot( int time, int debounce, bool attack, bool altAttack ) {
	return ( attack || altAttack ) && debounce < time;
}

constexpr float PanelLimit( float angle, float range ) {
	if ( !range ) {
		return angle;
	}
	return angle > range ? range : angle < -range ? -range : angle;
}

constexpr int PanelShotRadius( bool academy ) {
	return academy ? 9 : 7;
}

constexpr float PanelFov( bool academy ) {
	return academy ? 90.0f : 50.0f;
}

} // namespace jkx
