#include "src/game/jkx/ai/Locomotion.h"

static_assert( jkx::GaitSpeedOfAnimJK3SP( true, true, false, false, 0 ) == 75.0f );
static_assert( jkx::GaitSpeedOfAnimJK3SP( false, true, false, false, 0 ) == 50.0f );
static_assert( jkx::GaitSpeedOfAnimJK3SP( false, false, true, false, 0 ) == 173.0f );
static_assert( jkx::GaitSpeedOfAnimJK3SP( false, false, false, true, 6 ) == 100.0f );
static_assert( jkx::GaitSpeedOfAnimJK3SP( false, false, false, false, 7 ) == 250.0f );
static_assert( jkx::GaitSpeedOfAnimJK3SP( false, false, false, false, 6 ) == 150.0f );
static_assert( jkx::GaitRateJK3SP( 1.0f, 1.0f, 0.0f, 150.0f ) == 0.01f );
static_assert( jkx::GaitRateJK3SP( 1.0f, 1.0f, 300.0f, 150.0f ) == 1.5f );
static_assert( jkx::GaitRateJK3SP( 1.0f, 2.0f, 300.0f, 150.0f ) == 3.0f );
static_assert( jkx::GaitRateJK3SP( 0.5f, 2.0f, 75.0f, 150.0f ) == 1.0f );
