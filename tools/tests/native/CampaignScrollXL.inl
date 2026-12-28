// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/hud/MenuScroll.h"

namespace {
using campaignRange_t = jkx::menuScroll_t;
constexpr campaignRange_t campaignRange{ 9, 114, 18 };
static_assert( campaignRange.Hit( 1, 16, 1 ) == campaignRange_t::NO_HIT );
static_assert( campaignRange.Hit( 1, 15, 15 ) == campaignRange_t::UP_ARROW );
static_assert( campaignRange.Hit( 1, 15, 16 ) == campaignRange_t::NO_HIT );
static_assert( campaignRange.Hit( 1, 15, 32 ) == campaignRange_t::PAGE_UP );
static_assert( campaignRange.Hit( 1, 15, 33 ) == campaignRange_t::NO_HIT );
static_assert( campaignRange.Hit( 1, 15, 34 ) == campaignRange_t::THUMB );
static_assert( campaignRange.Hit( 1, 15, 49 ) == campaignRange_t::NO_HIT );
static_assert( campaignRange.Hit( 1, 15, 50 ) == campaignRange_t::PAGE_DOWN );
static_assert( campaignRange.Hit( 1, 15, 99 ) == campaignRange_t::DOWN_ARROW );
static_assert( campaignRange_t{ 6, 114, 18 }.Hit( 0, 15, 99 ) == campaignRange_t::NO_HIT );

constexpr bool CampaignRepeatAndDrag( ) {
	jkx::listCapture_t capture;
	capture.Begin( -1, 15, 0 );
	if ( !capture.Repeat( 501 ) || capture.nextScrollTime != 1001 || capture.interval != 460 ) {
		return false;
	}
	int start = 1;
	capture.Begin( 0, 34, 1200 );
	capture.Drag( 34, campaignRange.height, campaignRange.MaxStart( ), start );
	if ( start != 1 ) {
		return false;
	}
	capture.Drag( 89, campaignRange.height, campaignRange.MaxStart( ), start );
	return start == 4;
}

static_assert( CampaignRepeatAndDrag( ) );

constexpr bool CampaignPowerParagraphs( ) {
	const campaignRange_t	fields[ 2 ]	 = { { 11, 100, 14 }, { 7, 60, 13 } };
	int						start[ 2 ]	 = { 1, 2 };
	jkx::menuScrollTarget_t targets[ 2 ] = { { true, false, false }, { true, false, true } };
	if ( jkx::MenuScrollTarget( targets, false ) != 1 ) {
		return false;
	}
	targets[ 1 ].captured = true;
	targets[ 1 ].hover	  = false;
	targets[ 0 ].hover	  = true;
	const int drag		  = jkx::MenuScrollTarget( targets, false );
	if ( drag != 1 ) {
		return false;
	}
	jkx::listCapture_t thumb;
	thumb.Begin( 0, 30, 0 );
	thumb.Drag( -10, fields[ drag ].height, fields[ drag ].MaxStart( ), start[ drag ] );
	targets[ 1 ].captured = false;
	if ( start[ 0 ] != 1 || start[ 1 ] != 0 || jkx::MenuScrollTarget( targets, false ) != 0 ) {
		return false;
	}
	targets[ 0 ].hover = false;
	if ( jkx::MenuScrollTarget( targets, true ) != -1 ) {
		return false;
	}
	targets[ 1 ].active = false;
	return jkx::MenuScrollTarget( targets, false ) == -1 && jkx::MenuScrollTarget( targets, true ) == 0;
}

static_assert( CampaignPowerParagraphs( ) );
} // namespace
