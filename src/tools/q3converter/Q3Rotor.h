#pragma once

namespace q3converter {
// SP_func_rotating sends a ten-bit percentage. CG_Mover treats zero as
// unscaled. Bake it into model2, never into the brush or its collision.
constexpr float RotorModelScale( float percent ) {
	return percent < 1 ? 1.0f : ( percent >= 1023 ? 1023 : int( percent ) ) / 100.0f;
}
}
