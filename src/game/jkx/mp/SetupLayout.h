// Copyright (C) 2026 JKX
#pragma once

#include "PlayerSetup.h"
#include "../jk3/hud/MenuTransition.h"
#include "NameField.h"
#include "../jk3/CharacterMenu.h"

class idUserInterface;

namespace jkx {
struct playerSetupMP_t {
	mutable idUserInterface	   *document = NULL;
	mutable int					layers	 = 0;
	mutable setupAppearanceMP_t appearance;
	characterMenuJK3_t			 character;
	idStr						 characterButton;
	mutable menuItemTransition_t characterRect;
	nameFieldMP_t				name;
	const idDict			   *page	   = NULL;
	int							focus	   = -1;
	int							hover	   = -1;
	int							skin	   = 0;
	int							selected   = 0;
	int							headCursor = 0;
	int							first	   = 0;
	bool						dragging   = false;
	listCapture_t				repeat;

	setupScrollMP_t Scroll( bool academy, const idVec4 &rect ) const {
		return { academy, heads.Num( ), int( academy ? rect.w : rect.z ), first };
	}

	setupScrollMP_t CharacterScroll( int list ) const {
		const char *const items[] = { "headlistbox", "torsolistbox", "lowerlistbox", "colorbox" };
		const idStr		  item	  = items[ list ];
		return { false, character.count[ list ], int( Rect( item ).z ), character.first[ list ],
				 Max( 1, page->GetInt( item + "_elementwidth", list == 3 ? "32" : "72" ) ) };
	}

	idList<int> heads;

	idStr Key( int row ) const {
		return row < 0 ? "" : page->GetString( va( "item%d", row ) );
	}

	idVec4 Rect( const idStr &item ) const {
		return page->GetVec4( item + "_rect" );
	}

	const char *Head( int index, bool icon ) const {
		return index >= 0 && index < heads.Num( )
				   ? page->GetString( va( icon ? "head%d_icon" : "head%d", heads[ index ] ) )
				   : "";
	}

	setupActionMP_t Action( const idStr &item ) const {
		// uiScript setForce names the destination. Item names still drive
		// controls that use owner draws instead of a team command.
		const char *team = page->GetString( item + "_setforce" );
		if ( *team ) {
			const char *const teams[] = { "none", "free", "red", "blue", "s" };
			for ( int i = 0; i < 5; ++i ) {
				if ( !idStr::Icmp( team, teams[ i ] ) ) {
					return static_cast<setupActionMP_t>( int( setupActionMP_t::APPLY ) + i );
				}
			}
			return setupActionMP_t::NONE;
		}
		static const char *names[] = {
			"",		   "applycurrent", "applyjoin", "applyred",	   "applyblue", "applyspectate", "configforcebutton",
			"setside", "jedinonjedi",  "saber",		"effectfield", "setcolor",	"headlist",		 "namefield",
			"custom" };
		const char *name = page->GetString( item + "_name" );
		for ( int i = 1; i < int( sizeof( names ) / sizeof( names[ 0 ] ) ); ++i ) {
			if ( !idStr::Icmp( name, names[ i ] ) ) {
				return static_cast<setupActionMP_t>( i );
			}
		}
		return page->FindKey( item + "_action_model" ) || page->FindKey( item + "_action_head" )
				   ? setupActionMP_t::MODEL
				   : setupActionMP_t::NONE;
	}

	bool Visible( const forceMenu_t &menu, const idStr &item ) const;
	bool Enabled( const forceMenu_t &menu, const idStr &item ) const;
	bool Active( const forceMenu_t &menu, const idStr &item ) const;
};

const playerSetupMP_t *CurrentPlayerSetupMP( );
} // namespace jkx
