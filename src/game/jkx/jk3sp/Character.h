// Copyright (C) 2026 JKX
#pragma once

#include "../gamesys/Taunt.h"

// A campaign selection is data. Each actor keeps its own animator and equipment.
class idUserInterface;
namespace jkx {
void CampaignCreationJK3( idUserInterface &gui );
struct characterSelection_t {
	idStr  model;
	idStr  head;
	idStr  torso;
	idStr  legs;
	idVec3 color;
	idStr  voice;
	idStr  sex;

	void FromCvars( );
	void SavePreferences( ) const;
	void Read( const idDict &args );
	void Write( idDict &args ) const;
	void Apply( idEntity &actor ) const;
	bool Resolve( const char *cinematicPrefix = "cin_" );
	idStr SkinName( ) const;
};

void UpdatePlayerVoiceJK3SP( idPlayer &player, bool restoring );
void InitPlayerFromCvars( idEntity &actor );
void SetWinterGearJK3SP( idEntity &actor, bool enabled );
void TauntSoundJK3( idActor &actor, taunt_t taunt, float &diversity );
void PlayAnimationVoice( idEntity &actor, const idStr &key, int chance );
const char *CharacterSound( const idEntity &actor, const char *name );
bool ChangePlayerModel( idPlayer &player, characterSelection_t &selection );
void DrawCampaignCharacter( idPlayer &player );
void PlayerTint( const idCmdArgs &args );
void PlayerModel( const idCmdArgs &args );
bool UsesAcademyCharacter( const idEntity &actor );
}
