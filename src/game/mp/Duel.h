//----------------------------------------------------------------
// Duel.h
//
// openQ4 Duel, carried over from Quake Live.
//
// Quake 4 already has a mode called Tourney, but it is a different game: up
// to eight concurrent arenas running a single-elimination bracket.  Quake
// Live's Duel is a flat 1v1 with a spectator queue - the winner stays on, the
// loser goes to the back of the line.  Both are worth having, so Duel is its
// own gametype rather than a reshaping of Tourney.
//----------------------------------------------------------------

#ifndef __DUEL_H__
#define __DUEL_H__

#include "GameState.h"
#include "../jkx/jk3mp/PowerDuel.h"

class rvDuelGameState : public rvDMGameState {
public:
					rvDuelGameState( bool allocPrevious = true );

	virtual void	Clear( void );
	virtual void	SendState( const idMessageSender &sender, int clientNum = -1 );
	virtual void	ReceiveState( const idBitMsg &msg );
	virtual void	PackState( idBitMsg &msg );
	virtual void	Run( void );
	virtual bool	NewState( mpGameState_t newState );

	virtual void	ClientDisconnect( idPlayer* player );

	// Only the two people holding the arena may be in it.  Without this the
	// ordinary respawn path spawns every waiting player into the map and the
	// force-spectate loop below takes them straight back out, once per respawn
	// cycle - a full spawn each time, telefragging whatever is on the pad.
	virtual bool	AllowRespawn( idPlayer* player );

	virtual	bool	IsType( gameStateType_t type ) const;
	static gameStateType_t GetClassType( void );

	// player numbers of everyone waiting for a turn, in arrival order
	int				GetQueuePosition( int clientNum ) const;
	void RestoreQueueMP( int slot, int seat, int position );
	int				GetQueueLength( void ) const { return queue.Num(); }
	int				GetQueueFront( void ) const { return queue.Num() > 0 ? queue[ 0 ] : -1; }
	int				GetContender( int seat ) const {
		return ( seat >= 0 && seat < 3 ) ? contenders[ seat ] : -1;
	}

	static bool PowerDuel( );

	static int SeatCount( ) {
		return PowerDuel( ) ? 3 : 2;
	}
	void AdjustTournamentScoresJK3( );
	void PublishWinnerMP( const idPlayer *winner );
	idPlayer *ReviewWinnerMP( ) const;
	int PublishedHealthJK3MP( const idPlayer &actor ) const;
	void ChangeDuelTeam( idPlayer *player, jkx::duelTeam_t requested );

	jkx::duelTeam_t GetDuelTeam( int slot ) const {
		return slot >= 0 && slot < MAX_CLIENTS ? duelTeam[ slot ] : jkx::duelTeam_t::UNASSIGNED;
	}

	void RestoreDuelTeam( int slot, jkx::duelTeam_t role ) {
		// A retained role is not a switch request. No suicide, record reset or debounce.
		if ( PowerDuel( ) && slot >= 0 && slot < MAX_CLIENTS && !IsContender( slot ) ) {
			duelTeam[ slot ] = role;
		}
	}
	virtual void PlayerDeath( idPlayer *dead, idPlayer *killer );

	bool PowerDuelOver( ) const {
		return powerDuelEnded;
	}

	bool PairedDuelists( int first, int second ) const {
		return first >= 0 && second >= 0 &&
			   ( ( first == contenders[ 1 ] && second == contenders[ 2 ] ) ||
				 ( first == contenders[ 2 ] && second == contenders[ 1 ] ) );
	}
	void			SetForfeitingContender( int clientNum ) {
						forfeitingContender = IsContender( clientNum ) ? clientNum : -2;
					}
	void			CancelTurnover( void ) { turnoverCancelled = true; }
	bool			IsContender( int clientNum ) const {
		return ( clientNum >= 0 &&
				 ( clientNum == contenders[ 0 ] || clientNum == contenders[ 1 ] || clientNum == contenders[ 2 ] ) );
					}

private:
	void PublishHealthJK3MP( );
	void			UpdateQueue( void );
	void			PromoteFromQueue( void );
	// A seat a bot holds goes to a person waiting in the queue, between matches.
	void			PreferHumanContenders( void );
	void			RotateLoser( void );

	// Academy Power Duel reserves seat zero for the lone duelist.
	void AddPowerDuelPlayers( );
	void RotatePowerLosers( );
	bool			powerDuelEnded;
	bool			eliminated[ 3 ];
	jkx::duelTeam_t duelTeam[ MAX_CLIENTS ];
	int				switchDuelTeamTime[ MAX_CLIENTS ];
	int				contenders[ 3 ];
	int				previousContenders[ 3 ];
	int				roundLoser;
	int				rotateAfter;
	int				forfeitingContender;
	bool			turnoverCancelled;
	idList<int>		queue;
	// Server-only, -1 for a direct admission, positive for a retained
	// session rank, zero for an ordinary challenger.
	int queueAdmission[ MAX_CLIENTS ] = { };

	static gameStateType_t type;
};

#endif // __DUEL_H__
