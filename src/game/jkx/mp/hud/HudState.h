// Copyright (C) 2026 JKX
#pragma once
class jkxMultiplayerPlayer;

// A frame-local copy. Never feed presentation values back into replay.
class jkxHudState {
public:
	explicit jkxHudState( const jkxMultiplayerPlayer &view );
	int	 energy;
	int	 style;
	float ammoTimerHeight;
	int	  jetpackFuel;
	int	  cloakFuel;
	bool speed;
	bool grip;
	bool lightning;
	bool trick;
	bool medpac;
	bool  medpacBig;
	bool  portableShield;
	bool  seeker;
	bool  eweb;
	bool  cloak;
	bool  jetpack;
	bool  healthDispenser;
	bool  ammoDispenser;
	bool binoculars;
	bool sentry;
	bool zoom;
	bool concealed;
};
