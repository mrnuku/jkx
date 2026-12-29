// Copyright (C) 2026 JKX
#include "Team.h"

// Raven's columns count visible characters. Preserve colour sequences and
// whole UTF-8 glyphs at the two games' different column limits.
static int TeamColumnMP( idStr &text, bool academy, bool location ) {
	if ( location && academy && !text.IsEmpty( ) && text[ 0 ] == '@' ) {
		// CG_GetLocationString takes a qualified key, unlike a cp message.
		const char *label = jkxClassicMatchHud::LocalizedTokenMP( NULL, text.c_str( ) + 1 );
		if ( label ) {
			text = label;
		}
	}
	const int	limit  = jkx::TeamColumnLimitMP( academy, location );
	const char *cursor = text.c_str( );
	const char *end	   = cursor + text.Length( );
	int			width  = 0;
	while ( cursor < end && width < limit ) {
		const int escape = idStr::ColorEscapeLength( cursor );
		if ( escape ) {
			cursor += escape;
		} else {
			ArenaLetterMP( cursor, end );
			width++;
		}
	}
	text.CapLength( int( cursor - text.c_str( ) ) );
	return width;
}

static const idMaterial *TeamWeaponMP( idPlayer &actor, int slot, bool academy ) {
	const char *path = NULL;
	if ( academy ) {
		const jkx::arenaItemDef_t *item = jkx::FindWeaponForSlotMP( slot, true );
		const char				  *icon = item ? jkx::PickupIconJK3MP( item->index[ 1 ] ) : NULL;
		if ( icon ) {
			path = va( "jk3/classic/%s", icon );
		}
	} else if ( slot >= 0 && slot < MAX_WEAPONS ) {
		const idDeclEntityDef *weapon = actor.GetWeaponDef( slot );
		if ( weapon ) {
			path = jkxClassicHud::WeaponHudIcon( weapon->dict );
		}
	}
	const idMaterial *icon = path && *path ? declManager->FindMaterial( path, false ) : NULL;
	return icon ? icon : declManager->FindMaterial( academy ? "jk3/classic/defer" : "jk2/classic/defer", false );
}

static idUserInterface *TeamDocumentMP( const char *phase, float top ) {
	idUserInterface *doc = jkx::StatusDocument( jkx::STATUS_TEAM );
	if ( doc ) {
		doc->SetStateString( "phase", phase );
		doc->SetStateBool( "academy", MatchAcademyMP( ) );
		doc->SetStateFloat( "top", top );
	}
	return doc;
}

static int TeamPowerupsMP( idUserInterface &doc, const idStr &key, const idPlayer &actor, bool academy, bool alive ) {
	static_assert( jkx::powerIcons::pickupCount == 6 );
	if ( !actor.IsType( jkxMultiplayerPlayer::Type ) ) {
		return 0;
	}
	const bool current = !gameLocal.isClient || actor.snapshotSequence == gameLocal.GetLocalPlayer( )->snapshotSequence;
	const jkxMultiplayerPlayer &arena = static_cast<const jkxMultiplayerPlayer &>( actor );
	rvGameState				   *state = gameLocal.mpGame.GetGameState( );
	rvCTFGameState *ctf = gameLocal.IsFlagGameType( ) && state && state->IsType( rvCTFGameState::GetClassType( ) )
							  ? static_cast<rvCTFGameState *>( state )
							  : NULL;
	const bool		red =
		ctf && ctf->GetFlagState( TEAM_MARINE ) == FS_TAKEN && ctf->GetFlagCarrier( TEAM_MARINE ) == actor.entityNumber;
	const bool blue =
		ctf && ctf->GetFlagState( TEAM_STROGG ) == FS_TAKEN && ctf->GetFlagCarrier( TEAM_STROGG ) == actor.entityNumber;
	// ClassicTeamInfoMP already rejects stale reports outside the current
	// snapshot. Timed pickup changes also arrive by reliable entity event.
	const int mask =
		jkx::TeamPowerMaskMP( jkx::powerupIconsMP_t( arena ).mask, current, ctf != NULL, red, blue, alive );
	int count = 0;
	for ( int i = 0; i < jkx::powerIcons::pickupCount; i++ ) {
		if ( !( mask & ( 1 << i ) ) ) {
			continue;
		}
		const idMaterial *icon = declManager->FindMaterial(
			va( "%s/classic/mpi_%s", academy ? "jk3" : "jk2", jkx::powerIcons::pickups[ i ] ), false );
		if ( icon ) {
			MatchIconMP( doc, va( "%spower%d", key.c_str( ), count++ ), icon );
		}
	}
	return count;
}

