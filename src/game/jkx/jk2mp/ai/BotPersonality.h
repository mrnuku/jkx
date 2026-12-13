#pragma once

class rvBot;

class jkxBotPersonality {
public:
	static const idDict *Find( const char *name );
	static void ApplyForceRanks( idPlayer &player );
	static const char *Select( const char *name, const rvBot *bots );
	static jkxBotPersonality &ForClient( int slot );
	static void Reset( int slot );
	static bool PassLovedOneCheck( int slot, int other );
	static void BotDeathNotify( int dead, int killer );
	void UpdateChat( int slot, bool visible );

	int AimDivisor( int other ) const {
		return other == revengeEnemy && revengeHateLevel > 1 ? revengeHateLevel : 1;
	}

private:
	void BotDoChat( int slot, const char *group, int subject, int alternate, bool always );
	int	  revengeEnemy	   = -1;
	int	  revengeHateLevel = 0;
	int	  chatTime		   = 0;
	idStr currentChat;
};
