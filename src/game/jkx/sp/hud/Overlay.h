// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// A carried map issues ClientConnect again with firstTime false.
// Full restores never reach the native SpawnPlayer call.
constexpr bool CampaignConnectSP( bool campaign, bool local, bool carried ) {
	return campaign && local && !carried;
}

// Academy keeps the saber flare over cinematic captions. Neither title
// draws the normal combat pass on a remote camera or after death.
constexpr bool CampaignClashSP( bool academy, bool cinematic, bool remote, bool alive ) {
	return cinematic ? academy : !remote && alive;
}
}
