// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/hud/ControlBinding.h"

#include "../../../src/game/jkx/hud/Quit.h"
#include "../../../src/game/jkx/sp/hud/Storage.h"
#include "StorageXL.inl"
static_assert( jkx::InitialControlTab( false ) == 2 && jkx::InitialControlTab( true ) == 0 );
static_assert( jkx::StorageEnabled( 4, true, true, false, false ) &&
			   !jkx::StorageEnabled( 4, true, false, false, true ) );
static_assert( jkx::StorageEnabled( 6, false, false, false, true ) &&
			   !jkx::StorageEnabled( 6, true, false, true, false ) );
static_assert( jkx::StorageEnabled( 6, false, true, true, false ) && jkx::StorageEnabled( 6, true, true, true, true ) &&
			   !jkx::StorageEnabled( 6, true, true, false, true ) );
static_assert( !jkx::StorageEnabled( 5, false, true, false, false ) &&
			   jkx::StorageEnabled( 5, true, false, true, false ) );
static_assert( !jkx::StorageEnabled( 1, false, false, true, true ) &&
			   jkx::StorageEnabled( 8, true, false, false, false ) );
static_assert( jkx::StorageThumb( true, 190, 1, 0 ) == 17 && jkx::StorageThumb( false, 230, 18, 4 ) == 196 );
static_assert( jkx::StorageDoubleClick( false, 1, 1, 299 ) && !jkx::StorageDoubleClick( false, 1, 1, 300 ) );
static_assert( !jkx::StorageDoubleClick( true, 1, 1, 1 ) && !jkx::StorageDoubleClick( false, 0, 1, 1 ) );

#include "../../../src/game/jkx/mp/hud/About.h"
#include "../../../src/game/jkx/mp/hud/CallVote.h"
#include "CallVoteXL.inl"
static_assert( jkx::ProposalControlMP( 0, 4 ) && !jkx::ProposalControlMP( 0, 7 ) && jkx::ProposalControlMP( 1, 8 ) );
static_assert( jkx::ProposalRowMP( 2, 9 ) && !jkx::ProposalControlMP( 2, 9 ) && jkx::ProposalControlMP( 2, 10 ) );
static_assert( !jkx::ProposalControlMP( 3, 11 ) && jkx::ProposalControlMP( 3, 14 ) &&
			   !jkx::ProposalControlMP( 3, 15 ) );
static_assert( jkx::ProposalThumbMP( 85, 120, 0, 0 ) == 102 && jkx::ProposalThumbMP( 97, 108, 5, 12 ) == 172 );

