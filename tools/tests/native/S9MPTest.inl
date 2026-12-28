// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/SaberFeedback.h"
#include "src/game/jkx/mp/PrivateDuel.h"

namespace {
constexpr bool SaberContactName( const char *name, const char *expected ) {
	while ( *name && *name == *expected ) {
		++name;
		++expected;
	}
	return *name == *expected;
}

static_assert( SaberContactName( jkx::SaberContactEffectMP( false, -1 ), "effects/jk2/saber/saber_block" ) );
static_assert( SaberContactName( jkx::SaberContactEffectMP( true, -1 ), "effects/jk3/saber/saber_block" ) );
static_assert( SaberContactName( jkx::SaberContactEffectMP( false, 0 ), "effects/jk2/saber/spark" ) );
static_assert( SaberContactName( jkx::SaberContactEffectMP( false, 1 ), "effects/jk2/saber/blood_sparks" ) );
static_assert( SaberContactName( jkx::SaberContactEffectMP( true, 0 ), "effects/jk3/saber/saber_cut" ) );
static_assert( SaberContactName( jkx::SaberContactEffectMP( true, 1 ), "effects/jk3/saber/blood_sparks_mp" ) );
static_assert( SaberContactName( jkx::SaberContactEffectMP( true, 2 ), "effects/jk3/saber/blood_sparks_50_mp" ) );
static_assert( SaberContactName( jkx::SaberContactEffectMP( true, 3 ), "effects/jk3/saber/blood_sparks_25_mp" ) );
static_assert( jkx::SaberHitTierMP( true, true, false, false, 4 ) == 3 );
static_assert( jkx::SaberHitTierMP( true, true, false, false, 5 ) == 2 );
static_assert( jkx::SaberHitTierMP( true, true, false, false, 19 ) == 2 );
static_assert( jkx::SaberHitTierMP( true, true, false, false, 20 ) == 1 );
static_assert( jkx::SaberHitTierMP( false, true, false, false, 4 ) == 1 );
static_assert( jkx::SaberHitTierMP( true, false, true, true, 5 ) == 0 );
static_assert( jkx::SaberHitTierMP( true, false, true, false, 5 ) == 1 );
static_assert( jkx::SaberHitTierMP( false, false, true, true, 5 ) == 1 );
static_assert( jkx::SaberContactSamplesMP( false, -1 ) == 9 );
static_assert( jkx::SaberContactSamplesMP( true, -1 ) == 9 );
static_assert( jkx::SaberContactSamplesMP( false, 0 ) == 1 );
static_assert( jkx::SaberContactSamplesMP( false, 1 ) == 1 );
static_assert( jkx::SaberContactSamplesMP( true, 0 ) == 0 );
static_assert( jkx::SaberContactSamplesMP( true, 1 ) == 3 );
static_assert( jkx::SaberContactSamplesMP( true, 16 ) == 3 );
static_assert( jkx::SaberHitBurstsMP( true, 16 ) == 6 );
static_assert( jkx::SaberHitBurstsMP( true, 1 ) == 3 );
static_assert( jkx::SaberHitBurstsMP( true, 2 ) == 1 );
static_assert( jkx::SaberHitBurstsMP( false, 1 ) == 1 );
static_assert( jkx::SaberHitFlareMP( true, 0, 2, false ) );
static_assert( !jkx::SaberHitFlareMP( true, 0, 1, false ) );
static_assert( !jkx::SaberHitFlareMP( true, 0, 2, true ) );
static_assert( !jkx::SaberHitFlareMP( false, 0, 2, false ) );
static_assert( jkx::SaberCompensateMP( 400, 18, 18 ) );
static_assert( !jkx::SaberCompensateMP( 0, 18, 18 ) );
static_assert( !jkx::SaberCompensateMP( 401, 18, 18 ) );
static_assert( !jkx::SaberCompensateMP( 100, 18, 19 ) );
static_assert( !jkx::SaberCompensateMP( 100, 0, 0 ) );
static_assert( jkx::SaberFeedbackCurrentMP( 3, 3, 0 ) );
static_assert( jkx::SameSaberEventMP( 3, 0, 100, 3, 0, 100 ) );
static_assert( !jkx::SameSaberEventMP( 3, 0, 100, 3, 0, 101 ) );
static_assert( !jkx::SameSaberEventMP( 3, 0, 100, 3, 1, 100 ) );
static_assert( jkx::SameSaberEventMP( 3, 1, 100, 3, 1, 102 ) );
static_assert( !jkx::SameSaberEventMP( 3, 1, 100, 3, 2, 100 ) );
static_assert( !jkx::SameSaberEventMP( 3, 1, 100, 4, 1, 100 ) );
static_assert( !jkx::SaberFeedbackCurrentMP( 2, 3, 50 ) );
static_assert( !jkx::SaberFeedbackCurrentMP( 4, 3, 50 ) );
static_assert( !jkx::SaberFeedbackCurrentMP( 3, 3, 401 ) );
static_assert( !jkx::DuelDeathReadyMP( true, 9, 9 ) );
static_assert( jkx::DuelDeathReadyMP( true, 9, 10 ) );
static_assert( !jkx::DuelDeathReadyMP( false, 9, 10 ) );
static_assert( jkx::DuelSurvivorHealthMP( 95, 100 ) == 100 );
static_assert( jkx::DuelSurvivorHealthMP( 125, 100 ) == 125 );
static_assert( jkx::DuelSurvivorHealthMP( 0, 100 ) == 0 );
static_assert( jkx::DuelSeparatedMP( 1024.0f ) );
static_assert( !jkx::CanAcceptMP( 0, 0, 100, 100 ) );
static_assert( jkx::DuelIsolatedMP( 0, 1, 2, -1 ) );
static_assert( !jkx::DuelDamageAllowedMP( 0, 1, 2, -1, true ) );
}
