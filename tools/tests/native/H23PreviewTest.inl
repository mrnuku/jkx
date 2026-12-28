// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3/weapon/SaberPreview.h"

static_assert( jkx::PreviewYawJK3( 180, 25, 50 ) == 180.5f && jkx::PreviewYawJK3( 180, 7210, 20 ) == 540.5f );
static_assert( jkx::PreviewYawJK3( 90, 8000, 0 ) == 90 );
static_assert( jkx::PreviewFrameJK3( 1500, 1000, true ) == 500 && jkx::PreviewFrameJK3( 1500, 1000, false ) == 1000 );
static_assert( jkx::PreviewFrameJK3( -1, 200, true ) == 0 && jkx::PreviewFrameJK3( 100, 0, true ) == 0 );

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