namespace {
constexpr bool CheckArenaPopups( ) {
	using namespace jkx;
	for ( int academy = 0; academy < 2; ++academy ) {
		if ( AboutGameTypeMP( GAME_DM, academy, false, false, false, false ) != 0 ||
			 AboutGameTypeMP( GAME_DM, academy, false, false, true, false ) != 1 ||
			 AboutGameTypeMP( GAME_DM, academy, false, false, false, true ) != 2 ||
			 AboutGameTypeMP( GAME_DUEL, academy, false, true, false, false ) != ( academy ? 4 : 3 ) ||
			 AboutGameTypeMP( GAME_TDM, academy, false, false, false, false ) != 5 + academy ||
			 AboutGameTypeMP( GAME_TDM, academy, true, false, false, false ) != 6 + academy ||
			 AboutGameTypeMP( GAME_CTF, academy, false, false, false, false ) != 7 + academy ||
			 AboutGameTypeMP( GAME_SP, academy, false, false, false, false ) != -1 ) {
			return false;
		}
	}
	return BallotRowMP( -1, 0 ) == -1 && BallotRowMP( 2, 0 ) == -1 && BallotRowMP( -1, -1 ) == 1 &&
		   BallotRowMP( -1, 1 ) == 0 && BallotRowMP( 0, 1 ) == 1 && BallotRowMP( 1, -1 ) == 0;
}

static_assert( CheckArenaPopups( ) );
static_assert( jkx::JoinAvailableMP( false, false, false, 6 ) && jkx::JoinAvailableMP( true, false, false, 8 ) );
static_assert( !jkx::JoinAvailableMP( false, true, false, 6 ) && !jkx::JoinAvailableMP( true, true, false, 8 ) );
static_assert( !jkx::JoinAvailableMP( true, false, true, 8 ) && !jkx::JoinAvailableMP( true, false, false, 6 ) );
static_assert( jkx::MenuEqual( jkx::JoinRequestMP( "duelteam single", true ), "duelteam single" ) );
static_assert( jkx::MenuEqual( jkx::JoinRequestMP( "duelteam double", true ), "duelteam double" ) );
static_assert( jkx::JoinRequestMP( "team blue", false ) && jkx::JoinRequestMP( "team free", true ) );
static_assert( jkx::JoinRequestMP( "team s", false ) && jkx::JoinRequestMP( "team red", true ) );
static_assert( !jkx::JoinRequestMP( "duelteam single", false ) && jkx::JoinRequestMP( "duelteam double", true ) );
static_assert( !jkx::JoinRequestMP( "team red;quit", true ) && !jkx::JoinRequestMP( "team", false ) );
constexpr bool CheckClassicExit( ) {
	using namespace jkx;
	for ( int phase = 0; phase <= 4; ++phase ) {
		for ( int row = -1; row <= 12; ++row ) {
			const leaveAction_t sp = QuitAction( row, phase );
			const leaveAction_t mp = LeaveAction( row, phase, true );
			if ( ( sp == leaveAction_t::QUIT ) != ( phase == 4 && row == 5 ) ||
				 ( sp == leaveAction_t::DISCONNECT ) != ( phase == 2 && row == 3 ) ||
				 ( mp == leaveAction_t::DISCONNECT ) != ( phase == 2 && row == 4 ) ||
				 ( mp == leaveAction_t::RESTART ) != ( phase == 3 && row == 7 ) ||
				 ( mp == leaveAction_t::QUIT ) != ( phase == 4 && row == 10 ) ||
				 LeaveAction( row, phase, false ) == leaveAction_t::RESTART ) {
				return false;
			}
			if ( mp == leaveAction_t::CONFIRM ) {
				const int next = QuitPhase( row, true );
				if ( LeaveAction( QuitCancel( next, true ), next, true ) != leaveAction_t::BACK ) {
					return false;
				}
			}
			if ( sp == leaveAction_t::CONFIRM ) {
				const int next = QuitPhase( row, false );
				if ( QuitAction( QuitCancel( next, false ), next ) != leaveAction_t::BACK ) {
					return false;
				}
			}
		}
	}
	return LeaveAction( 1, 1, false ) == leaveAction_t::NONE && StepLeave( 0, 1, 1, false ) == 2 &&
		   StepLeave( 0, 1, 1, true ) == 1 && StepLeave( 7, -1, 3, false ) == 8 &&
		   QuitAction( 6, 2 ) == leaveAction_t::NONE;
}

static_assert( CheckClassicExit( ) );
constexpr bool MovementBindings( ) {
	constexpr const char *names[] = { "_forward",  "_back",		 "_left",	"_right",  "_speed",
									  "_moveLeft", "_moveRight", "_strafe", "_moveUp", "_moveDown" };
	static_assert( jkx::ControlRows == 10 );
	for ( int i = 0; i < jkx::ControlRows; ++i ) {
		if ( jkx::ControlRow( jkx::ControlRetail( i ) ) != i ||
			 !jkx::MenuEqual( jkx::ControlCommand( i ), names[ i ] ) ) {
			return false;
		}
	}
	return jkx::ControlRow( "+moveLEFT" ) == 5 && jkx::ControlRow( "+attack" ) == 10 &&
		   jkx::ControlRow( nullptr ) == -1 && !jkx::ControlCommand( -1 ) && !jkx::ControlRetail( jkx::ControlSlots );
}

constexpr bool CombatBindings( ) {
	using namespace jkx;
	static_assert( ControlSlots == 79 );
	for ( int i = ControlRows; i < 36; ++i ) {
		if ( ControlRow( ControlRetail( i ) ) != i || ( !ControlCommand( i ) && i != 22 ) ) {
			return false;
		}
		if ( i >= 23 && !MenuEqual( ControlRetail( i ), ControlCommand( i ) ) ) {
			return false;
		}
	}
	return MenuEqual( ControlCommand( ControlRow( "+attack" ) ), "_attack" ) &&
		   MenuEqual( ControlCommand( ControlRow( "+altattack" ) ), "_zoom" ) &&
		   MenuEqual( ControlCommand( ControlRow( "+button2" ) ), "_useItem" ) &&
		   MenuEqual( ControlCommand( ControlRow( "+use" ) ), "_use" ) &&
		   MenuEqual( ControlCommand( ControlRow( "cg_thirdperson !" ) ), "toggle pm_thirdPerson" ) &&
		   ControlRow( "exitview" ) == 22 && !ControlCommand( 22 ) && ControlRow( "weapon 1" ) == 23 &&
		   ControlRow( "weapon 10" ) == 32 && ControlRow( "weapon 13" ) == 33 && ControlRow( "weapon 11" ) == -1 &&
		   ControlRow( "weapnext" ) == 34 && ControlRow( "weapprev" ) == 35;
}

static_assert( CombatBindings( ) );

constexpr bool ExtraBindings( int begin, int end ) {
	using namespace jkx;
	for ( int i = begin; i < end; ++i ) {
		if ( ControlRow( ControlRetail( i ) ) != i || !ControlCommand( i ) ) {
			return false;
		}
	}
	return true;
}

static_assert( ExtraBindings( 36, 54 ) );
static_assert( ExtraBindings( 54, 68 ) );
static_assert( ExtraBindings( 68, jkx::ControlSlots ) );

constexpr bool ControlMapsTo( const char *retail, const char *native ) {
	return jkx::MenuEqual( jkx::ControlCommand( jkx::ControlRow( retail ) ), native );
}

static_assert( ControlMapsTo( "+useforce", "_force" ) && ControlMapsTo( "+force_grip", "_forceGrip" ) );
static_assert( ControlMapsTo( "+force_lightning", "_forceLightning" ) &&
			   ControlMapsTo( "+force_drain", "_forceDrain" ) );
static_assert( ControlMapsTo( "force_healother", "force_healother" ) &&
			   ControlMapsTo( "force_forcepowerother", "force_forcepowerother" ) );
static_assert( ControlMapsTo( "force_sight", "force_sight" ) && ControlMapsTo( "force_seeing", "force_seeing" ) );
static_assert( ControlMapsTo( "use_field", "use_shield" ) && ControlMapsTo( "use_seeker", "use_seeker" ) );
static_assert( ControlMapsTo( "datapad", "_impulse19" ) && ControlMapsTo( "zoom", "zoom" ) );
static_assert( ControlMapsTo( "save quik*", "savegame quick" ) && ControlMapsTo( "save quick", "savegame quick" ) );
static_assert( ControlMapsTo( "load quik", "loadgame quick" ) && ControlMapsTo( "load quick", "loadgame quick" ) );
static_assert( ControlMapsTo( "uimenu ingamesavemenu", "uimenu ingamesavemenu" ) &&
			   ControlMapsTo( "uimenu ingameloadmenu", "uimenu ingameloadmenu" ) );
static_assert( ControlMapsTo( "messagemode2", "clientMessageMode 1" ) && ControlMapsTo( "+scores", "_showScores" ) );
static_assert( ControlMapsTo( "automap_toggle", "toggle cg_drawRadar" ) );

constexpr bool ControlLayout( bool academy, bool multiplayer, int force, int second, int items, int quick, int other ) {
	using namespace jkx;
	const int counts[] = { force, second, items, quick, other + 2, !academy && !multiplayer ? 9 : 8 };
	int		  last	   = 2;
	for ( int group = 3; group < ControlGroups; ++group ) {
		if ( ControlTab( -5 - group ) != group || ControlCount( group, academy, multiplayer ) != counts[ group - 3 ] ) {
			return false;
		}
		if ( counts[ group - 3 ] ) {
			if ( StepControlTab( last, 1, academy, multiplayer ) != group ||
				 StepControlTab( group, -1, academy, multiplayer ) != last ) {
				return false;
			}
			last = group;
		}
	}
	return StepControlTab( last, 1, academy, multiplayer ) == 0 &&
		   StepControlTab( 0, -1, academy, multiplayer ) == last &&
		   StepControlTab( last, 0, academy, multiplayer ) == last;
}

static_assert( ControlLayout( false, false, 10, 0, 8, 5, 0 ) );
static_assert( ControlLayout( false, true, 7, 10, 7, 0, 5 ) );
static_assert( ControlLayout( true, false, 15, 0, 0, 5, 1 ) );
static_assert( ControlLayout( true, true, 7, 10, 0, 0, 12 ) );
static_assert( jkx::ControlPreference( 7, 0 ) && jkx::ControlPreference( 7, 1 ) && !jkx::ControlPreference( 7, 2 ) );
static_assert( jkx::ControlPreference( 8, 7 ) && !jkx::ControlPreference( 8, -1 ) );
static_assert( jkx::ControlFraction( -1, 0, 10 ) == 0 && jkx::ControlFraction( 16, 2, 30 ) == .5f &&
			   jkx::ControlFraction( 35, 2, 30 ) == 1 );
static_assert( jkx::ControlFraction( 6, 6, 6 ) == 0 && jkx::ControlTrack( true ) == 96 &&
			   jkx::ControlTrack( false ) == 128 );

constexpr bool CheckSliderCapture( bool multiplayer ) {
	bool		dragging = false;
	const float end		 = jkx::ControlTrack( multiplayer );
	const float bottom	 = multiplayer ? 18 : 14;
	if ( jkx::ControlSliderHit( end, 2, 1, multiplayer, false, dragging ) ||
		 jkx::ControlSliderHit( end + 6, 2, 1, multiplayer, true, dragging ) ||
		 jkx::ControlSliderHit( end, bottom, 1, multiplayer, true, dragging ) || dragging ) {
		return false;
	}
	if ( !jkx::ControlSliderHit( end / 2, 2, 1, multiplayer, true, dragging ) || dragging ||
		 !jkx::ControlSliderHit( end / 2, 2, .5f, multiplayer, false, dragging ) || dragging ) {
		return false;
	}
	return jkx::ControlSliderHit( end + 5, bottom - 1, 1, multiplayer, true, dragging ) && dragging &&
		   jkx::ControlSliderHit( -100, 100, 1, multiplayer, false, dragging );
}

static_assert( CheckSliderCapture( false ) && CheckSliderCapture( true ) );
static_assert( !jkx::ControlPitch( .022f, 0 ) && jkx::ControlPitch( .022f, 1 ) && jkx::ControlPitch( -.022f, 2 ) &&
			   !jkx::ControlPitch( -.022f, 3 ) );
static_assert( jkx::ControlPitchValue( true, 0 ) == -.022f && jkx::ControlPitchValue( false, 1 ) == -.022f &&
			   jkx::ControlPitchValue( false, 2 ) == .022f && jkx::ControlPitchValue( true, 3 ) == .022f );
static_assert( jkx::PauseRow( 5, false, false, false ) == 5 && jkx::PauseRow( 6, true, false, false ) == -1 );
static_assert( jkx::PauseRow( 2, false, true, false ) == 2 && jkx::PauseRow( 2, true, true, false ) == 3 &&
			   jkx::PauseRow( 3, true, true, false ) == 2 && jkx::PauseRow( 4, true, true, true ) == 4 );
static_assert( jkx::PauseRow( 1, true, true, true ) == 9 && jkx::PauseRow( 2, true, true, true ) == 10 &&
			   jkx::PauseRow( 3, true, true, true ) == 11 && jkx::PauseRow( 9, true, true, true ) == -1 );
static_assert( jkx::ControlChoice( 0, true, true ) == 2 && jkx::ControlChoice( 0, false, true ) == 1 &&
			   jkx::ControlChoice( 2, false, false ) == 0 );
static_assert( jkx::ControlTab( -1 ) == 0 && jkx::ControlTab( -6 ) == 1 && jkx::ControlTab( -7 ) == 2 );
static_assert( jkx::ControlTab( -2 ) < 0 && jkx::ControlTab( 0 ) < 0 );
static_assert( jkx::StepControl( 0, -1, jkx::ControlCount( 1, true, true ) ) == 10 );
static_assert( jkx::StepControl( 7, 1, jkx::ControlCount( 1, false, true ) ) == 0 );
static_assert( jkx::StepControl( 0, -1, jkx::ControlCount( 2, true, false ) ) == 12 );
static_assert( jkx::StepControl( 11, 1, jkx::ControlCount( 2, false, false ) ) == 0 );

constexpr bool CaptureMovementBinding( ) {
	using key	 = jkx::controlKey_t;
	using result = jkx::controlAction_t;
	using jkx::ControlBinding;
	return ControlBinding( false, key::CLICK, false ) == result::SKIP &&
		   ControlBinding( false, key::CLICK ) == result::CAPTURE &&
		   ControlBinding( false, key::ENTER, false ) == result::CAPTURE &&
		   ControlBinding( false, key::BACKSPACE ) == result::SKIP &&
		   ControlBinding( true, key::ENTER, true, false ) == result::SKIP &&
		   ControlBinding( true, key::CHARACTER ) == result::SKIP &&
		   ControlBinding( true, key::CONSOLE ) == result::SKIP && ControlBinding( true, key::ESC ) == result::CANCEL &&
		   ControlBinding( true, key::BACKSPACE ) == result::CLEAR &&
		   ControlBinding( true, key::DEL ) == result::BIND &&
		   ControlBinding( true, key::CLICK, false ) == result::BIND &&
		   ControlBinding( true, key::ENTER ) == result::BIND && ControlBinding( true, key::OTHER ) == result::BIND;
}

static_assert( MovementBindings( ) && CaptureMovementBinding( ) );

constexpr bool CheckControlPair( ) {
	jkx::controlPair_t pair;
	if ( pair.Replace( 12 ) ) {
		return false;
	}
	pair.Add( 12 );
	if ( pair.Replace( 98 ) ) {
		return false;
	}
	pair.Add( 98 );
	pair.Add( 101 );
	return pair.count == 2 && pair.keys[ 0 ] == 12 && pair.keys[ 1 ] == 98 && !pair.Replace( 12 ) &&
		   !pair.Replace( 98 ) && pair.Replace( 101 );
}

static_assert( CheckControlPair( ) );
static_assert( jkx::ControlKeyLetter( 'w', false ) == 'W' && jkx::ControlKeyLetter( 'w', true ) == 'w' &&
			   jkx::ControlKeyLetter( char( 0xc3 ), false ) == char( 0xc3 ) );
static_assert( jkx::StepControl( -1, 1 ) == 0 && jkx::StepControl( -1, -1 ) == 9 );
static_assert( jkx::StepControl( 9, 1 ) == 0 && jkx::StepControl( 0, -1 ) == 9 && jkx::StepControl( 5, 0 ) == 5 );
static_assert( jkx::ControlInactive( false, true, false ) && !jkx::ControlInactive( true, true, false ) );
static_assert( !jkx::ControlInactive( false, true, true ) && !jkx::ControlInactive( false, false, false ) );
} // namespace

