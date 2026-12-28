// Copyright (C) 2026 JKX
{
	using action = jkx::drainActionMP_t;
	static_assert( jkx::DrainActionMP( 1, true, false, 500, 24, 0, 0, 500 ) == action::Idle );
	static_assert( jkx::DrainActionMP( 1, true, true, 500, 25, 0, 0, 500 ) == action::Idle );
	static_assert( jkx::DrainActionMP( 1, true, false, 500, 25, 0, 0, 500 ) == action::Start );
	static_assert( jkx::DrainActionMP( 1, false, false, 501, 25, 1000, 20500, 0 ) == action::Stop );
	static_assert( jkx::DrainActionMP( 1, true, true, 1000, 25, 1000, 20500, 0 ) == action::Sustain );
	static_assert( jkx::DrainActionMP( 3, true, false, 1001, 25, 1000, 20500, 0 ) == action::Stop );
	static_assert( jkx::DrainActionMP( 2, true, false, 20501, 25, 21000, 20500, 0 ) == action::Stop );
	static_assert( jkx::DrainCooldownMP( 1 ) == 3000 && jkx::DrainCooldownMP( 2 ) == 1500 );
	static_assert( jkx::DrainCostMP( false, 2, false ) == 0 && jkx::DrainCostMP( false, 3, false ) == 1 );
	static_assert( jkx::DrainCostMP( true, 2, true ) == 5 && jkx::DrainCostMP( true, 3, false ) == 5 );
	static_assert( !jkx::DrainFriendlyMP( false, true, true ) && jkx::DrainFriendlyMP( true, true, true ) );
	static_assert( jkx::DrainFriendlyMP( false, false, true ) && !jkx::DrainFriendlyMP( true, false, false ) );
	static_assert( jkx::DrainAmountMP( 1, -1 ) == 2 && jkx::DrainAmountMP( 3, -1 ) == 4 );
	static_assert( jkx::DrainAmountMP( 3, 0 ) == 0 && jkx::DrainAmountMP( 3, 2 ) == 2 );
	static_assert( jkx::DrainHealMP( 99, 100, 4 ) == 100 && jkx::DrainHealMP( 110, 100, 4 ) == 110 );
	static_assert( jkx::DrainHealMP( 0, 100, 3 ) == 0 && jkx::DrainHealMP( 20, 100, 3 ) == 23 );
	static_assert( jkx::DrainSoundMP( false, 301, 700 ) && !jkx::DrainSoundMP( true, 700, 700 ) );
	static_assert( jkx::DrainSoundMP( true, 701, 700 ) && jkx::drainRadiusMP == 512.0f );
}
