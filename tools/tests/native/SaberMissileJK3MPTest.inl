// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/SaberMissile.h"

namespace {
using namespace jkx;
static_assert( MissilePoseJK3MP( true, true, false, false, false, false, false ) );
static_assert( !MissilePoseJK3MP( false, true, false, false, false, false, false ) );
static_assert( !MissilePoseJK3MP( true, false, false, false, false, false, false ) );
static_assert( !MissilePoseJK3MP( true, true, true, false, false, false, false ) );
static_assert( !MissilePoseJK3MP( true, true, false, true, false, false, false ) );
static_assert( !MissilePoseJK3MP( true, true, false, false, true, false, false ) );
static_assert( !MissilePoseJK3MP( true, true, false, false, false, true, false ) );
static_assert( !MissilePoseJK3MP( true, true, false, false, false, false, true ) );
static_assert( MissileCandidateJK3MP( false, true, false, false ) );
static_assert( !MissileCandidateJK3MP( true, true, false, false ) );
static_assert( !MissileCandidateJK3MP( false, false, false, false ) );
static_assert( !MissileCandidateJK3MP( false, true, true, false ) );
static_assert( !MissileCandidateJK3MP( false, true, false, true ) );
static_assert( IncomingBolt( 255, 256, 0.2f, 0 ) );
static_assert( !IncomingBolt( 256, 256, 1, -1 ) );
static_assert( !IncomingBolt( 100, 256, 0.19f, -1 ) );
static_assert( !IncomingBolt( 100, 256, 1, 0.01f ) );
} // namespace
