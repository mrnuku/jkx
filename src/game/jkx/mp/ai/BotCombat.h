// Copyright (C) 2026 JKX
#pragma once

class idPlayer;
class idVec3;
class idDict;
class jkxBot;
class jkxMultiplayerPlayer;
class usercmd_t;

bool BotMindTrickedMP( const jkxMultiplayerPlayer &self, const jkxMultiplayerPlayer &enemy );
bool CombatBotAI( jkxMultiplayerPlayer &self, jkxBot &state, usercmd_t &cmd, int weapon, float distance,
				  const jkxMultiplayerPlayer &enemy );

namespace jkx {
constexpr int botForgetMS = 10000;

constexpr bool BotReactionReadyMP( int now, int deadline, int seenUntil ) {
	return deadline < now && seenUntil - now > botForgetMS * 4 / 5;
}

constexpr bool BotRetainsTrickedMP( bool academy, float distance, int dangerAge ) {
	return academy ? distance <= 64.0f : distance <= 256.0f || dangerAge <= 150;
}

constexpr bool BotAcquiresMP( float distance, float closest, float prior, bool hidden, int dangerAge ) {
	return distance < closest && ( prior == 0 || distance < prior - 128.0f ) &&
		   ( !hidden || distance < 256.0f || dangerAge < 100 );
}

constexpr bool BotMasterOpponentMP( bool eitherMaster, bool friendlyFire, float distance ) {
	return eitherMaster || ( friendlyFire && distance <= 350.0f );
}
}

class jkxBotCombat {
public:
	static bool PassStandardEnemyChecks( const jkxMultiplayerPlayer &self, const idPlayer *enemy );
	static jkxMultiplayerPlayer *ScanForEnemies( jkxMultiplayerPlayer &self, jkxBot &state, int reaction, idVec3 &aim );
	static int BotSelectIdealWeapon( jkxMultiplayerPlayer &self, const idDict &profile, idPlayer *enemy,
									 float distance );
};
