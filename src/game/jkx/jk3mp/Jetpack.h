// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

struct jetpack_t {
	bool carried  = false;
	bool active	  = false;
	int	 fuel	  = 100;
	int	 reduce	  = 0;
	int	 recharge = 0;
	int	 toggle	  = 0;
	int	 started  = 0;

	void Toggle( int now, bool gripped, bool falling ) {
		if ( !carried || toggle >= now || ( !active && fuel < 5 ) ) {
			return;
		}
		// ItemUse_Jetpack consumes the toggle interval even if Jetpack_On
		// subsequently rejects a gripped or falling player.
		if ( active ) {
			active = false;
		} else if ( !gripped && !falling ) {
			active	= true;
			started = now;
		}
		toggle = now + 1000;
	}

	void Update( int now, bool thrust, bool alive ) {
		if ( !alive || !carried ) {
			active = false;
			return;
		}
		// G_RunFrame keeps independent clocks. Don't catch up by charging
		// several ticks when a client command arrives late.
		if ( active ) {
			if ( reduce < now ) {
				fuel -= thrust ? 2 : 1;
				reduce = now + 200;
				if ( fuel <= 0 ) {
					fuel   = 0;
					active = false;
				}
			}
		} else if ( fuel < 100 && recharge < now ) {
			++fuel;
			recharge = now + 150;
		}
	}
};

constexpr float JetpackVelocityJK3MP( float velocity, float distance, bool thrust ) {
	if ( velocity >= 256.0f ) {
		return velocity;
	}
	if ( thrust ) {
		const float lift = velocity > 0.0f ? 12.0f - distance / 64.0f : 12.0f;
		return velocity + ( lift > 0.0f ? lift : 0.0f );
	}
	return ( velocity < -100.0f ? -100.0f : velocity ) + ( distance < 64.0f ? 2.0f : 0.0f );
}

constexpr float JetpackGravityJK3MP( float distance ) {
	return distance < 128.0f ? 0.1f : 0.25f;
}

constexpr const char *JetpackPoseJK3MP( int forward, int right ) {
	if ( right ) {
		return right > 0 ? "BOTH_INAIRRIGHT1" : "BOTH_INAIRLEFT1";
	}
	return forward < 0 ? "BOTH_INAIRBACK1" : "BOTH_INAIR1";
}

}
