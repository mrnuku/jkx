// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int JediJumpSegmentMask( int solidMask, int botClip, float previousHeight, float nextHeight ) {
	return nextHeight < previousHeight ? solidMask & ~botClip : solidMask | botClip;
}

constexpr bool JediJumpFloorProbe( float startHeight, float endHeight, float &bottom ) {
	if ( startHeight - endHeight > 400.0f ) {
		return false;
	}
	bottom = ( endHeight < startHeight ? endHeight : startHeight ) - 128.0f;
	return true;
}

constexpr bool JediJumpSupported( bool startSolid, float fraction, bool glass ) {
	return ( startSolid || fraction < 1.0f ) && !glass;
}

} // namespace jkx