#include "../../../src/game/jkx/hud/Setup.h"

struct setupVideoWrites_t {
	int	 count;
	int	 width;
	int	 height;
	int	 customWidth;
	int	 customHeight;
	int	 mode;
	int	 fullscreen;
	bool nearest;

	static constexpr bool Equal( const char *a, const char *b ) {
		while ( *a && *a == *b ) {
			++a;
			++b;
		}
		return *a == *b;
	}

	constexpr void SetCVarInteger( const char *key, int value ) {
		++count;
		if ( Equal( key, "r_windowWidth" ) ) {
			width = value;
		} else if ( Equal( key, "r_windowHeight" ) ) {
			height = value;
		} else if ( Equal( key, "r_mode" ) ) {
			mode = value;
		} else if ( Equal( key, "r_customWidth" ) ) {
			customWidth = value;
		} else if ( Equal( key, "r_customHeight" ) ) {
			customHeight = value;
		}
	}

	constexpr void SetCVarBool( const char *key, bool value ) {
		++count;
		if ( Equal( key, "r_fullscreen" ) ) {
			fullscreen = value ? 1 : -1;
		}
	}

	constexpr void SetCVarString( const char *key, const char *value ) {
		++count;
		nearest = Equal( key, "image_filter" ) && Equal( value, "GL_LINEAR_MIPMAP_NEAREST" );
	}
};

