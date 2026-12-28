// Copyright (C) 2026 JKX
// Included as native GLSL by Vulkan and a string literal by the GL backends.
SKY_CLOUD_GLSL(
// Raven's R_InitSkyTexCoords intersects each cube grid ray with a
// spherical shell. Coordinates are angles in radians, before tcMod.
vec2 cloudPoint(vec3 ray, float height) {
    const float radius = 4096.0;
    float a = dot(ray, ray);
    float b = radius * ray.z;
    float p = (sqrt(b * b + a * height * (2.0 * radius + height)) - b) / a;
    vec3 n = normalize(ray * p + vec3(0.0, 0.0, radius));
    return acos(clamp(n.xy, -1.0, 1.0));
}

vec2 skyCloudUV(vec3 d, float height) {
    // Invert MakeSkyVec in the sky surface's camera-relative frame.
    // FillCloudBox covers four sides and the top, excluding the floor.
    vec3 ad = abs(d);
    vec3 axis;
    vec3 s;
    vec3 t;
    if (ad.z > max(ad.x, ad.y)) {
        if (d.z < 0.0) discard;
        axis = vec3(0, 0, 1);
        s = vec3(0, -1, 0);
        t = vec3(-1, 0, 0);
    } else if (ad.x >= ad.y) {
        axis = vec3(sign(d.x), 0, 0);
        s = vec3(0, -axis.x, 0);
        t = vec3(0, 0, 1);
    } else {
        axis = vec3(0, sign(d.y), 0);
        s = vec3(axis.y, 0, 0);
        t = vec3(0, 0, 1);
    }

    // Reconstruct the two FillCloudySkySide triangles per 8x8 cell.
    // Interpolate on the cube plane so the aperture's original depth
    // and tessellation cannot distort the cloud texture.
    vec2 grid = vec2(dot(d, s), dot(d, t)) * (4.0 / dot(d, axis));
    vec2 cell = clamp(floor(grid), -4.0, 3.0);
    vec2 f = grid - cell;
    vec3 corner = axis * 4.0 + s * cell.x + t * cell.y;
    vec2 u = cloudPoint(corner + s, height);
    vec2 v = cloudPoint(corner + t, height);
    vec2 st;
    if (f.x + f.y <= 1.0) {
        st = u * f.x + v * f.y + cloudPoint(corner, height) * (1.0 - f.x - f.y);
    } else {
        st = u * (1.0 - f.y) + v * (1.0 - f.x) + cloudPoint(corner + s + t, height) * (f.x + f.y - 1.0);
    }
    return st;
}
)
