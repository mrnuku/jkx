#include "src/game/jkx/sp/weapon/Trigger.h"

static_assert( !jkx::DrainBlocksTriggerSP( false, 100, 101, 101, true ) );
static_assert( jkx::DrainBlocksTriggerSP( true, 100, 101, 0, false ) );
static_assert( jkx::DrainBlocksTriggerSP( true, 100, 0, 101, true ) );
static_assert( !jkx::DrainBlocksTriggerSP( true, 100, 0, 101, false ) );
static_assert( !jkx::DrainBlocksTriggerSP( true, 100, 100, 100, true ) );

static_assert( !jkx::SuppressPunchJK3( false, false, true, true ) );
static_assert( !jkx::SuppressPunchJK3( true, false, false, true ) );
static_assert( !jkx::SuppressPunchJK3( false, true, true, false ) );
static_assert( jkx::SuppressPunchJK3( true, false, true, false ) );
static_assert( jkx::SuppressPunchJK3( false, true, false, true ) );
static_assert( !jkx::SuppressPunchJK3( true, true, true, true ) );
