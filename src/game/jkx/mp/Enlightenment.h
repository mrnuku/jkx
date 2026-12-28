// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_GreyItem tests alignment alone. A full inventory or temporary
// suppression does not disable the item artwork.
constexpr bool GreyEnlightenmentMP( bool dark, int side ) {
	return side == ( dark ? 1 : 2 );
}

// CG_Item submits the projector before testing EF_NODRAW. A placeholder
// keeps its base while a dropped item never acquires one.
enum class itemProjector_t {
	NONE,
	GREY,
	LIT
};

constexpr itemProjector_t ItemProjectorMP( bool weaponOrPowerup, bool dropped, bool simple, bool grey ) {
	return !weaponOrPowerup || dropped || simple ? itemProjector_t::NONE
		   : grey								 ? itemProjector_t::GREY
												 : itemProjector_t::LIT;
}
}
