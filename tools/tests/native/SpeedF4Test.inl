// Copyright (C) 2026 JKX
{
	using variant = jkx::gameVariant_t;
	static_assert( jkx::CampaignSpeedScale( 0, 0 ) == 1.0f );
	static_assert( jkx::CampaignSpeedScale( 1, 0 ) == 0.75f );
	static_assert( jkx::CampaignSpeedScale( 1, 3 ) == 0.5f );
	static_assert( jkx::CampaignSpeedScale( 3, 3 ) == 0.25f );
	static_assert( jkx::SpeedActive( 2500, 2500 ) && !jkx::SpeedActive( 2501, 2500 ) );
	static_assert( !jkx::CancelSpeed( variant::JK2SP, 1501, 2500, 1500 ) );
	static_assert( !jkx::CancelSpeed( variant::JK3SP, 1500, 2500, 1500 ) );
	static_assert( jkx::CancelSpeed( variant::JK3SP, 1501, 2500, 1500 ) );
	static_assert( jkx::PlayerMoveRateSP( variant::JK2SP, 0.25f, false ) == 4.0f );
	static_assert( jkx::PlayerMoveRateSP( variant::JK2SP, 0.25f, true ) == 1.0f );
	static_assert( jkx::PlayerMoveRateSP( variant::JK3SP, 0.25f, true ) == 4.0f );
	static_assert( jkx::PlayerMoveRateSP( variant::JK3MP, 0.25f, false ) == 1.0f );
	int	  energy = 50;
	int	  until	 = 0;
	int	  cancel = 0;
	float scale	 = 1.0f;
	if ( !jkx::ForceSpeed( 2, 100, energy, until, cancel, scale, variant::JK3MP ) || energy != 0 || until != 15100 ||
		 cancel != 1600 || scale != 1.0f || jkx::ForceSpeed( 2, 1600, energy, until, cancel, scale, variant::JK3MP ) ||
		 !jkx::ForceSpeed( 2, 1601, energy, until, cancel, scale, variant::JK3MP ) || until != 0 ) {
		return 1;
	}
}
