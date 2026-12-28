// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/script/ActorPolicy.h"
#include "src/renderer/SurfaceVisibility.h"

struct scriptedView_t {
	bool isSubview;
	bool isXraySubview;
	bool isMirror;

	struct {
		int	 viewID;
		bool remotePortal;
	} renderView;
};

static_assert( R_SuppressSurfaceInView( RE_SUPPRESS_NON_PORTAL, scriptedView_t{ false, false, false, { 0, false } } ) );
static_assert( R_SuppressSurfaceInView( RE_SUPPRESS_NON_PORTAL, scriptedView_t{ false, false, false, { 1, false } } ) );
static_assert( !R_SuppressSurfaceInView( RE_SUPPRESS_NON_PORTAL, scriptedView_t{ true, false, true, { 0, false } } ) );
static_assert( !R_SuppressSurfaceInView( RE_SUPPRESS_NON_PORTAL, scriptedView_t{ true, false, false, { 0, true } } ) );
static_assert( R_SuppressSurfaceInView( RE_SUPPRESS_NON_PORTAL, scriptedView_t{ true, false, false, { 0, false } } ) );
static_assert( R_SuppressSurfaceInView( RE_SUPPRESS_NON_PORTAL, scriptedView_t{ true, true, true, { 0, false } } ) );
static_assert( !R_SuppressSurfaceInView( 0, scriptedView_t{ false, false, false, { 0, false } } ) );
static_assert( !R_SuppressSurfaceInView( 1, scriptedView_t{ false, false, false, { 0, false } } ) );
static_assert( R_SuppressSurfaceInView( 1, scriptedView_t{ false, false, false, { 1, false } } ) );

// A plain invincibility toggle clears FL_GODMODE independently of the visual.
static_assert( !jkx::ScriptDamageGuardSP( false, false, true ) );
static_assert( jkx::ScriptDamageGuardSP( true, false, true ) );
static_assert( jkx::ScriptDamageGuardSP( false, true, false ) );
static_assert( jkx::ScriptDamageGuardSP( true, true, false ) );
static_assert( !jkx::ScriptDamageGuardSP( false, true, true, true ) );
static_assert( !jkx::ScriptDamageGuardSP( true, true, true, true ) );
static_assert( !jkx::ScriptDamageGuardSP( true, false, true, true ) );
static_assert( !jkx::ScriptBypassNPCSP( true, true, false ) );
static_assert( !jkx::ScriptBypassNPCSP( true, false, true ) );
static_assert( jkx::ScriptBypassNPCSP( true, false, false ) );
static_assert( !jkx::ScriptBypassNPCSP( false, false, false ) );
static_assert( jkx::ScriptThresholdSP( true, false, false, false ) );
static_assert( !jkx::ScriptThresholdSP( true, false, true, false ) );
static_assert( !jkx::ScriptThresholdSP( true, true, false, false ) );
static_assert( jkx::ScriptThresholdSP( true, false, true, true ) );
static_assert( jkx::ScriptThresholdSP( false, false, true, true ) );
static_assert( !jkx::ScriptThresholdSP( false, false, false, false ) );
static_assert( !jkx::ScriptDeathCallbackSP( true, true ) );
static_assert( jkx::ScriptDeathCallbackSP( true, false ) );
static_assert( jkx::ScriptDeathCallbackSP( false, true ) );
static_assert( jkx::ScriptDeathCallbackSP( false, false ) );
static_assert( jkx::InvincibilityActiveSP( true, 100, 0, 0 ) );
static_assert( jkx::InvincibilityActiveSP( false, 100, 101, 0 ) );
static_assert( jkx::InvincibilityActiveSP( false, 100, 0, 101 ) );
static_assert( !jkx::InvincibilityActiveSP( false, 100, 100, 100 ) );
