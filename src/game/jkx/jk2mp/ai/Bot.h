#pragma once

class jkxMultiplayerPlayer;

class jkxOutcastBot {
public:
	static bool StandardBotAI( jkxMultiplayerPlayer &self, const idDict &profile, float skill, idAngles &angles,
							   usercmd_t &cmd );
};
