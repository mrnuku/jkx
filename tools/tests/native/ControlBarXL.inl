// Copyright (C) 2026 JKX
#include "src/game/jkx/hud/ControlBinding.h"
#include "src/game/jkx/jk3/hud/MenuTransition.h"

namespace {
constexpr bool ControlBarXL( ) {
	for ( int button = 0; button < 5; ++button ) {
		const int focus = jkx::ControlToolbarFocusSP( button );
		if ( jkx::ControlToolbarButtonSP( focus ) != button || jkx::ControlTab( focus ) >= 0 ) {
			return false;
		}
	}
	jkx::menuTransition_t fade;
	return jkx::ControlToolbarButtonSP( jkx::FirstControlTab ) == -1 && jkx::ControlToolbarButtonSP( -3 ) == -1 &&
		   fade.Paint( 1, 1, 1, 10, .1f ) == .1f && fade.Paint( 2, 1, 1, 10, .1f ) == .1f &&
		   fade.Paint( 300, 1, 1, 10, .1f ) == .2f;
}

static_assert( ControlBarXL( ) );
}
