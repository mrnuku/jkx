#include "src/game/jkx/jk3mp/SaberMenu.h"

namespace {
constexpr jkx::saberListMP_t singleListH23 = { 98, 120, 10, 9, 0 };
constexpr jkx::saberListMP_t secondListH23 = { 162, 55, 10, 0, 7 };
constexpr jkx::saberListMP_t staffListH23  = { 98, 120, 5, 2, 0 };
static_assert( jkx::SaberHiltListMP( false, 0, 0 ).top == 98 && jkx::SaberHiltListMP( true, 0, 0 ).top == 92 &&
			   jkx::SaberHiltListMP( true, 1, 0 ).top == 162 );
static_assert( singleListH23.left == 307 && singleListH23.scrollbarX == 451 );
static_assert( singleListH23.Rows( ) == 7 && singleListH23.MaxScroll( ) == 3 && singleListH23.Reveal( ) == 3 );
static_assert( singleListH23.Thumb( ) == 115 && singleListH23.Drag( 193 ) == 3 && singleListH23.Drag( 97 ) == 0 );
static_assert( singleListH23.Index( 98 ) == -1 && singleListH23.Index( 115 ) == 0 && singleListH23.Index( 116 ) == 1 );
static_assert( singleListH23.Index( 207 ) == 6 && singleListH23.Index( 208 ) == -1 );
static_assert( secondListH23.Rows( ) == 3 && secondListH23.MaxScroll( ) == 7 && secondListH23.Reveal( ) == 0 );
static_assert( secondListH23.Index( 164 ) == 7 && secondListH23.Index( 205 ) == 9 && secondListH23.Index( 206 ) == -1 );
static_assert( secondListH23.Drag( 187 ) == 0 && secondListH23.Drag( 192 ) == 7 && secondListH23.Thumb( ) == 184 );
static_assert( staffListH23.MaxScroll( ) == 0 && staffListH23.Drag( 480 ) == 0 && staffListH23.Index( 180 ) == -1 );
static_assert( jkx::SaberTypeHitMP( 122, 114 ) == 0 && jkx::SaberTypeHitMP( 122, 129 ) == -1 &&
			   jkx::SaberTypeHitMP( 122, 130 ) == 1 && jkx::SaberTypeHitMP( 280, 160 ) == 2 );
static_assert( !jkx::SaberApplyHitMP( 266, 402 ) && jkx::SaberApplyHitMP( 375, 432 ) );
static_assert( jkx::SaberColorHitMP( 0, 123, 240 ) == 0 && jkx::SaberColorHitMP( 0, 146, 242 ) == -1 );
static_assert( jkx::SaberColorHitMP( 0, 147, 240 ) == -1 && jkx::SaberOutsideMP( 105, 41 ) );
static_assert( jkx::SaberColorHitMP( 1, 525, 262 ) == 5 && jkx::SaberColorHitMP( 1, 525, 263 ) == -1 );
static_assert( jkx::SaberSwatchMP( 0 ) == 4 && jkx::SaberSwatchMP( 3 ) == 5 && jkx::SaberSwatchMP( 5 ) == 0 );
static_assert( jkx::SaberOutsideMP( 104, 40 ) && !jkx::SaberOutsideMP( 106, 41 ) && jkx::SaberOutsideMP( 535, 100 ) );
}
