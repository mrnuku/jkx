#pragma once

class jkxBot;
class jkxMultiplayerPlayer;

class jkxBotCombat {
public:
	static jkxMultiplayerPlayer *ScanForEnemies( jkxMultiplayerPlayer &self, jkxBot &state, int reaction, idVec3 &aim );
	static int BotSelectIdealWeapon( jkxMultiplayerPlayer &self, const idDict &profile, idPlayer *enemy,
									 float distance );
};
