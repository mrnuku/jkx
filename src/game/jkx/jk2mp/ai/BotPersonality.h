#pragma once

class rvBot;

class jkxBotPersonality {
public:
	static const idDict *Find( const char *name );
	static void ApplyForceRanks( idPlayer &player );
	static const char *Select( const char *name, const rvBot *bots );
};
