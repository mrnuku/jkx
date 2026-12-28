// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Red and blue flags have a separate broadcast. Other team items still print.
constexpr bool PickupNoticeMP( bool teamItem, int tag ) {
	return !teamItem || ( tag != 4 && tag != 5 );
}

// CG_DrawCrosshair grows until ITEM_BLOB_TIME, then snaps back.
constexpr float PickupScaleMP( int elapsed ) {
	return elapsed > 0 && elapsed < 200 ? 1.f + float( elapsed ) / 200.f : 1.f;
}

// Indexed by Academy bg_itemlist. Duplicate weapon and ammo art is intentional.
constexpr const char *PickupIconJK3MP( int index ) {
	constexpr const char *icons[] = { nullptr,
									  "small_shield",
									  "large_shield",
									  "i_icon_medkit",
									  "i_icon_seeker",
									  "i_icon_shieldwall",
									  "i_icon_bacta",
									  "i_icon_big_bacta",
									  "i_icon_zoom",
									  "i_icon_sentrygun",
									  "i_icon_jetpack",
									  "i_icon_healthdisp",
									  "i_icon_ammodisp",
									  "i_icon_eweb",
									  "i_icon_cloak",
									  "mpi_jlight",
									  "mpi_dklight",
									  "mpi_fboon",
									  "mpi_ysamari",
									  "w_icon_stunbaton",
									  "w_icon_melee",
									  "w_icon_lightsaber",
									  "w_icon_blaster_pistol",
									  "w_icon_c_rifle",
									  "w_icon_briar",
									  "w_icon_blaster",
									  "w_icon_disruptor",
									  "w_icon_bowcaster",
									  "w_icon_repeater",
									  "w_icon_demp2",
									  "w_icon_flechette",
									  "w_icon_merrsonn",
									  "w_icon_thermal",
									  "w_icon_tripmine",
									  "w_icon_detpack",
									  "w_icon_thermal",
									  "w_icon_tripmine",
									  "w_icon_detpack",
									  "w_icon_blaster",
									  "w_icon_blaster",
									  "w_icon_blaster",
									  "i_icon_battery",
									  "ammo_power_cell",
									  "ammo_metallic_bolts",
									  "ammo_rockets",
									  "ammo_rockets",
									  "mpi_rflag",
									  "mpi_bflag" };
	return index > 0 && index < int( sizeof( icons ) / sizeof( icons[ 0 ] ) ) ? icons[ index ] : nullptr;
}

} // namespace jkx
