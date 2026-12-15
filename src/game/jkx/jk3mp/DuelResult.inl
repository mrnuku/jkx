// Included by GameState.cpp after a successful review transition, before spectator cleanup.
#include "DuelResult.h"
#include "../mp/Player.h"

void rvDuelGameState::AdjustTournamentScoresJK3( ) {
	const mpMatchTransitionReason_t reason = gameLocal.mpGame.GetMatchSession( ).GetLastTransition( ).reason;
	if ( reason != MP_MATCH_TRANSITION_LIMIT_REACHED && reason != MP_MATCH_TRANSITION_FORFEIT ) {
		return;
	}
	jkxMultiplayerPlayer *players[ 2 ];
	for ( int i = 0; i < 2; i++ ) {
		const int slot = contenders[ i ];
		if ( slot < 0 || !gameLocal.entities[ slot ] ||
			 !gameLocal.entities[ slot ]->IsType( jkxMultiplayerPlayer::Type ) ) {
			return;
		}
		players[ i ] = static_cast<jkxMultiplayerPlayer *>( gameLocal.entities[ slot ] );
	}
	if ( reason == MP_MATCH_TRANSITION_FORFEIT && forfeitingContender < 0 ) {
		return;
	}
	const int first	 = players[ 0 ]->health + players[ 0 ]->inventory.armor;
	const int second = players[ 1 ]->health + players[ 1 ]->inventory.armor;
	roundLoser = jkx::DuelLoserJK3MP( contenders[ 0 ], contenders[ 1 ], gameLocal.mpGame.GetScore( players[ 0 ] ),
									  gameLocal.mpGame.GetScore( players[ 1 ] ), first, second, forfeitingContender );
	if ( roundLoser < 0 ) {
		return;
	}
	const int			  seat	 = roundLoser == contenders[ 0 ] ? 0 : 1;
	jkxMultiplayerPlayer *winner = players[ 1 - seat ];
	jkxMultiplayerPlayer *loser	 = players[ seat ];
	gameLocal.mpGame.AddPlayerWin( winner, 1 );
	loser->duelLosses = Min( loser->duelLosses + 1, MP_PLAYER_MAXWINS );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_DUEL_RESULT winner=%d loser=%d wins=%d losses=%d vitality=%d/%d forfeit=%d\n",
						  winner->entityNumber, roundLoser, gameLocal.mpGame.GetWins( winner ), loser->duelLosses,
						  first, second, forfeitingContender );
	}
}
