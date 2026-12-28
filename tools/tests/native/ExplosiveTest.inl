// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/Explosive.h"
#include "src/game/jkx/mp/MissileImpact.h"

namespace {
constexpr bool CheckCampaignBlast( jkx::gameVariant_t variant, bool ignorePlacer ) {
	const jkx::deployedBlast_t mine	   = jkx::DeployedBlast( variant, 1, false, 90, 256 );
	const jkx::deployedBlast_t reduced = jkx::DeployedBlast( variant, 1, true, 90, 256 );
	const jkx::deployedBlast_t pack	   = jkx::DeployedBlast( variant, 2, true, 200, 200 );
	return mine.ignorePlacer == ignorePlacer && mine.damage == 90 && mine.radius == 256 && reduced.damage == 30 &&
		   reduced.radius == 85 && pack.damage == 66 && pack.radius == 66 && pack.ignorePlacer == ignorePlacer &&
		   !jkx::FlechetteGrenadeMP( variant, true );
}

constexpr bool CheckArenaBlast( jkx::gameVariant_t variant, bool loseCloaked ) {
	const jkx::deployedBlast_t mine	   = jkx::DeployedBlast( variant, 1, false, 90, 256 );
	const jkx::deployedBlast_t reduced = jkx::DeployedBlast( variant, 1, true, 90, 256 );
	return !mine.ignorePlacer && mine.damage == 105 && mine.radius == 256 && reduced.damage == 35 &&
		   reduced.radius == 85 && jkx::DeployedBlast( variant, 2, true, 200, 200 ).damage == 0 &&
		   jkx::FlechetteGrenadeMP( variant, true ) && jkx::LauncherLostTarget( variant, true, true ) == loseCloaked &&
		   jkx::LauncherLostTarget( variant, false, false ) && !jkx::LauncherLostTarget( variant, true, false );
}

static_assert( CheckCampaignBlast( jkx::gameVariant_t::JK2SP, true ) );
static_assert( CheckCampaignBlast( jkx::gameVariant_t::JK3SP, false ) );
static_assert( CheckArenaBlast( jkx::gameVariant_t::JK2MP, false ) );
static_assert( CheckArenaBlast( jkx::gameVariant_t::JK3MP, true ) );
static_assert( jkx::mineShotDelayMP == 100 && jkx::launcherLifetimeMP == 10000 );
static_assert( jkx::DeployedBlast( jkx::gameVariant_t::NONE, 1, true, 90, 256 ).damage == 0 );
static_assert( jkx::DeployedBlast( jkx::gameVariant_t::JK2SP, 1, true, 62, 41 ).radius == 13 );
static_assert( jkx::FlechetteBurstMP( jkx::flechetteEventMP_t::Fuse, false ).apply );
static_assert( !jkx::FlechetteBurstMP( jkx::flechetteEventMP_t::Fuse, true ).apply );
} // namespace

static_assert( !jkx::LauncherLostTarget( jkx::gameVariant_t::JK3MP, true, false, true ) );
static_assert( jkx::LauncherLostTarget( jkx::gameVariant_t::JK3MP, true, true, true ) );
static_assert( jkx::LauncherLostTarget( jkx::gameVariant_t::JK3MP, false, false, true ) );
static_assert( jkx::LauncherLostTarget( jkx::gameVariant_t::JK2MP, true, false, true ) );
