// Copyright (C) 2026 JKX
#pragma once

class jkxBotPersonality {
public:
	static jkxBotPersonality &ForClient( int slot );
	static void FillIdentity( idDict &info, const char *profileName, float skill );

	static constexpr int Handicap( float skill ) {
		return skill >= 1 && skill < 4 ? ( skill < 2 ? 50 : skill < 3 ? 70 : 90 ) : 0;
	}

	static void Reset( int slot );
	static bool PassLovedOneCheck( int slot, int other );
	static void BotDeathNotify( int dead, int killer );
	static void BotDamageNotification( int victim, int source );
	static void Greet( int slot, const char *profileName );
	bool UpdateChat( int slot, bool visible );
	void ShiftMatchTime( int deltaMsec );

	int ChatTime( ) const {
		return chatTime;
	}

	int RevengeEnemy( ) const {
		return revengeEnemy;
	}

	int AimDivisor( int other ) const {
		return other == revengeEnemy && revengeHateLevel > 1 ? revengeHateLevel : 1;
	}

private:
	bool BotDoChat( int slot, const char *group, int subject, int alternate, bool always,
					const char *profileName = NULL );
	int	  lastHurt		   = -1;
	int	  lastAttacked	   = -1;
	bool  greeting		   = false;
	int	  revengeEnemy	   = -1;
	int	  revengeHateLevel = 0;
	int	  chatTime		   = 0;
	idStr currentChat;
};
