// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/IonCannonPolicy.h"

static_assert( jkx::IonCannonWait( 0 ) == 1500 && jkx::IonCannonWait( -10 ) == 500 );
static_assert( jkx::IonCannonWait( 600 ) == 600 );
static_assert( jkx::IonCannonDelay( 0 ) == 6000 && jkx::IonCannonDelay( 400 ) == 1000 );
static_assert( jkx::IonCannonNextShot( 100, 1500, 0, -0.5f ) == 1400 );
static_assert( jkx::IonCannonNextShot( 100, 500, 300, 0.25f ) == 675 );
static_assert( jkx::IonCannonBurstPause( 100, 0, 0, 0.5f ) == 6300 );
static_assert( jkx::IonCannonPause( 3, 0 ) && !jkx::IonCannonPause( 2, 1 ) );
static_assert( !jkx::IonCannonPause( 0, 0 ) );
static_assert( !jkx::IonCannonDamage( 4, true, true ) && jkx::IonCannonDamage( 0, true, true ) );
static_assert( !jkx::IonCannonDamage( 0, false, true ) && !jkx::IonCannonDamage( 0, true, false ) );
static_assert( jkx::IonCannonBounce( false, false ) );
static_assert( !jkx::IonCannonBounce( true, false ) && !jkx::IonCannonBounce( false, true ) );
