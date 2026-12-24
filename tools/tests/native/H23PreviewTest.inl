#include "src/game/jkx/weapon/SaberPreview.h"

static_assert( jkx::PreviewHilt( false, 4, false, false ) == jkx::previewHilt_t::SELECTED );
static_assert( jkx::PreviewHilt( false, 5, true, false ) == jkx::previewHilt_t::SELECTED );
static_assert( jkx::PreviewHilt( true, 0, false, false ) == jkx::previewHilt_t::SELECTED );
static_assert( jkx::PreviewHilt( true, 1, false, false ) == jkx::previewHilt_t::SINGLE );
static_assert( jkx::PreviewHilt( true, 4, false, true ) == jkx::previewHilt_t::SINGLE );
static_assert( jkx::PreviewHilt( true, 5, true, false ) == jkx::previewHilt_t::STAFF );
static_assert( jkx::PreviewHilt( true, 5, false, true ) == jkx::previewHilt_t::STAFF );
static_assert( jkx::PreviewHilt( true, 5, false, false ) == jkx::previewHilt_t::SELECTED );
static_assert( jkx::PreviewMoveSelection( 2, false ) == -1 );
static_assert( jkx::PreviewMoveSelection( 2, true ) == 2 );
static_assert( jkx::PreviewMoveSelection( -1, true ) == -1 );
