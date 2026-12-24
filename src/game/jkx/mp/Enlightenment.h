#pragma once

namespace jkx {
// CG_GreyItem tests alignment alone. A full inventory or temporary
// suppression does not disable the item artwork.
constexpr bool GreyEnlightenmentMP( bool dark, int side ) {
	return side == ( dark ? 1 : 2 );
}
}
