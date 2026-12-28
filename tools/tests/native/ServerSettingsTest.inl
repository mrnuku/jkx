// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ServerSettings.h"

constexpr bool ServerSettingNoticesMP( ) {
	// Registration seeds the current revision. Two edits back to the
	// original value still produce exactly one notice on the next frame.
	jkx::settingChangesMP_t changes = { 7 };
	if ( changes.Sample( 7, false, false ) || !changes.Sample( 9, false, false ) ||
		 changes.Sample( 9, false, false ) ) {
		return false;
	}
	// Pending map settings have a changed request but the same effective
	// value. Publishing the request changes that value without a new edit.
	if ( changes.Sample( 10, true, false ) || !changes.Sample( 10, true, true ) || changes.Sample( 10, true, false ) ) {
		return false;
	}
	changes.count = ~0u;
	return changes.Sample( 0, false, false ) && !changes.Sample( 0, false, false );
}

static_assert( ServerSettingNoticesMP( ) );

static_assert( jkx::TransientRuleMP( jkx::transientRuleMP_t::INACTIVITY, true ) );
static_assert( jkx::TransientRuleMP( jkx::transientRuleMP_t::INACTIVITY, false ) );
static_assert( jkx::TransientRuleMP( jkx::transientRuleMP_t::DISMEMBER, true ) );
static_assert( !jkx::TransientRuleMP( jkx::transientRuleMP_t::DISMEMBER, false ) );
static_assert( jkx::TransientRuleMP( jkx::transientRuleMP_t::FRIENDLY_OBJECTIVES, true ) );
static_assert( !jkx::TransientRuleMP( jkx::transientRuleMP_t::FRIENDLY_OBJECTIVES, false ) );
static_assert( jkx::RestoreArenaPreferenceMP( false, true, true ) );
static_assert( !jkx::RestoreArenaPreferenceMP( true, true, true ) );
static_assert( !jkx::RestoreArenaPreferenceMP( false, false, false ) );
static_assert( !jkx::RestoreArenaPreferenceMP( false, true, false ) );
static_assert( jkx::ResumeArenaSettingMP( true, 7, 7 ) );
static_assert( !jkx::ResumeArenaSettingMP( false, 7, 7 ) );
static_assert( !jkx::ResumeArenaSettingMP( true, 7, 8 ) );
