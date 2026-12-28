// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/weapon/Deploy.h"

namespace deployTest {
using jkx::gameVariant_t;
static_assert( jkx::DeploymentLimit( gameVariant_t::JK2SP, true, true ) == 10 );
static_assert( jkx::DeploymentLimit( gameVariant_t::JK2SP, false, false ) == 0 );
static_assert( jkx::DeploymentLimit( gameVariant_t::JK3SP, true, false ) == 5 );
static_assert( jkx::DeploymentLimit( gameVariant_t::JK3SP, false, true ) == 5 );
static_assert( !jkx::CountsDeployment( gameVariant_t::JK2SP, true, true, false ) );
static_assert( !jkx::CountsDeployment( gameVariant_t::JK3SP, true, false, true ) );
static_assert( jkx::CountsDeployment( gameVariant_t::JK3SP, false, false, false ) );
static_assert( jkx::RetireDeployment( gameVariant_t::JK3SP, false, 5, 5 ) );
static_assert( !jkx::RetireDeployment( gameVariant_t::JK3SP, false, 6, 5 ) );
static_assert( jkx::RetireDeployment( gameVariant_t::JK3SP, true, 6, 5 ) );
static_assert( jkx::CountsDeployment( gameVariant_t::JK2MP, true, true, false ) );
static_assert( !jkx::CountsDeployment( gameVariant_t::JK3MP, false, false, true ) );
static_assert( jkx::DeploymentLimit( gameVariant_t::JK2MP, false, false ) == 10 );
static_assert( jkx::DeploymentLimit( gameVariant_t::JK2MP, false, true ) == 0 );
static_assert( jkx::DeploymentLimit( gameVariant_t::JK3MP, true, true ) == 10 );
static_assert( !jkx::RetireDeployment( gameVariant_t::JK3MP, false, 9, 10 ) );
static_assert( jkx::RetireDeployment( gameVariant_t::JK2MP, false, 10, 10 ) );
static_assert( jkx::MountedHealth( false, false ) == 25 && jkx::MountedHealth( false, true ) == 15 );
static_assert( jkx::MountedHealth( true, false ) == 1 && jkx::MountedHealth( true, true ) == 5 );
static_assert( jkx::MountedExtent( gameVariant_t::JK2MP, true, true ) == 1.5f );
static_assert( jkx::MountedExtent( gameVariant_t::JK3MP, true, true ) == 3.0f );
static_assert( jkx::MountedExtent( gameVariant_t::JK2SP, false, false ) == 10.0f );
static_assert( jkx::MountedExtent( gameVariant_t::JK3SP, true, false ) == 4.0f );
static_assert( jkx::MineIntervalSP( false ) == 100 && jkx::MineIntervalSP( true ) == 500 );
static_assert( !jkx::ProximityExpiredSP( 42499, 2500 ) && jkx::ProximityExpiredSP( 42500, 2500 ) );
static_assert( jkx::TriggersProximitySP( 189 * 189, true, false, true, true ) );
static_assert( !jkx::TriggersProximitySP( 190 * 190, true, false, true, true ) );
static_assert( !jkx::TriggersProximitySP( 0, true, true, true, true ) );
static_assert( !jkx::TriggersProximitySP( 0, false, false, true, true ) );
static_assert( !jkx::TriggersProximitySP( 0, true, false, false, true ) );
static_assert( !jkx::TriggersProximitySP( 0, true, false, true, false ) );
}
