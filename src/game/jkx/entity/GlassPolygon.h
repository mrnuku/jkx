#pragma once

namespace jkx {
struct glassGrid_t {
	float widthStep;
	int	  columns;
	int	  rows;
	float decay;
};

// CG_DoGlass caps campaign panes to avoid chug when several break at
// once. Multiplayer scales the horizontal step independently of the
// column count used to decide which vertices may be displaced.
constexpr glassGrid_t GlassGrid( float width, float height, bool arena ) {
	const int	rows	 = height < 100 ? 5 : arena && height > 220 ? 20 : 10;
	const float vertical = rows == 5 ? 0.1f : rows == 10 ? 0.04f : 0.009f;
	if ( arena ) {
		const float step = 0.25f - width * 0.0002f;
		return { step < 0.01f ? 0.01f : step, width < 25 ? 5 : int( width * 0.2f ), rows,
				 ( vertical + 0.009f ) * 0.5f };
	}
	return { width < 100 ? 0.2f : 0.1f, width < 100 ? 5 : 10, rows,
			 ( vertical + ( width < 100 ? 0.1f : 0.04f ) ) * 0.5f };
}

// MP passes a fixed lifetime to the poly trap. Only the campaign's
// direct CPoly pointer permits attaching the secondary impact effect.
constexpr int GlassLifetime( bool arena, float draw ) {
	return arena ? 6000 : 3500 + int( draw * 1000 );
}

constexpr bool GlassImpact( bool arena, float draw ) {
	return !arena && draw > 0.95f;
}

constexpr float GlassAlpha( int age, int life = 6000 ) {
	return age >= life ? 0.0f : age * 100 <= life * 85 ? 0.15f : float( life - age ) / life;
}

constexpr bool GlassVisible( float forward, float distanceSqr, float nearCull = 24 ) {
	return forward >= 0.0f && distanceSqr >= nearCull * nearCull;
}

// Campaign CPoly rotates inside the visibility branch. The arena client
// updates moving fragments before it culls them for drawing.
constexpr bool GlassRotate( bool arena, bool visible, bool moved ) {
	return moved && ( arena || visible );
}

// Raven reuses the angular step across small frame time fluctuations.
constexpr int GlassAngularStep( bool arena, int previous, int elapsed ) {
	const int difference = elapsed > previous ? elapsed - previous : previous - elapsed;
	return difference > previous * ( arena ? 0.1f : 0.5f ) ? elapsed : previous;
}

// Outcast MP's second term multiplies velocity again, not acceleration.
constexpr float GlassTravel( bool outcastArena, float seconds ) {
	return outcastArena ? seconds + seconds * seconds * 0.5f : seconds;
}

constexpr bool SecondGlassFace( float first, float second ) {
	return second < first && second < 0.0f;
}
}
