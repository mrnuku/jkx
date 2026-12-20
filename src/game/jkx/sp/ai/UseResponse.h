#pragma once

namespace jkx {

enum class useResponse_t {
	Ignore,
	Script,
	Respond
};

// Raven's NPC_UseResponse keeps a non-player or hostile activation script,
// even though only the player's allies and neutral NPCs will talk to them.
constexpr useResponse_t NPCUseResponse( bool player, bool friendly, bool scripted, bool blocked, bool talking ) {
	if ( !player || !friendly ) {
		return scripted ? useResponse_t::Script : useResponse_t::Ignore;
	}
	if ( blocked ) {
		return useResponse_t::Ignore;
	}
	if ( scripted ) {
		return useResponse_t::Script;
	}
	return talking ? useResponse_t::Ignore : useResponse_t::Respond;
}

enum class responseClass_t {
	Other,
	Jan,
	Lando,
	Luke,
	Jedi,
	Kyle,
	Prisoner,
	Rebel,
	BespinCop,
	R2D2,
	R5D2,
	Mouse,
	Gonk,
	Jawa
};

struct responseCue_t {
	const char *key;
	int			variant;
};

// NPC_Respond chooses individual combat or alert lines, not generic busy
// chatter. Keep the sequence of conditional draws for each speaker.
template<class Random>
constexpr responseCue_t ResponseCue( responseClass_t speaker, bool academy, bool enemy, bool firstCop,
									 Random &random ) {
	switch ( speaker ) {
		case responseClass_t::Jan:
		case responseClass_t::Lando:
			if ( enemy ) {
				if ( !random( 3 ) ) {
					return { "snd_chase", 1 + random( 3 ) };
				}
				if ( random( 2 ) ) {
					return { "snd_outflank", 1 + random( 2 ) };
				}
				return { "snd_cover", 1 + random( 5 ) };
			}
			if ( speaker == responseClass_t::Jan ) {
				if ( !random( 3 ) ) {
					return { "snd_suspicious", 4 };
				}
				return { random( 2 ) ? "snd_confuse" : "snd_sound", 1 };
			}
			if ( !random( 7 ) ) {
				return { "snd_sight", 2 };
			}
			if ( !random( 6 ) ) {
				return { "snd_giveup", 4 };
			}
			if ( random( 5 ) > 1 ) {
				return { "snd_sound", 1 + random( 3 ) };
			}
			return { "snd_jdetected", 1 + random( 2 ) };
		case responseClass_t::Luke:
			if ( enemy ) {
				return { "snd_cover", 1 };
			}
			return { "snd_sound", 1 + random( 3 ) };
		case responseClass_t::Kyle:
		case responseClass_t::Jedi:
			if ( !enemy && ( academy || speaker == responseClass_t::Jedi ) ) {
				return { "snd_confuse", 1 + random( 3 ) };
			}
			break;
		case responseClass_t::Prisoner:
			if ( enemy ) {
				if ( random( 2 ) ) {
					return { "snd_chase", 1 + random( 3 ) };
				}
				return { "snd_outflank", 1 + random( 2 ) };
			}
			return { "snd_sound", 1 + random( 3 ) };
		case responseClass_t::Rebel:
			if ( enemy ) {
				if ( !random( 3 ) ) {
					return { "snd_chase", 1 + random( 3 ) };
				}
				return { "snd_detected", 1 + random( 5 ) };
			}
			return { "snd_sound", 1 + random( 3 ) };
		case responseClass_t::BespinCop:
			if ( enemy ) {
				if ( random( 10 ) > 6 ) {
					return { "snd_chase", 1 + random( 3 ) };
				}
				if ( random( 7 ) > 4 ) {
					return { "snd_outflank", 1 + random( 2 ) };
				}
				return { "snd_cover", 1 + random( 5 ) };
			}
			if ( !random( 4 ) ) {
				return { "snd_sight", ( firstCop ? 2 : 1 ) + random( 2 ) };
			}
			if ( !random( 2 ) ) {
				return { "snd_sound", 1 + random( 3 ) };
			}
			if ( !random( 3 ) ) {
				return { "snd_lost", 1 };
			}
			if ( !random( 2 ) ) {
				return firstCop ? responseCue_t{ "snd_escaping", 2 } : responseCue_t{ "snd_giveup", 3 };
			}
			return firstCop ? responseCue_t{ "snd_giveup", 4 } : responseCue_t{ "snd_confuse", 1 };
		case responseClass_t::Mouse:
		case responseClass_t::R2D2:
			return { "snd_chatter", 1 + random( 3 ) };
		case responseClass_t::R5D2:
			return { "snd_chatter", 1 + random( 4 ) };
		case responseClass_t::Gonk:
			return { "snd_chatter", 1 + random( 2 ) };
		case responseClass_t::Jawa:
			if ( academy ) {
				return { "snd_chatter", 1 + random( 6 ) };
			}
			break;
		default:
			break;
	}
	return { nullptr, 0 };
}
}
