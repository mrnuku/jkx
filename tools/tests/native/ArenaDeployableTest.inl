// Copyright (C) 2026 JKX
static_assert( jkx::ShieldHealthMP( false ) == 250 && jkx::ShieldHealthMP( true ) == 2000 );
static_assert( jkx::ShieldDrainMP( false, true ) == 10 && jkx::ShieldDrainMP( true, true ) == 80 );
static_assert( jkx::ShieldDrainMP( false, false ) == 1 && jkx::ShieldDrainMP( true, false ) == 1 );
static_assert( jkx::ShieldTickMP( 10, false, true ).health == 0 && jkx::ShieldTickMP( 10, false, true ).clearPain );
static_assert( jkx::ShieldTickMP( 79, true, true ).health < 0 && jkx::ShieldTickMP( 79, true, true ).clearPain );
static_assert( jkx::ShieldTickMP( 2, true, false ).health == 1 && !jkx::ShieldTickMP( 2, true, false ).clearPain );
static_assert( jkx::ShieldPassMP( false, true, false ) && !jkx::ShieldPassMP( false, false, true ) );
static_assert( jkx::ShieldPassMP( true, false, true ) && !jkx::ShieldPassMP( true, false, false ) );
static_assert( !jkx::SentrySightMP( true, 0.9f, false ) && jkx::SentrySightMP( false, 0.9f, false ) );
static_assert( !jkx::SentrySightMP( false, 0.899f, false ) && jkx::SentrySightMP( false, 0.1f, true ) );
static_assert( !jkx::SentrySightMP( true, 0.0f, true ) && jkx::SentrySightMP( true, 1.0f, false ) );
static_assert( !jkx::SentryExpiredMP( 60000, 60000, 1 ) && jkx::SentryExpiredMP( 60001, 60000, 1 ) );
static_assert( jkx::SentryExpiredMP( 59000, 60000, 0 ) );
static_assert( jkx::SeekerDropMP( 5000 ) == 0 && jkx::SeekerDropMP( 3376 ) == 0 );
static_assert( jkx::SeekerDropMP( 3375 ) == 1 && jkx::SeekerDropMP( 0 ) == 43 );
