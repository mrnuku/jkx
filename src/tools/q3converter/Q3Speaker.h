#pragma once

namespace q3converter {
// CG_CustomSound compares the entire token in Outcast. Academy strips
// the extension first. Only the common player voice set applies here.
inline const char *SpeakerVoice( const char *noise, bool academy ) {
	if ( !noise || noise[ 0 ] != '*' ) {
		return NULL;
	}

	struct binding_t {
		const char *token;
		const char *key;
	};

	static const binding_t voices[] = {
		{ "death1", "snd_death1" },		{ "death2", "snd_death2" },		{ "death3", "snd_death3" },
		{ "jump1", "snd_jump" },		{ "pain25", "snd_pain_small" }, { "pain50", "snd_pain_medium" },
		{ "pain75", "snd_pain_large" }, { "pain100", "snd_pain_huge" }, { "falling1", "snd_falling" },
		{ "choke1", "snd_choke1" },		{ "choke2", "snd_choke2" },		{ "choke3", "snd_choke3" },
		{ "gasp", "snd_gasp" },			{ "land1", "snd_land" },		{ "taunt", "snd_taunt" } };
	const size_t available = strlen( noise + 1 );
	for ( const binding_t &voice : voices ) {
		const size_t length = strlen( voice.token );
		if ( available < length || memcmp( noise + 1, voice.token, length ) ) {
			continue;
		}
		const char *suffix = noise + 1 + length;
		if ( academy ? ( !*suffix || *suffix == '.' ) : !strcmp( suffix, ".wav" ) ) {
			return voice.key;
		}
	}
	return NULL;
}
}
