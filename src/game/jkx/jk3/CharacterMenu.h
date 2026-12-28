// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// ingame_player2 has a draft separate from userinfo. The three body
// tabs share a rectangle but retain independent list positions.
struct characterMenuJK3MP_t {
	const idDict *profile = NULL;
	idStr		  family;
	int			  species		= 0;
	int			  tab			= 0;
	int			  selected[ 4 ] = { };
	int			  first[ 4 ]	= { };
	int			  count[ 4 ]	= { };
	int			  capture		= -1;
	idVec3		  color			= vec3_origin;

	static const char *Group( int list ) {
		static const char *const groups[] = { "head", "torso", "lower", "tint" };
		return groups[ list ];
	}

	static int List( const idStr &item ) {
		return !item.Icmp( "colorbox" )		  ? 3
			   : !item.Icmp( "headlistbox" )  ? 0
			   : !item.Icmp( "torsolistbox" ) ? 1
			   : !item.Icmp( "lowerlistbox" ) ? 2
											  : -1;
	}

	static int Tab( const idStr &item ) {
		return !item.Icmp( "headbut" ) ? 0 : !item.Icmp( "torsobut" ) ? 1 : !item.Icmp( "legsbut" ) ? 2 : -1;
	}

	const char *Choice( int list, int index ) const {
		return profile->GetString( va( "%s_%d", Group( list ), index ) );
	}

	idStr Parts( const char *separator ) const {
		idStr parts = Choice( 0, selected[ 0 ] );
		parts += separator;
		parts += Choice( 1, selected[ 1 ] );
		parts += separator;
		parts += Choice( 2, selected[ 2 ] );
		return parts;
	}

	idStr Skin( ) const {
		return "jk3/" + family + "/" + Parts( "_" );
	}

	bool Visible( const idStr &item, const idStr &focus, bool visible ) const {
		const int list = List( item );
		if ( list >= 0 ) {
			return list == 3 || list == tab;
		}
		if ( !item.Icmp( "backButton" ) ) {
			return !focus.Icmp( "backmenu_button" );
		}
		if ( !item.Icmp( "applyjoinButton" ) ) {
			return !focus.Icmp( "applycurrent" );
		}
		if ( item.Find( "_glow" ) >= 0 ) {
			return !item.Icmp( focus + "_glow" );
		}
		return visible;
	}

	bool SelectSpecies( const idDict &page, int index, const idStr &request );
};
}
