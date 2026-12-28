// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/AlertSenses.h"

namespace {
constexpr bool DeathHearingN1( ) {
	using V = jkx::gameVariant_t;
	using jkx::DeathSoundRange;
	return DeathSoundRange( V::JK2SP, false, false, false, false, false ) == 512 &&
		   DeathSoundRange( V::JK2SP, false, true, true, false, false ) == 88 &&
		   DeathSoundRange( V::JK2SP, false, false, true, false, true ) == 0 &&
		   DeathSoundRange( V::JK2SP, false, false, false, true, true ) == 1024 &&
		   DeathSoundRange( V::JK3SP, false, false, false, true, true ) == 32 &&
		   DeathSoundRange( V::JK3SP, true, false, true, false, false ) == 32 &&
		   DeathSoundRange( V::JK3MP, true, true, true, true, true ) == 512;
}

static_assert( DeathHearingN1( ) );
static_assert( jkx::TeamAlertNeedsSight( 0, 0 ) );
static_assert( !jkx::TeamAlertNeedsSight( 88 * 88, 88 ) && jkx::TeamAlertNeedsSight( 88 * 88 + 1, 88 ) );
static_assert( !jkx::TeamAlertNeedsPVS( 128 * 128 ) && jkx::TeamAlertNeedsPVS( 128 * 128 + 1 ) );
static_assert( !jkx::AlertRenewalDue( 200, jkx::alertClearTime ) && jkx::AlertRenewalDue( 201, jkx::alertClearTime ) );
}