static constexpr bool CheckVideoCommit( bool academy, bool multiplayer ) {
	jkx::setupPage_t page			= { };
	page.original					= { 4, -1, 0, 0, 0, 3840, 2160 };
	page.video						= page.original;
	page.page						= 1;
	page.video.mode					= jkx::NextVideoMode( 4, academy, 1 );
	page.video.filter				= 1;
	page.modified					= page.video.Changed( page.original );
	const jkx::videoDraft_t pending = page.video;
	setupVideoWrites_t		writes	= { };
	if ( !page.Defer( jkx::setupRoute_t::TAB, 1, true, false ) ) {
		return false;
	}
	page.TakeDeferred( multiplayer );
	if ( page.video.Apply( page.original, &writes ) || writes.count ) {
		return false;
	}
	if ( !pending.Apply( page.original, &writes ) || writes.count != 3 || !writes.nearest ||
		 writes.width != ( academy ? 1024 : 960 ) || writes.height != ( academy ? 768 : 720 ) ) {
		return false;
	}
	writes				  = { };
	page.video.fullscreen = 1;
	return page.video.Apply( page.original, &writes ) && writes.count == 4 && writes.fullscreen == 1 &&
		   writes.mode == -1 && writes.customWidth == 3840 && writes.customHeight == 2160;
}

