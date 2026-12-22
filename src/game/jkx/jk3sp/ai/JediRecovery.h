#pragma once

namespace jkx {

// Kyle and Tavion have an extra 200 ms beyond the native animation.
// Natural return to idle is valid then, but a new scripted pose owns
// the actor even during that tail.
constexpr bool JediPoseReplacedJK3( bool sameClip, bool scripted, int now, int poseEnd ) {
	return !sameClip && ( scripted || now < poseEnd );
}

}
