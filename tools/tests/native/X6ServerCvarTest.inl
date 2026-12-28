// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ServerSettings.h"
#include "src/game/jkx/mp/RelicPolicy.h"

constexpr bool CheckHolocronLimitPublicationMP( ) {
	// Lowering the cap does not evict an existing power on the next
	// pickup until the map publishes the new limit, even after a rescan.
	constexpr int			held	= ( 1 << 2 ) | ( 1 << 14 );
	jkx::settingChangesMP_t changes = { 12 };
	if ( changes.Sample( 13, true, false ) || changes.Sample( 13, true, false ) || jkx::ReplaceHolocronMP( held, 3 ) ) {
		return false;
	}
	return changes.Sample( 13, true, true ) && !changes.Sample( 13, true, false ) &&
		   jkx::ReplaceHolocronMP( held, 2 ) && jkx::ReplaceHolocronMP( held, 1 ) &&
		   !jkx::ReplaceHolocronMP( held, 0 ) && !jkx::ReplaceHolocronMP( 0, 1 );
}

static_assert( CheckHolocronLimitPublicationMP( ) );
