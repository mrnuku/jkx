// Copyright (C) 2026 JKX
#pragma once

class idPlayer;

namespace jkx {
void PilotXWingJK2SP( idPlayer &player );

struct xWingCommand_t {
	int	 speed;
	int	 gravity;
	bool thrust;
};

// ClientThink changes throttle once per command. Coasting above cruise
// keeps that speed. Crossing below cruise reintroduces gravity.
constexpr xWingCommand_t XWingCommandJK2SP( int speed, int forward, int up, bool grounded ) {
	const bool thrust = speed || !grounded || forward > 0 || up > 0;
	if ( thrust ) {
		if ( forward > 0 ) {
			speed += 20;
		} else if ( forward < 0 ) {
			speed -= speed > 800 ? 20 : 5;
		} else if ( speed < 800 ) {
			speed = speed > 790 ? 800 : speed + 10;
		}
	}
	speed = speed > 3000 ? 3000 : speed < 0 ? 0 : speed;
	return { speed, speed < 800 ? ( 800 - speed ) / 4 : 0, thrust };
}

constexpr int XWingSlideJK2SP( int right, int slide ) {
	if ( ( slide > 0 && right >= 0 ) || ( slide < 0 && right <= 0 ) ) {
		right += slide;
	}
	return right > 64 ? 64 : right < -64 ? -64 : right;
}
}
