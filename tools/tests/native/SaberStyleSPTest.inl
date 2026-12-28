// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/weapon/SaberStyle.h"

namespace {
constexpr jkx::saberStylesSP_t singleSP = jkx::SaberStylesSP( 1, false, false, 0, 0, 0, 0, 0 );
constexpr jkx::saberStylesSP_t staffSP	= jkx::SaberStylesSP( 3, false, false, 2, 128, 0, 126, 0 );
constexpr jkx::saberStylesSP_t pairedSP = jkx::SaberStylesSP( 1, true, true, 0, 0, 0, 0, 0 );
constexpr jkx::saberStylesSP_t tavionSP = jkx::SaberStylesSP( 1, true, true, 0, 0, 32, 0, 0 );
static_assert( jkx::CycleStyleSP( singleSP, 3, 142 ) == 7 );
static_assert( jkx::CycleStyleSP( singleSP, 7, 142 ) == 1 );
static_assert( jkx::CycleStyleSP( singleSP, 3, 112 ) == 4 );
static_assert( jkx::CycleStyleSP( singleSP, 4, 112 ) == 5 );
static_assert( jkx::CycleStyleSP( singleSP, 5, 112 ) == 4 );
static_assert( jkx::CycleStyleSP( singleSP, 3, 0 ) == 3 );
static_assert( jkx::RemoveHiltStyleSP( 7, 132 ) == 2 && jkx::RemoveHiltStyleSP( 6, 14 ) == 1 );
static_assert( jkx::RemoveHiltStyleSP( 5, 14 ) == 5 );
static_assert( jkx::SelectStyleSP( staffSP, 3, 2 ) == 7 );
static_assert( jkx::SaberStylesSP( 5, false, false, 2, 128, 0, 126, 0 ).forced == 2 );
static_assert( jkx::SaberStylesSP( 1, false, false, 0, 128, 0, 126, 0 ).allowed == 128 );
static_assert( jkx::SaberStylesSP( 0, false, false, 2, 128, 0, 126, 0 ).allowed == singleSP.allowed );
static_assert( jkx::SelectStyleSP( pairedSP, 5, 2 ) == 6 );
static_assert( jkx::CycleStyleSP( tavionSP, 6, 32 ) == 5 );
static_assert( jkx::CycleStyleSP( tavionSP, 5, 32 ) == 6 );
static_assert( jkx::SaberStylesSP( 1, true, true, 0, 32, 0, 0, 32 ).allowed == 64 );
static_assert( jkx::SaberStylesSP( 1, true, true, 0, 32, 0, 64, 0 ).allowed == 32 );
static_assert( jkx::SaberStylesSP( 1, true, false, 0, 0, 0, 0, 2 ).forced == 1 );
static_assert( jkx::SelectStyleSP( singleSP, 5, 3 ) == 5 );
static_assert( jkx::SelectStyleSP( singleSP, 6, 3 ) == 3 );
static_assert( jkx::SelectStyleSP( singleSP, 0, 8 ) == 1 );
} // namespace
