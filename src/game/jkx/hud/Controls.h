// Copyright (C) 2026 JKX
#pragma once
#include "ControlBinding.h"
#include "../jk3/hud/MenuTransition.h"
#include "Quit.h"
#include "Setup.h"
#include "../sp/hud/Storage.h"
#include "../mp/hud/About.h"
#include "../mp/hud/CallVote.h"
#include "../mp/hud/Rules.h"

namespace jkx {
struct storageSlot_t {
	idStr name;
	idStr label;
	idStr date;
	idStr preview;
	idStr stamp;
	idStr location;
	idStr map;
};

struct storagePage_t {
	listCapture_t		  capture;
	bool				  capturing;
	int					  page;
	int					  selection;
	int					  first;
	int					  lastClick;
	int					  lastRow;
	int					  caret;
	bool				  editing;
	bool				  overstrike;
	bool				  confirm;
	bool				  yes;
	idStr				  description;
	idList<storageSlot_t> slots;
	storageSlot_t		  automatic;

	bool Selected( ) const {
		return selection >= 0 && selection < slots.Num( );
	}

	bool Enabled( int row, bool academy ) const {
		return StorageEnabled( row, academy, page == 1, Selected( ), !automatic.name.IsEmpty( ) );
	}

	const char *Prefix( ) const {
		return page == 1 ? "save" : "load";
	}
};

struct controls_t {
	setupPage_t	  setup;
	storagePage_t storage;
	listCapture_t proposalCapture;
	idList<idStr> modNames;
	idList<idStr> modFolders;
	idList<idStr> proposalMaps;
	idList<idStr> proposalMapNames;
	idList<idStr> proposalPlayerNames;
	idList<int>	  proposalPlayers;
	idList<int>	  proposalModes;
	int			  callTab;
	int			  proposalHover;
	bool		  proposalExited;
	int			  proposalRefresh;
	int			  choice[ 4 ];
	int			  first[ 4 ];

	int ProposalCount( ) const {
		return callTab == 1	  ? proposalModes.Num( )
			   : callTab == 2 ? proposalMaps.Num( )
			   : callTab == 3 ? proposalPlayers.Num( )
							  : 0;
	}

	bool ProposalEnabled( int item ) const {
		// OK requires a live feeder selection. Refreshing Kick can remove
		// the selected player while leaving the rest of the roster intact.
		return ProposalControlMP( callTab, item ) &&
			   ( !callTab || item != 5 + 3 * callTab ||
				 ( choice[ callTab ] >= 0 && choice[ callTab ] < ProposalCount( ) ) );
	}

	pausePopup_t	 popup;
	bool JoinVisible( int row ) const;
	int						 joinHover;
	rulesMP_t		 rules;
	const idDict	*page;
	idUserInterface *document;
	int				 quit;
	int				 group;
	mutable idStrList		 labelRoles;
	mutable idStrList		 nextLabelRoles;
	mutable int				 labelGroup		= -1;
	mutable float			 labelScale		= 0;
	mutable float			 labelAspect	= 0;
	mutable float			 labelPixels	= 0;
	mutable float			 labelTextRatio = 0;
	mutable menuTransition_t movementFade{ 0.0f };
	int				 actions[ ControlGroups ][ ControlLimit ];
	int				 row;
	int				 x;
	int				 y;
	bool			 pause;
	bool			 siege;
	bool			 parent;
	bool			 pointer;
	bool			 dragging;
	bool			 waiting;
	bool			 academy;
	bool			 multiplayer;
	idStr			 keys[ ControlSlots ];

	int Count( ) const {
		return group == 8 ? page->GetInt( "joy_count" ) : ControlCount( group, academy, multiplayer );
	}

	static const char *Prefix( int groupIndex ) {
		static const char *const prefixes[ ControlGroups ] = { "row",		"attack", "weapon", "force", "forceAlt",
															   "inventory", "quick",  "other",	"joy" };
		return prefixes[ groupIndex ];
	}

	const char *Slot( int index ) const {
		if ( index >= 0 ) {
			if ( group == 7 ) {
				return index < 2 ? va( "prefs%d", index ) : va( "other%d", index - 2 );
			}
			return va( "%s%d", Prefix( group ), index );
		}
		switch ( index ) {
			case -7:
				return "weapons";
			case -5:
				return "heading";
			case -4:
				return "back";
			case -3:
				return "resume";
			case -2:
				return "status";
			case -1:
				return "movement";
			default:
				return Prefix( ControlTab( index ) );
		}
	}
};

bool OpenPause( );
bool PauseAvailable( int row );
const controls_t *CurrentControls( );
bool ReadSetupOption( int row, float &value );
int SetupChoice( int row );
bool SetupEaxVisible( );
bool SetupVisible( int row );
bool SetupEnabled( int row );
bool ReadSetupSound( int row, float &value );
bool SetSetupSound( int row, float value );
void CampaignControlOptions( idUserInterface &gui );
bool ReadControlOption( const char *command, float &value );
void CloseControls( );
void DrawControls( );
void ControlsCommand( const idCmdArgs &args );
}