static_assert( CheckVideoCommit( false, false ) && CheckVideoCommit( false, true ) );
static_assert( CheckVideoCommit( true, false ) && CheckVideoCommit( true, true ) );

static_assert( jkx::CharacterVoice( "sound/jk2/chars/kyle/02kyk004" ) );
static_assert( jkx::CharacterVoice( "sound/jk3/chars/jaden_fmle/misc/hint1" ) );
static_assert( jkx::CharacterVoice( "sound/jkx/chars/worker1/misc/anger1" ) );
static_assert( !jkx::CharacterVoice( "sound/vo/chars/test" ) && !jkx::CharacterVoice( "sound/jk3/chr_d/luke" ) );
static_assert( !jkx::CharacterVoice( "sound/" ) && !jkx::CharacterVoice( "sound/jk2/chars2/npc" ) );
static_assert( jkx::VoiceBank( 1 )[ 4 ] == 'f' && jkx::VoiceBank( 2 )[ 4 ] == 'd' && jkx::VoiceBank( 3 )[ 4 ] == 'e' );

static constexpr bool CheckSetupPages( ) {
	jkx::setupPage_t s = { };
	s.page			   = 1;
	if ( s.Visible( 28, true, true ) || s.Visible( 18, true, false ) || s.Visible( 27, false, true ) ) {
		return false;
	}
	s.modified = true;
	s.video.Preset( 0 );
	if ( !s.Visible( 28, true, true ) || s.video.mode != 4 || s.video.picmip != 0 ) {
		return false;
	}
	s.video.Preset( 3 );
	s.video.Preset( 4 );
	if ( s.video.filter != 1 || s.video.mode != 3 || s.video.picmip != 3 ) {
		return false;
	}
	s.page = 3;
	if ( s.Visible( 8, false, true ) || !s.Visible( 8, false, false ) || !s.Visible( 8, true, true ) ) {
		return false;
	}
	s.page = 5;
	if ( s.Visible( 13, true, false ) || !s.Visible( 13, true, true ) ) {
		return false;
	}
	s.page = 6;
	return s.Visible( 33, false, true ) && !s.Visible( 15, false, true ) && jkx::SetupMode( 2400, 600 ) == 12 &&
		   jkx::SetupMode( 3840, 2160 ) == -1;
}

