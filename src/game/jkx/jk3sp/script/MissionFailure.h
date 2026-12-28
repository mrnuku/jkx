// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// objectives.h and CG_MissionFailed retain these cases, but all four
// Academy SP_INGAME tables omit them. The JKX language pack supplies them.
struct inheritedFailureJK3SP_t {
	const char *name;
	int			languageId;
};

constexpr inheritedFailureJK3SP_t inheritedFailuresJK3SP[] = {
	{ "MISSIONFAILED_JAN", 91001012 }, { "MISSIONFAILED_LANDO", 91001013 }, { "MISSIONFAILED_WARDEN", 91001014 } };

inline int InheritedFailureJK3SP( const char *name ) {
	for ( const inheritedFailureJK3SP_t &failure : inheritedFailuresJK3SP ) {
		if ( !idStr::Icmp( name, failure.name ) ) {
			return failure.languageId;
		}
	}
	return 0;
}

} // namespace jkx