// JK2 CG_DrawTeamOverlay and the restored OpenJK Academy upper-right call.
// The Academy release had disabled this call. Keep the existing JKX overlay.
static float DrawTeamOverlayMP( idPlayer &view, idUserInterface &, float top ) {
	if ( !jkx::ShowTeamOverlayMP( cg_drawTeamOverlay.GetInteger( ), view.spectating,
								  view.team == TEAM_MARINE || view.team == TEAM_STROGG ) ) {
		return top;
	}
	const bool academy = MatchAcademyMP( );

	struct row_t {
		idPlayer		 *actor;
		mpTeamInfoEntry_t info;
		idStr			  name;
		idStr			  location;
	};

	row_t rows[ jkx::overlayRowsMP ];
	int	  count = 0;
	int	  names = 0;
	// Both TeamplayInfoMessage implementations sort a temporary rank list,
	// then actually emit the first eight members in client slot order.
	for ( int slot = 0; slot < gameLocal.numClients && count < jkx::overlayRowsMP; slot++ ) {
		idPlayer *actor = MatchPlayerMP( slot );
		row_t	 &row	= rows[ count ];
		if ( !actor || actor->team != view.team || actor->IsFakeClient( ) || !actor->GetUserInfo( ) ||
			 !gameLocal.mpGame.ClassicTeamInfoMP( *actor, row.info, row.location ) ) {
			continue;
		}
		row.actor = actor;
		row.name  = actor->GetUserInfo( )->GetString( "ui_name" );
		names	  = Max( names, TeamColumnMP( row.name, academy, false ) );
		TeamColumnMP( row.location, academy, true );
		count++;
	}
	if ( !count ) {
		return top;
	}
	int	  locations = 0;
	idStr landmark;
	for ( int i = 0; gameLocal.mpGame.ClassicTeamLocationMP( i, landmark ); i++ ) {
		locations = Max( locations, TeamColumnMP( landmark, academy, true ) );
		if ( locations == jkx::TeamColumnLimitMP( academy, true ) ) {
			break;
		}
	}
	const int		  columns = jkx::TeamOverlayColumnsMP( names, locations );
	const float		  height  = TextScaleMP( 8 );
	const float		  cell	  = Min( height * TextAspectMP( ), 640.f / columns );
	const float		  left	  = 640 - cell * columns;
	idUserInterface	 *doc	  = TeamDocumentMP( "overlay", top );
	if ( !doc ) {
		return top + count * height;
	}
	static_assert( jkx::overlayRowsMP == 8 );
	doc->SetStateInt( "rows", count );
	doc->SetStateInt( "names", names );
	doc->SetStateInt( "locations", locations );
	doc->SetStateFloat( "cell", cell );
	doc->SetStateFloat( "left", left );
	doc->SetStateFloat( "step", height );
	doc->SetStateBool( "red", RedTeam( view.team ) );
	for ( int i = 0; i < count; i++ ) {
		const row_t &row = rows[ i ];
		const idStr	 key = va( "mate%d_", i );
		PublishNameRunsMP( *doc, key + "player", row.name );
		if ( locations ) {
			const char *place =
				row.location.IsEmpty( ) ? common->GetLocalizedString( "#str_107186" ) : row.location.c_str( );
			PublishNameRunsMP( *doc, key + "location", place );
		}
		const idVec4 color = jkxClassicMatchHud::ColorForHealth( row.info.health, row.info.armor );
		doc->SetStateFloat( key + "R", color.x );
		doc->SetStateFloat( key + "G", color.y );
		doc->SetStateFloat( key + "B", color.z );
		doc->SetStateString( key + "health", va( "%3i", row.info.health ) );
		doc->SetStateString( key + "armor", va( "%3i", row.info.armor ) );
		MatchIconMP( *doc, key + "weapon", TeamWeaponMP( *row.actor, row.info.weapon, academy ) );
		doc->SetStateInt( key + "items", TeamPowerupsMP( *doc, key, *row.actor, academy, row.info.health > 0 ) );
	}
	PresentMatchMP( *doc );
	return top + count * height;
}