static_assert( CheckSetupPages( ) );

static constexpr bool CheckModList( ) {
	jkx::setupPage_t s = { };
	s.page			   = 1;
	if ( s.Visible( jkx::SetupModsTab, false, false ) || s.Visible( jkx::SetupModsTab, true, true ) ||
		 !s.Visible( jkx::SetupModsTab, true, false ) || s.Visible( jkx::SetupModsLoad, true, false ) ) {
		return false;
	}
	s.page	   = jkx::SetupModsPage;
	s.modCount = 14;
	s.SelectMod( 3 );
	s.ScrollMods( 20 );
	if ( s.modFirst != 4 || s.modSelected != 3 ) {
		return false;
	}
	s.SelectMod( 9 );
	s.SelectMod( 10 );
	s.ScrollMods( -5 );
	return s.modSelected == 13 && s.modFirst == 0 && s.Visible( jkx::SetupModsLoad, true, false ) &&
		   !s.Visible( 6, true, false );
}

static_assert( CheckModList( ) );

static constexpr bool CheckSetupDeferred( ) {
	jkx::setupPage_t s = { };
	s.page			   = 1;
	using Route		   = jkx::setupRoute_t;
	if ( s.Defer( Route::TAB, 2, true, false ) ) {
		return false;
	}
	s.modified = true;
	if ( !s.Visible( 28, false, false ) || s.Defer( Route::BACK, -1, false, false ) ||
		 !s.Defer( Route::TAB, 3, true, true ) || s.Visible( 0, true, false ) ||
		 s.Defer( Route::BACK, -1, true, false ) ) {
		return false;
	}
	const jkx::setupTail_t tail = s.TakeDeferred( true );
	if ( tail.route != Route::TAB || !tail.afterCue || tail.row != 3 || s.modified ||
		 s.TakeDeferred( true ).route != Route::NONE ) {
		return false;
	}
	s.modified	 = true;
	s.video.mode = 4;
	return s.Defer( Route::PAUSE, 2, true, false ) && s.TakeDeferred( false ).route == Route::NONE && s.page == 1 &&
		   s.video.mode == s.original.mode && !s.modified;
}

