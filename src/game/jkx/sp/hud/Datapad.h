#pragma once

class jkxDatapad {
public:
	static void UpdateMissionPage( idPlayer &player, int first );
	static void UpdateDatapadSelection( idPlayer &player, int page, int index );
	static void HandleDatapadInput( idPlayer &player, const usercmd_t &cmd, const usercmd_t &previous );
};
