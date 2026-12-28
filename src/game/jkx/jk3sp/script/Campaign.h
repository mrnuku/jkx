// Copyright (C) 2026 JKX
#pragma once

class idCmdArgs;
class idDict;
class idPlayer;
class usercmd_t;

namespace jkx {
// UI_ShowForceLevelDesc uses the current level. A pending point is
// reflected immediately, even though travel commits it only on success.
constexpr int CampaignLevelJK3SP( int level, bool pending ) {
	return level < 0 ? 0 : level >= 3 ? 3 : level + ( pending ? 1 : 0 );
}

// hide force_button hides the whole group, including the core powers.
// The separate deallocate_fbutton is the only power hit area left.
constexpr bool CampaignPowerVisibleJK3SP( int index, int pending ) {
	return index >= 0 && index < 16 && ( pending < 0 || ( pending < 8 && pending == index ) );
}

// The third tier moves setfocus ahead of playVoice in each accept button.
constexpr bool CampaignVoiceFirstJK3SP( int tier ) {
	return tier == 0 || tier == 1;
}

constexpr int CampaignGrantJK3SP( int requested, int maximum ) {
	return requested > 0 && requested <= maximum ? requested : maximum;
}

// UI_AddWeaponSelection and UI_AddThrowWeaponSelection play the authored
// sound only on an addition. A removal and a rejected full slot stay quiet.
constexpr bool CampaignSelectionCueJK3SP( int index, int previous, int current ) {
	return index >= 0 && index < 11 && !( previous & ( 1 << index ) ) && ( current & ( 1 << index ) );
}
}

class jkxCampaign {
public:
	static bool Open( idPlayer &player, const idDict &exit );
	static void ContinueSaber( idPlayer &player );
	static void StyleDescription( const char *text );
	static void RecordExit( idDict &state, const idDict &exit );
	static void Store( const idDict &state, idDict &persistent );
	static bool OwnsFailure( const idPlayer &player );
	static bool HandleInput( idPlayer &player, const usercmd_t &cmd );
	static void OpenNamed( const idCmdArgs &args );
	static void MenuKey( const idCmdArgs &args );
	static void FreePortrait( );
	static void Shutdown( );
	static void Draw( const idPlayer &player );
};