static_assert( CheckSetupDeferred( ) );
static_assert( jkx::SetupPredicate( 0, 1, 0 ) && !jkx::SetupPredicate( 0, 0, 1 ) );
static_assert( !jkx::SetupPredicate( 1, 1, 0 ) && jkx::SetupPredicate( 1, 0, 1 ) );
static_assert( !jkx::SetupPredicate( -1, 1, 0 ) && jkx::SetupPredicate( 64, 0, 2 ) );

static constexpr bool CheckSecondarySetup( ) {
	jkx::setupPage_t s = { };
	s.page			   = 2;
	if ( !s.Visible( 27, false, true ) || s.Visible( 27, true, true ) || s.Visible( 38, true, true ) ||
		 !s.Visible( 42, true, false ) ) {
		return false;
	}
	s.page = 4;
	if ( s.Visible( 47, true, false ) || !s.Visible( 47, false, false ) || s.Visible( 54, false, true ) ||
		 s.Visible( 60, true, false ) ) {
		return false;
	}
	s.language = 3;
	s.censored = true;
	return s.Visible( 54, true, true ) && !s.Visible( 54, true, false ) && !s.Visible( 49, false, false ) &&
		   s.Visible( 55, true, true ) && !s.Visible( 55, false, true ) && s.Visible( 58, false, true );
}

static_assert( CheckSecondarySetup( ) );

static constexpr int setupTestOrder[] = { 19, -1, 8, 31, 20 };
static_assert( jkx::SetupFocusStep( setupTestOrder, 5, 0, 1 ) == 4 &&
			   jkx::SetupFocusStep( setupTestOrder, 5, 2, -1 ) == 3 &&
			   jkx::SetupFocusStep( setupTestOrder, 5, -1, 1 ) == 2 &&
			   jkx::SetupFocusStep( setupTestOrder, 5, 3, 1 ) == 2 );
static_assert( jkx::MultiPointerStep( true, true, false, false ) == -1 &&
			   jkx::MultiPointerStep( false, true, false, false ) == 1 &&
			   jkx::MultiPointerStep( false, false, true, false ) == 0 &&
			   jkx::MultiPointerStep( true, false, false, true ) == -1 );
static_assert( jkx::StepMulti( -1, 1, 3 ) == 1 && jkx::StepMulti( -1, -1, 3 ) == 2 &&
			   jkx::StepMulti( -1, 1, 0 ) == -1 );

static_assert( jkx::DriverRows( false, 280 ) == 14 && jkx::DriverRows( true, 280 ) == 22 );
static_assert( jkx::DriverRows( false, 59 ) == 0 && jkx::DriverRows( true, 44 ) == 0 );

static constexpr bool DriverPopupInput( ) {
	jkx::setupPage_t state = { };
	state.driver		   = true;
	if ( state.DriverDone( false, false, true ) || !state.DriverDone( true, true, false ) ) {
		return false;
	}
	state.driverFocus = true;
	return state.DriverDone( false, false, true ) && !state.DriverDone( true, false, false );
}

static_assert( DriverPopupInput( ) );
