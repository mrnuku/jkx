#include "src/game/jkx/jk3mp/SaberMenu.h"

namespace {
constexpr jkx::saberListMP_t singleListH23 = { 96, 120, 10, 9, 0 };
constexpr jkx::saberListMP_t secondListH23 = { 160, 55, 10, 0, 7 };
constexpr jkx::saberListMP_t staffListH23  = { 96, 120, 5, 2, 0 };
static_assert( singleListH23.Rows( ) == 7 && singleListH23.MaxScroll( ) == 3 && singleListH23.Reveal( ) == 3 );
static_assert( singleListH23.Thumb( ) == 113 && singleListH23.Drag( 191 ) == 3 && singleListH23.Drag( 95 ) == 0 );
static_assert( singleListH23.Index( 113 ) == 0 && singleListH23.Index( 114 ) == 1 && singleListH23.Index( 210 ) == -1 );
static_assert( secondListH23.Rows( ) == 3 && secondListH23.MaxScroll( ) == 7 && secondListH23.Reveal( ) == 0 );
static_assert( secondListH23.Index( 162 ) == 7 && secondListH23.Index( 209 ) == 9 && secondListH23.Index( 210 ) == -1 );
static_assert( secondListH23.Drag( 185 ) == 0 && secondListH23.Drag( 190 ) == 7 && secondListH23.Thumb( ) == 182 );
static_assert( staffListH23.MaxScroll( ) == 0 && staffListH23.Drag( 480 ) == 0 && staffListH23.Index( 178 ) == -1 );
static_assert( jkx::SaberColorHitMP( 0, 121, 238 ) == 0 && jkx::SaberColorHitMP( 0, 144, 240 ) == -1 );
static_assert( jkx::SaberColorHitMP( 0, 145, 238 ) == -1 && jkx::SaberOutsideMP( 105, 41 ) );
static_assert( jkx::SaberColorHitMP( 1, 523, 260 ) == 5 && jkx::SaberColorHitMP( 1, 523, 261 ) == -1 );
static_assert( jkx::SaberSwatchMP( 0 ) == 4 && jkx::SaberSwatchMP( 3 ) == 5 && jkx::SaberSwatchMP( 5 ) == 0 );
static_assert( jkx::SaberOutsideMP( 104, 40 ) && !jkx::SaberOutsideMP( 106, 41 ) && jkx::SaberOutsideMP( 535, 100 ) );
}
