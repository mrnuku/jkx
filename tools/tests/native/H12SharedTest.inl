// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/ActorFeedback.h"

static_assert( jkx::InvincibleTintJK2SP( 0 ) == 1 && jkx::InvincibleTintJK2SP( 0.5f ) == 0.75f );
static_assert( jkx::InvincibleTintJK2SP( 0.75f ) == 0.375f && jkx::InvincibleTintJK2SP( 1 ) == 0 );
static_assert( jkx::ShockBrightness( 0 ) == 0 && jkx::ShockBrightness( 1 ) == 1 );
static_assert( jkx::ShockBrightness( 250 ) == 128 && jkx::ShockBrightness( 499 ) == 255 );
static_assert( jkx::ShockBrightness( 500 ) == 255 && jkx::ShockBrightness( 3000 ) == 255 );
static_assert( jkx::DroidShockJK3MP( 100, 199, true ) == 550 && jkx::DroidShockJK3MP( 100, 200, true ) == 200 );
static_assert( jkx::DroidShockJK3MP( 100, 0, false ) == 0 && jkx::DroidShockJK3MP( 100, 750, true ) == 750 );
static_assert( jkx::ShowAbsorbMP( false, false, true, false ) && !jkx::ShowAbsorbMP( true, false, true, false ) );
static_assert( jkx::ShowAbsorbMP( true, false, false, true ) && jkx::ShowAbsorbMP( true, true, true, false ) );
static_assert( !jkx::StrongShellJK3SP( 1, 1 ) && jkx::StrongShellJK3SP( 2, 0 ) && jkx::StrongShellJK3SP( 1, 3 ) );

static_assert( jkx::ShockArcs( false, false ) && jkx::ShockArcs( false, true ) );
static_assert( !jkx::ShockArcs( true, false ) && jkx::ShockArcs( true, true ) );
static_assert( jkx::ShockJoint( 5, 0 ) == 0 && jkx::ShockJoint( 6, 0 ) == 1 );
static_assert( jkx::ShockJoint( 11, 0 ) == 6 && jkx::ShockJoint( 19, 0 ) == 6 );
static_assert( jkx::ShockContact( 0.99f, 0, false ) );
static_assert( !jkx::ShockContact( 1, 0.94f, false ) && jkx::ShockContact( 1, 0.941f, false ) );
static_assert( jkx::ShockContact( 1, 0, true ) );
static_assert( jkx::SightHealthJK3SP( 3, false, 1, 50, 422 * 422 - 1 ) );
static_assert( !jkx::SightHealthJK3SP( 3, false, 1, 50, 422 * 422 ) );
static_assert( !jkx::SightHealthJK3SP( 2, false, 1, 50, 10 ) );
static_assert( !jkx::SightHealthJK3SP( 3, true, 1, 50, 10 ) );
static_assert( !jkx::SightHealthJK3SP( 3, false, 1, 0, 10 ) );
static_assert( !jkx::SightHealthJK3SP( 3, false, 0, 50, 10 ) );
