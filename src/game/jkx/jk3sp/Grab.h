// Copyright (C) 2026 JKX
#pragma once

class idActor;
class idCmdArgs;

namespace jkx {
void Grab_f( const idCmdArgs &args );
bool HoldingClient( const idActor &holder );

enum bodyDragAction_t {
	DRAG_HOLD,
	DRAG_PULL,
	DRAG_RELEASE
};

constexpr bodyDragAction_t BodyDragAction( float handDistance ) {
	return handDistance > 64.0f ? DRAG_RELEASE : handDistance > 12.0f ? DRAG_PULL : DRAG_HOLD;
}
} // namespace jkx
