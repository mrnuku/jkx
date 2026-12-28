// Copyright (C) 2026 JKX
// Both MP releases charge the same cumulative mastery costs.
static_assert( sizeof( jkx::defaultMaxForceRankMP ) == 2 && jkx::defaultMaxForceRankMP[ 0 ] == '6' &&
			   jkx::forceMasteryPoints[ 6 ] == 75 );
static_assert( jkx::MasteryRankMP( -1 ) == 7 && jkx::MasteryRankMP( 0 ) == 7 && jkx::MasteryRankMP( 8 ) == 7 );
static_assert( jkx::MasteryRankMP( 1 ) == 1 && jkx::MasteryRankMP( 6 ) == 6 && jkx::MasteryRankMP( 7 ) == 7 );
using forcePower			 = jkx::forceLoadout_t;
constexpr forcePower trimmed = jkx::LegalizedForcePowers( jkx::defaultForcePowers, 1, false, 0, false, 0, false );
static_assert( !trimmed.valid && trimmed.level[ forcePower::SaberOffense ] == 1 &&
			   trimmed.level[ forcePower::Levitation ] == 1 );
constexpr forcePower aligned = jkx::LegalizedForcePowers( "7-2-111111111111111111", 7, false, 1, true, 0, false );
static_assert( aligned.valid && aligned.side == 1 && !aligned.level[ forcePower::Lightning ] &&
			   aligned.level[ forcePower::TeamHeal ] == 1 && !aligned.level[ forcePower::TeamForce ] );
constexpr forcePower malformed = jkx::LegalizedForcePowers( "7-9-090100000000000000", 7, false, 0, false, 0, false );
static_assert( !malformed.valid && malformed.side == 2 && malformed.level[ forcePower::Push ] == 1 &&
			   malformed.level[ forcePower::Levitation ] == 1 );
// The Outcast proficiency check precedes the free saber. Academy applies it last.
constexpr forcePower freeJK2 = jkx::LegalizedForcePowers( "7-1-010000000000000033", 7, true, 0, false, 0, false );
constexpr forcePower freeJK3 = jkx::LegalizedForcePowers( "7-1-010000000000000033", 7, true, 0, false, 0, true );
static_assert( freeJK2.level[ forcePower::SaberDefense ] == 1 && !freeJK2.level[ forcePower::SaberThrow ] );
static_assert( freeJK3.level[ forcePower::SaberDefense ] == 3 && freeJK3.level[ forcePower::SaberThrow ] == 3 );
// Even a single non-saber disable forces Outcast's fixed jump and saber levels.
constexpr forcePower disabledJK2 = jkx::LegalizedForcePowers( "7-1-031100000000000111", 7, false, 0, false, 4, false );
constexpr forcePower disabledJK3 = jkx::LegalizedForcePowers( "7-1-031100000000000111", 7, false, 0, false, 4, true );
static_assert( disabledJK2.level[ forcePower::Levitation ] == 1 && !disabledJK2.level[ forcePower::Speed ] &&
			   disabledJK2.level[ forcePower::Push ] == 1 && disabledJK2.level[ forcePower::SaberOffense ] == 3 &&
			   disabledJK2.level[ forcePower::SaberDefense ] == 3 && !disabledJK2.level[ forcePower::SaberThrow ] );
static_assert( disabledJK3.level[ forcePower::Levitation ] == 3 && !disabledJK3.level[ forcePower::Speed ] &&
			   disabledJK3.level[ forcePower::SaberOffense ] == 1 && disabledJK3.level[ forcePower::SaberThrow ] == 1 );
