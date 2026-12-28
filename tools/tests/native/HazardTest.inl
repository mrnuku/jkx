// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/entity/Hazard.h"
#include "../../../src/game/jkx/jk3/entity/LightningPolicy.h"
#include "../../../src/game/jkx/mp/HazardVoice.h"

static_assert( jkx::HurtSoundMP( false, 0, 5 ) );
static_assert( !jkx::HurtSoundMP( true, 0, 5 ) );
static_assert( !jkx::HurtSoundMP( false, 4, 5 ) );
static_assert( !jkx::HurtSoundMP( false, 0, -1 ) );
static_assert( jkx::HurtIntervalMP( 0, 5 ) == 100 );
static_assert( jkx::HurtIntervalMP( 16, 5 ) == 1000 );
static_assert( jkx::HurtIntervalMP( 16, -1 ) == 0 );
static_assert( jkx::HurtDamageSP( 5, 0, 1000 ) == 0 );
static_assert( jkx::HurtDamageSP( 5, 500, 1000 ) == 2 );
static_assert( jkx::HurtDamageSP( 5, 1100, 1000 ) == 5 );
static_assert( jkx::HurtDamageSP( 5, 0, 0 ) == 5 );
static_assert( !jkx::HurtReadySP( 0, 105, 100, 100, false, 0 ) );
static_assert( jkx::HurtReadySP( 2048, 100, 100, 100, false, 0 ) );
static_assert( !jkx::HurtReadySP( 2048, 100, 100, 100, true, 100 ) );
static_assert( !jkx::HurtReadySP( 2048, 101, 100, 100, false, 0 ) );
static_assert( jkx::HurtReadySP( 0, 200, 100, 100, true, 100 ) );
static_assert( !jkx::HurtSiegePlayer( true, true, 1, 2 ) );
static_assert( jkx::HurtSiegePlayer( true, true, 2, 2 ) );
static_assert( jkx::HurtSiegePlayer( false, true, 1, 2 ) );
static_assert( !jkx::SuffocateJK3MP( 500, 500 ) && jkx::SuffocateJK3MP( 501, 500 ) );
static_assert( jkx::StrikeDelayJK3MP( 0, 2000 ) == 3000 );
static_assert( jkx::StrikeDelayJK3MP( 70, 5 ) == 75 );
static_assert( jkx::LightningTraceEndJK3( 996.0f, true ) == -15388.0f );
static_assert( jkx::LightningTraceEndJK3( 996.0f, false ) == -130076.0f );
static_assert( jkx::LightningBoltCountJK3( 0.0f ) == 1 );
static_assert( jkx::LightningBoltCountJK3( 0.499f ) == 1 );
static_assert( jkx::LightningBoltCountJK3( 0.5f ) == 2 );
static_assert( jkx::LightningBoltCountJK3( 1.0f ) == 2 );

namespace {
constexpr int CompareHurtKey( const char *a, const char *b ) {
	while ( *a && *a == *b ) {
		++a;
		++b;
	}
	return *a - *b;
}

struct hazardListener_t {
	jkx::gameTitle_t title;
	int				 health;
	const char		*cue;

	constexpr jkx::gameTitle_t GetGameTitle( ) const {
		return title;
	}

	constexpr void StartSound( const char *key, int channel, int flags, bool broadcast, int * ) {
		if ( broadcast && channel == 2 && flags == 4 ) {
			cue = key;
		}
	}
};

constexpr const char *RemoteHazardVoice( jkx::gameTitle_t title, int remaining, bool falling ) {
	hazardListener_t target = { title, remaining, "" };
	jkx::HazardVoiceMP( target, 2, 4, falling );
	return target.cue;
}

static_assert( CompareHurtKey( RemoteHazardVoice( jkx::GAME_JK3, 1, false ), "snd_choke" ) == 0 );
static_assert( !*RemoteHazardVoice( jkx::GAME_JK3, 0, false ) );
static_assert( !*RemoteHazardVoice( jkx::GAME_JK2, 20, false ) );
static_assert( CompareHurtKey( RemoteHazardVoice( jkx::GAME_JK2, 20, true ), "snd_falling" ) == 0 );
static_assert( CompareHurtKey( RemoteHazardVoice( jkx::GAME_JK3, 20, true ), "snd_falling" ) == 0 );
static_assert( !*RemoteHazardVoice( jkx::GAME_JK3, -1, true ) );

struct hurtLife_t {
	bool falling;
	bool camera;
	bool slow;

	constexpr bool GetBool( const char *key ) const {
		return CompareHurtKey( key, "hurt_falling" ) == 0 && falling;
	}

	constexpr void Delete( const char *key ) {
		if ( CompareHurtKey( key, "hurt_falling" ) == 0 ) {
			falling = false;
		} else if ( CompareHurtKey( key, "hurt_camera" ) == 0 ) {
			camera = false;
		} else if ( CompareHurtKey( key, "slowMoFall" ) == 0 ) {
			slow = false;
		}
	}
};

constexpr bool HurtLifeReset( ) {
	hurtLife_t death = { true, true, true };
	hurtLife_t jump	 = { false, false, true };
	jkx::ResetHurtFallSP( death );
	jkx::ResetHurtFallSP( jump );
	return !death.falling && !death.camera && !death.slow && jump.slow;
}

static_assert( HurtLifeReset( ) );
}
