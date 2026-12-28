// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/PlayerSetup.h"
#include "../../../src/game/jkx/mp/NameField.h"

namespace {
constexpr bool SetupNamePasteMP( ) {
	jkx::nameFieldMP_t name;
	name.Begin( "Jan", 4, 2 );
	name.Paste( true, 'X' );
	name.editing = true;
	name.MoveCursor( 3 );
	name.Paste( false, 'X' );
	name.Paste( true, 8 );
	name.Paste( true, 22 );
	name.Paste( true, 127 );
	name.Paste( true, ';' );
	name.Paste( true, '\\' );
	name.Paste( true, '"' );
	if ( name.changed || name.cursor != 3 || name.paintOffset != 1 ) {
		return false;
	}
	name.MoveCursor( 0 );
	name.Paste( true, 'X' );
	name.Paste( true, 'Y' );
	if ( name.Length( ) != 4 || name.paintOffset || name.cursor != 1 || name.value[ 1 ] != 'J' ) {
		return false;
	}
	name.overstrike = true;
	name.Paste( true, 'A' );
	name.MoveCursor( 99 );
	if ( name.value[ 1 ] != 'A' || name.value[ 2 ] != 'a' || name.cursor != 4 || name.paintOffset != 2 ) {
		return false;
	}
	name.MoveCursor( 2 );
	name.Type( 8 );
	return name.paintOffset == 1 && name.cursor == 1 && name.Length( ) == 3 && name.PublishOnClose( true );
}

static_assert( SetupNamePasteMP( ) );

constexpr bool SetupAppearanceMP( ) {
	jkx::setupAppearanceMP_t page;
	return page.Paint( 0, 10, 0 ) && !page.Paint( 3, 10, 0 ) && !page.Paint( 3, 10, 0 ) && !page.Paint( 3, 11, 0 ) &&
		   page.Paint( 3, 12, 0 ) && page.Paint( 3, 12, 0 );
}

static_assert( SetupAppearanceMP( ) );

constexpr bool PlayerSetupActionsMP( bool academy ) {
	using action = jkx::setupActionMP_t;
	jkx::forceMenu_t menu;
	menu.academy										   = academy;
	menu.powers.level[ jkx::forceLoadout_t::SaberOffense ] = 1;
	constexpr jkx::setupScrollMP_t torso{ false, 7, 292, 0, 72 };
	constexpr jkx::setupScrollMP_t tint{ false, 16, 292, 0, 32 };
	static_assert( torso.MaxPage( ) == 4 && torso.Reveal( 6 ) == 3 && torso.Limit( ) == 3 );
	static_assert( tint.MaxPage( ) == 9 && tint.Reveal( 15 ) == 7 && tint.Limit( ) == 7 );
	static_assert( torso.Navigate( 1, 1, false, true ) == 5 && torso.PageFirst( 5 ) == 2 );
	static_assert( tint.Navigate( 5, -1, false, true ) == 0 && tint.Navigate( 9, 1, false, true ) == 15 );
	if ( jkx::SetupActionMP( action::CUSTOM, menu, true, false ) != academy ||
		 jkx::SetupActionMP( action::RED, menu, true, false ) ||
		 jkx::SetupActionMP( action::COLOR, menu, false, false ) == academy ||
		 jkx::SetupActionMP( action::SABER, menu, false, false ) != academy ||
		 jkx::SetupActionMP( action::FORCE, menu, false, true ) ) {
		return false;
	}
	menu.teams	   = true;
	menu.teamForce = 2;
	return jkx::SetupActionMP( action::RED, menu, false, false ) == academy &&
		   jkx::SetupActionMP( action::BLUE, menu, true, false ) &&
		   !jkx::SetupActionMP( action::SIDE, menu, false, false ) &&
		   !jkx::SetupActionMP( action::APPLY, menu, true, false ) &&
		   jkx::SetupActionMP( action::JOIN, menu, true, false ) &&
		   !jkx::SetupActionMP( action::COLOR, menu, false, false );
}

static_assert( PlayerSetupActionsMP( false ) );
static_assert( PlayerSetupActionsMP( true ) );

constexpr bool SetupGroupsX6( ) {
	jkx::forceMenu_t menu;
	if ( !jkx::SetupGroupMP( menu, false, "NoSaber", "sabernonegroup", false ) ||
		 !jkx::SetupGroupMP( menu, false, "nosaber", "sabernoneconfigme", false ) ||
		 !jkx::SetupGroupMP( menu, false, "stunbatonicon", "nosaber", false ) ||
		 jkx::SetupGroupMP( menu, false, "applyred", "playerforcered", true ) ) {
		return false;
	}
	menu.disabled = 1;
	if ( jkx::SetupGroupMP( menu, false, "nosaber", "sabernoneconfigme", false ) ||
		 !jkx::SetupGroupMP( menu, false, "nosaber", "sabernonegroup", false ) ||
		 jkx::SetupGroupMP( menu, false, "forcetitle", "yesforce", true ) ||
		 !jkx::SetupGroupMP( menu, false, "forcetitle", "noforce", false ) ) {
		return false;
	}
	menu.teams											   = true;
	menu.powers.level[ jkx::forceLoadout_t::SaberOffense ] = 1;
	if ( !jkx::SetupActionMP( jkx::setupActionMP_t::COLOR, menu, true, false ) ||
		 jkx::SetupGroupMP( menu, false, "nosaber", "sabernonegroup", true ) ) {
		return false;
	}
	menu.powers.level[ jkx::forceLoadout_t::SaberOffense ] = 0;
	menu.academy										   = true;
	menu.freeSaber										   = true;
	return jkx::SetupGroupMP( menu, false, "forcetitle", "yesforce", true ) &&
		   jkx::SetupGroupMP( menu, false, "applyblue", "playerforceblue", false ) &&
		   !jkx::SetupGroupMP( menu, false, "nosaber", "sabernonegroup", true );
}

static_assert( SetupGroupsX6( ) );
static_assert( jkx::SetupGateMP( false, 5, 0, 480 ) && !jkx::SetupGateMP( true, 5, 0, 480 ) );
static_assert( jkx::SetupGateMP( true, 5, 480, 0 ) && !jkx::SetupGateMP( true, 0, 480, 0 ) );
static_assert( jkx::SetupHeadHitMP( false, 383, 63, 1, 7 ) == 6 );
static_assert( jkx::SetupHeadHitMP( false, 0, 64, 0, 7 ) == -1 );
static_assert( jkx::SetupHeadHitMP( true, 0, 130, 6, 19 ) == 18 );
static_assert( jkx::SetupHeadHitMP( true, 64, 130, 6, 19 ) == -1 );
static_assert( jkx::SetupColorMP( 0, -1 ) == 5 && jkx::SetupColorMP( 5, 1 ) == 0 );
static_assert( jkx::SetupTeamMP( jkx::setupActionMP_t::APPLY ) == jkx::teamRequestMP_t::COUNT );
static_assert( jkx::SetupTeamMP( jkx::setupActionMP_t::JOIN ) == jkx::teamRequestMP_t::AUTO );

constexpr bool SetupArrowHoldMP( ) {
	jkx::listCapture_t repeat;
	repeat.Begin( 1, 0, 0 );
	return !repeat.Repeat( 150 ) && !repeat.Repeat( 151 ) && repeat.interval == 460 && !repeat.Repeat( 500 ) &&
		   repeat.Repeat( 501 ) && repeat.nextScrollTime == 921;
}

static_assert( SetupArrowHoldMP( ) );
constexpr jkx::setupScrollMP_t outcastHeads{ false, 28, 388, 0 };
constexpr jkx::setupScrollMP_t academyHeads{ true, 47, 194, 0 };
static_assert( outcastHeads.Limit( ) == 22 && academyHeads.Limit( ) == 44 );
static_assert( outcastHeads.Navigate( 0, -1, false, false ) == 0 &&
			   outcastHeads.Navigate( 27, 1, false, false ) == 27 );
static_assert( outcastHeads.Navigate( 25, 1, false, true ) == 27 && outcastHeads.PageFirst( 27 ) == 22 );
static_assert( academyHeads.Navigate( 5, -1, true, false ) == -1 && academyHeads.Navigate( 6, -1, true, false ) == 0 );
static_assert( academyHeads.Navigate( 41, 1, true, false ) == 46 && academyHeads.Navigate( 46, 1, true, false ) == 46 );
static_assert( academyHeads.Navigate( 0, 1, false, true ) == 6 && academyHeads.PageFirst( 6 ) == 1 );
static_assert( jkx::setupScrollMP_t{ true, 47, 194, 44 }.PageFirst( 4 ) == 4 );
static_assert( jkx::setupScrollMP_t{ false, 0, 292, 0, 72 }.Navigate( 0, 1, false, true ) == -1 );
static_assert( outcastHeads.Reveal( 6 ) == 1 && academyHeads.Reveal( 18 ) == 6 );
static_assert( outcastHeads.Thumb( ) == 17 && outcastHeads.Drag( 363 ) == 22 );
static_assert( academyHeads.Drag( 169 ) == 42 && academyHeads.Drag( 230 ) == 44 );
static_assert( academyHeads.Drag( -128 ) == 0 && academyHeads.DrawThumb( 169, true ) == 160 );
static_assert( outcastHeads.Step( 1 ) == -1 && outcastHeads.Step( 15 ) == -1 && outcastHeads.Step( 16 ) == 0 );
static_assert( outcastHeads.Step( 18 ) == 0 && outcastHeads.Step( 34 ) == 6 && outcastHeads.Step( 387 ) == 1 );
static_assert( academyHeads.Step( 1 ) == -6 && academyHeads.Step( 67 ) == 0 && academyHeads.Step( 193 ) == 6 );
static_assert( jkx::SetupHeadHitMP( true, 0, 65, 6, 32 ) == 6 );
static_assert( jkx::SetupHeadHitMP( true, 0, 66, 6, 32 ) == 12 );
static_assert( jkx::SetupHeadHitMP( true, 384, 120, 0, 32 ) == -1 );
} // namespace
