// Camera-facing effects are world-owned and transient. Restored maps use
// their saved worldspawn bindings and create fresh render definitions.
#ifndef __GAME_JKX_WEATHER_H__
#define __GAME_JKX_WEATHER_H__

class jkxWeather {
public:
	static void Present( const renderView_t &view );
	~jkxWeather( );

private:
	struct cloud_t;

	struct wind_t {
		idBounds bounds;
		idVec3	 velocity;
		idVec3	 target;
		int		 remaining;
		bool	 local;
		bool	 gusting;
	};

	explicit jkxWeather( const idDict &args );
	void Draw( const renderView_t &view );
	idVec3 UpdateWind( );
	idList<cloud_t *>		 clouds;
	idStaticList<wind_t, 12> winds;
	int						 lastTime = -1;
	idRandom				 random;
};

#endif
