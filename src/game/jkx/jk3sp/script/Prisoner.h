// Copyright (C) 2026 JKX
#pragma once

class idDict;

namespace jkx {

constexpr const char prisonerCurrentJK3[] = "ui_prisonerobj_currtotal";
constexpr const char prisonerMaximumJK3[] = "ui_prisonerobj_maxtotal";

constexpr int PrisonerTotalJK3( float value ) {
	return value >= 2147483648.0f ? 2147483647 : value <= -2147483648.0f ? ( -2147483647 - 1 ) : int( value );
}

void MirrorPrisonerTotalsJK3( const idDict *args );

}
