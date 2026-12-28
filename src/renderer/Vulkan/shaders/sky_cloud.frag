#version 450
// Copyright (C) 2026 JKX
#extension GL_GOOGLE_include_directive : require

layout(binding = 0) uniform sampler2D cloudImage;
layout(location = 0) in vec3 fragTexDir;
layout(location = 0) out vec4 outColor;

layout(push_constant) uniform GuiPushConstants {
    mat4 mvp;
    vec4 stageColor;
    vec4 texMatrixS;
    vec4 texMatrixT;
    vec4 params;
} pc;

#define SKY_CLOUD_GLSL(body) body
#include "../../SkyCloud.glsl"

void main() {
    vec2 st = skyCloudUV(fragTexDir, pc.params.x);
    vec4 uv = vec4(st, 0.0, 1.0);
    outColor = texture(cloudImage, vec2(dot(uv, pc.texMatrixS), dot(uv, pc.texMatrixT))) * pc.stageColor;
}
