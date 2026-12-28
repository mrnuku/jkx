// Copyright (C) 2026 JKX
// Camera-facing effects are world-owned and transient. Restored maps use
// their saved worldspawn bindings and create fresh render definitions.
#ifndef __GAME_JKX_WEATHER_H__
#define __GAME_JKX_WEATHER_H__
#include "WeatherPolicy.h"

class jkxWeather {
public:
	static bool RainingAtJK2( const idVec3 &point );
	static bool AcidRainAt( const idVec3 &point );
	static float WaterFizzChance( );
	static float SaberFizzChance( const idVec3 &point );
	static bool GustingAt( const idVec3 &point, idVec3 *direction = NULL );
	static void UpdateOutsideShake( idPlayer *player );
	static void Present( const renderView_t &view );
	~jkxWeather( );

private:
	static jkxWeather *Current( );
	jkx::weatherSample_t sample;
	bool				 rainingJK2	  = false;
	idVec3				 globalWind	  = vec3_origin;
	bool outsideShake = false;
	struct cloud_t;

	struct layer_t {
		idRenderModel *model;
		int			   handle;
	};

	struct wind_t {
		idBounds bounds;
		idVec3	 velocity;
		idVec3	 target;
		int		 remaining;
		bool	 local;
		bool	 gusting;
	};

	explicit jkxWeather( const idDict &args );
	void AddCloudLayer( const idDict &args, const char *key, int flags );
	void Draw( const renderView_t &view );
	idVec3 UpdateWind( );
	idList<cloud_t *>		 clouds;
	idList<layer_t>			 layers;
	idStaticList<wind_t, 12> winds;
	int						 lastTime = -1;
	idRandom				 random;
};

#endif
