// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
enum gameTitle_t {
	TITLE_UNSET,
	GAME_JK2,
	GAME_JK3
};

enum class gameVariant_t {
	NONE,
	JK2SP,
	JK2MP,
	JK3SP,
	JK3MP
};

constexpr gameVariant_t GameVariant( gameTitle_t title, bool multiplayer ) {
	switch ( title ) {
		case GAME_JK2:
			return multiplayer ? gameVariant_t::JK2MP : gameVariant_t::JK2SP;
		case GAME_JK3:
			return multiplayer ? gameVariant_t::JK3MP : gameVariant_t::JK3SP;
		default:
			return gameVariant_t::NONE;
	}
}

constexpr gameTitle_t CampaignTitle( gameTitle_t title, bool multiplayer ) {
	return multiplayer ? TITLE_UNSET : title;
}

constexpr gameTitle_t EffectiveTitle( gameTitle_t map, gameTitle_t actor ) {
	return map == TITLE_UNSET || actor == TITLE_UNSET ? map : actor;
}
} // namespace jkx
