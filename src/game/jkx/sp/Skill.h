// Copyright (C) 2026 JKX
#pragma once

#include "UserInfo.h"

// Keep the menu selection in the native cvar. Campaign logic sees the
// three g_spskill values, even when the session selected Jedi Master.
class jkxSkill : public idCVar {
public:
	using idCVar::idCVar;

	void SetCampaign( bool active ) {
		campaign = active;
	}

	int Selected( ) const {
		return idCVar::GetInteger( );
	}

	int GetInteger( ) const {
		return campaign ? jkx::CampaignSkill( Selected( ) ) : Selected( );
	}

	float GetFloat( ) const {
		return campaign ? static_cast<float>( GetInteger( ) ) : idCVar::GetFloat( );
	}

private:
	bool campaign = false;
};
