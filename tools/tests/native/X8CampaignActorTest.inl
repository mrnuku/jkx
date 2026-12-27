#include "src/game/jkx/sp/script/ActorPolicy.h"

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
static_assert( jkx::InvincibilityActiveSP( true, 100, 0, 0 ) );
static_assert( jkx::InvincibilityActiveSP( false, 100, 101, 0 ) );
static_assert( jkx::InvincibilityActiveSP( false, 100, 0, 101 ) );
static_assert( !jkx::InvincibilityActiveSP( false, 100, 100, 100 ) );
