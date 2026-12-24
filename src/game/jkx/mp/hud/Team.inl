#include "Team.h"

// Raven's columns count visible characters. Preserve colour sequences and
// whole UTF-8 glyphs at the two games' different column limits.
static int TeamColumnMP( idStr &text, bool academy, bool location ) {
	if ( location && academy && !text.IsEmpty( ) && text[ 0 ] == '@' ) {
		// CG_GetLocationString takes a qualified key, unlike a cp message.
		const idDict *table = gameLocal.FindEntityDefDict( "jk3/hud/server", false );
		const char	 *key	= table ? table->GetString( text.c_str( ) + 1 ) : "";
		if ( *key ) {
			text = common->GetLocalizedString( key );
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

static void TeamPowerupsMP( const idPlayer &actor, bool academy, float x, float y, float width, float height ) {
	// Team reports have no powerup mask. Only use the actor's current snapshot.
	if ( !actor.IsType( jkxMultiplayerPlayer::Type ) ||
		 ( gameLocal.isClient && actor.snapshotSequence != gameLocal.GetLocalPlayer( )->snapshotSequence ) ) {
		return;
	}
	const jkxMultiplayerPlayer &arena	= static_cast<const jkxMultiplayerPlayer &>( actor );
	const jkx::powerupIconsMP_t items( arena );
	for ( int i = 0; i < jkx::powerIcons::pickupCount; i++ ) {
		if ( !( items.mask & ( 1 << i ) ) ) {
			continue;
		}
		const idMaterial *icon = declManager->FindMaterial(
			va( "%s/classic/mpi_%s", academy ? "jk3" : "jk2", jkx::powerIcons::pickups[ i ] ), false );
		if ( icon ) {
			renderSystem->DrawStretchPic( x, y, width, height, 0, 0, 1, 1, icon );
			x -= width;
		}
	}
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
	const idMaterial *bar =
		declManager->FindMaterial( academy ? "jk3/classic/colorbar" : "jk2/classic/colorbar", false );
	if ( bar ) {
		renderSystem->SetColor4( RedTeam( view.team ) ? 1 : 0, 0, RedTeam( view.team ) ? 0 : 1, .33f );
		renderSystem->DrawStretchPic( left, top, cell * columns, count * height, 0, 0, 1, 1, bar );
	}
	const float stats = left + ( names + locations + 3 ) * cell;
	for ( int i = 0; i < count; i++ ) {
		const row_t &row  = rows[ i ];
		const float	 y	  = top + height * .5f;
		const float	 size = 8.f / 15;
		jkxClassicMatchHud::Text( row.name, left + cell, y, cell * names, colorWhite, size, false, true );
		if ( locations ) {
			const char *place =
				row.location.IsEmpty( ) ? common->GetLocalizedString( "#str_107186" ) : row.location.c_str( );
			jkxClassicMatchHud::Text( place, left + ( 2 + names ) * cell, y, locations * cell, colorWhite, size, false,
									  true );
		}
		const idVec4 color = jkxClassicMatchHud::ColorForHealth( row.info.health, row.info.armor );
		jkxClassicMatchHud::Text( va( "%d", row.info.health ), stats + 3 * cell, y, 3 * cell, color, size, true );
		jkxClassicMatchHud::Text( va( "%d", row.info.armor ), stats + 7 * cell, y, 3 * cell, color, size, true );
		renderSystem->SetColor( colorWhite );
		const idMaterial *weapon = TeamWeaponMP( *row.actor, row.info.weapon, academy );
		if ( weapon ) {
			renderSystem->DrawStretchPic( stats + 3 * cell, top, cell, height, 0, 0, 1, 1, weapon );
		}
		TeamPowerupsMP( *row.actor, academy, left, top, cell, height );
		top += height;
	}
	return top;
}
