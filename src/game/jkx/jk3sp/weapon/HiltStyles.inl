// Copyright (C) 2026 JKX
#pragma once
#include "SaberStyle.h"
#include "../../jk3/weapon/SaberEquipment.h"

namespace jkx {
inline saberStylesSP_t HiltStylesSP( const idDict *primary, const idDict *secondary, int blades, bool offhand ) {
	return SaberStylesSP( blades, secondary != NULL, offhand,
						  primary ? HiltStyleJK3( primary->GetString( "singleBladeStyle" ) ) : 0,
						  HiltStylesLearnedJK3( primary ), HiltStylesLearnedJK3( secondary ),
						  HiltStylesForbiddenJK3( primary ), HiltStylesForbiddenJK3( secondary ) );
}
} // namespace jkx
