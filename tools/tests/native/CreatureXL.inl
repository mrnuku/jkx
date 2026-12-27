#include "src/game/jkx/jk3sp/ai/BeastContact.h"

static_assert( !jkx::BeastFullCutJK3SP( false, 2 ) && jkx::BeastFullCutJK3SP( false, 3 ) );
static_assert( !jkx::BeastFullCutJK3SP( true, 3 ) && jkx::BeastFullCutJK3SP( true, 4 ) );
static_assert( jkx::RancorSwallowCutJK3SP( true, 0 ) && jkx::RancorSwallowCutJK3SP( false, 1 ) );
static_assert( !jkx::RancorSwallowCutJK3SP( false, 0 ) && !jkx::RancorSwallowCutJK3SP( false, -1 ) );

#include "src/game/jkx/ai/GalakPolicy.h"

static_assert( jk2::GalakBeamRange( true ) == 1024 && jk2::GalakBeamRange( false ) == 2048 );
static_assert( jk2::GalakSpark( true, false, 1 ) && !jk2::GalakSpark( true, false, 0 ) );
static_assert( !jk2::GalakSpark( true, true, 1 ) && !jk2::GalakSpark( false, false, 1 ) );
