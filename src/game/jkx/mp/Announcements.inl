#include "Announcements.h"

namespace jkx {
// Transient state belongs to this client's match, across respawns and
// spectator camera changes. Clear alongside the native announcer queue.
static localAnnouncementsMP_t localAnnouncements;

static int AnnouncementClipMP( announcerSound_t sound, bool red ) {
	switch ( sound ) {
		case AS_GENERAL_ONE_FRAG:
			return 1;
		case AS_GENERAL_TWO_FRAGS:
			return 2;
		case AS_GENERAL_THREE_FRAGS:
			return 3;
		case AS_GENERAL_ONE_MINUTE:
			return 4;
		case AS_GENERAL_FIVE_MINUTE:
			return 5;
		case AS_GENERAL_YOU_WIN:
			return 6;
		case AS_GENERAL_YOU_LOSE:
			return 10;
		case AS_TEAM_TEAMS_TIED:
			return 32;
		case AS_GENERAL_THREE:
			return 35;
		case AS_GENERAL_TWO:
			return 36;
		case AS_GENERAL_ONE:
			return 37;
		case AS_GENERAL_FIGHT:
			return 38;
		case AS_TEAM_STROGG_SCORE:
			return 43;
		case AS_TEAM_MARINES_SCORE:
			return 44;
		case AS_TEAM_YOU_SCORE:
			return red ? 44 : 43;
		case AS_TEAM_ENEMY_SCORES:
			return red ? 43 : 44;
		case AS_TEAM_STROGG_LEAD:
			return 45;
		case AS_TEAM_MARINES_LEAD:
			return 46;
		case AS_DM_YOU_HAVE_TAKEN_LEAD:
			return 51;
		case AS_DM_YOU_LOST_LEAD:
			return 52;
		default:
			break;
	}
	// Siege objective announcements alias CTF enum values.
	if ( gameLocal.gameType == GAME_CTF ) {
		switch ( sound ) {
			case AS_CTF_YOU_HAVE_FLAG:
			case AS_CTF_YOUR_TEAM_HAS_FLAG:
				return red ? 40 : 39;
			case AS_CTF_ENEMY_HAS_FLAG:
				return red ? 39 : 40;
			case AS_CTF_MARINES_HAVE_FLAG:
				return 40;
			case AS_CTF_STROGG_HAVE_FLAG:
				return 39;
			case AS_CTF_MARINE_FLAG_RETURNED:
				return 42;
			case AS_CTF_STROGG_FLAG_RETURNED:
				return 41;
			case AS_CTF_YOUR_FLAG_RETURNED:
				return red ? 42 : 41;
			case AS_CTF_ENEMY_RETURNS_FLAG:
				return red ? 41 : 42;
			default:
				break;
		}
	}
	return 0;
}

static bool BufferedAnnouncementMP( announcerSound_t sound ) {
	const int cue = AnnouncementClipMP( sound, false );
	return cue && cue != 4 && cue != 5 && ( cue < 35 || cue > 38 );
}

static void CheckLocalSoundsMP( idPlayer &viewer, int oldRank, bool wasTied, int rank, bool tied, int length,
								int elapsed, int limit, int highScore ) {
	if ( viewer.spectating ) {
		localAnnouncements.viewer = -1;
		return;
	}
	const int identity = gameLocal.GetSpawnId( &viewer );
	if ( localAnnouncements.viewer != identity || localAnnouncements.team != viewer.team ) {
		localAnnouncements.viewer = identity;
		localAnnouncements.team	  = viewer.team;
		return;
	}
	const bool academy = gameLocal.GameVariant( ) == gameVariant_t::JK3MP;
	const int cue = localAnnouncements.Check( gameLocal.time, academy, oldRank, wasTied, rank, tied,
											  gameLocal.mpGame.GetScore( &viewer ), length, elapsed, limit, highScore );
	if ( cue == 4 || cue == 5 ) {
		// CG_CheckLocalSounds plays clock warnings directly on CHAN_ANNOUNCER.
		const announcerSound_t sound = cue == 4 ? AS_GENERAL_ONE_MINUTE : AS_GENERAL_FIVE_MINUTE;
		gameLocal.GetLocalPlayer( )->StartSoundShader( gameLocal.mpGame.AnnouncerShader( sound ),
													   SND_CHANNEL_MP_ANNOUNCER, SSF_NO_CAPTION | SSF_MP_ANNOUNCER,
													   false, NULL );
	} else if ( cue ) {
		const announcerSound_t frags[] = { AS_GENERAL_ONE_FRAG, AS_GENERAL_TWO_FRAGS, AS_GENERAL_THREE_FRAGS };
		const announcerSound_t sound   = cue == 51	 ? AS_DM_YOU_HAVE_TAKEN_LEAD
										 : cue == 52 ? AS_DM_YOU_LOST_LEAD
													 : frags[ cue - 1 ];
		gameLocal.mpGame.ScheduleAnnouncerSound( sound, gameLocal.time );
	}
}
}
