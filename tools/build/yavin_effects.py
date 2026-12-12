"""Import the Academy environment particle profiles into native BSE declarations."""
import re

# Retail shader names and image names differ. Respect the blend and clamp
# directives in shaders/effects.shader and shaders/gfx.shader.
IMAGES = {
    "gfx/effects/fire2": "gfx/effects/fire2.jpg",
    "gfx/effects/fire3": "gfx/effects/fire3.jpg",
    "gfx/effects/fire4": "gfx/effects/fire4.jpg",
    "gfx/misc/black_smoke2": "gfx/effects/black_smoke2.tga",
    "gfx/misc/steam": "gfx/misc/steam.jpg",
    "wake": "gfx/misc/splash.jpg",
}


def pair(text, field, default):
    values = numbers(text, field, default)
    if len(values) not in (1, 2):
        raise ValueError(field)
    return min(values), max(values)


def numbers(text, field, default):
    match = re.search(rf"(?im)^\s*{field}[ \t]+([^\n]+)", text)
    return list(map(float, match[1].split())) if match else default


def vector(values):
    return ",".join(f"{v:g}" for v in values)


def particle(text, name, index):
    # The source has a fixed 200 ms runner interval. BSE handles the
    # overlapping particle lifetimes after each emission.
    shaders = re.search(r"shaders\s*\[([^]]+)\]", text, re.I)[1].split()
    if not shaders or any(item not in IMAGES for item in shaders):
        raise ValueError(f"{name} unknown shader list {shaders}")
    size = re.search(r"(?i)\bsize\s*\{([^}]+)\}", text)[1]
    rgb = re.search(r"(?i)\brgb\s*\{([^}]+)\}", text)
    alpha = re.search(r"(?i)\balpha\s*\{([^}]+)\}", text)[1]
    life = pair(text, "life", [1000])
    count = pair(text, "count", [1])
    start = pair(size, "start", [1])
    end = pair(size, "end", start)
    fade = pair(alpha, "start", [1])
    final = pair(alpha, "end", [0])
    tint = numbers(rgb[1] if rgb else "", "start", [1] * 6)
    origin = numbers(text, "origin", [0] * 6)
    velocity = numbers(text, "velocity", [0] * 6)
    acceleration = numbers(text, "acceleration", [0] * 6)
    gravity = pair(text, "gravity", [0])
    if not all(len(v) == 6 for v in (origin, tint, velocity, acceleration)):
        raise ValueError(name)
    acceleration[2] += gravity[0]
    acceleration[5] += gravity[1]
    rotation = pair(text, "rotation", [0])
    for n, shader in enumerate(shaders):
        material = "jk3/env/" + shader.split("/")[-1]
        blend = "" if IMAGES[shader].endswith(".tga") else "blend add"
        yield f'emitter "{name}_{index}_{n}" {{ duration 0.2,0.2 count {vector(v / len(shaders) for v in count)}'
        yield f'sprite {{ duration {vector(v / 1000 for v in life)} {blend} material "{material}"'
        yield (f"start {{ position {{ box {vector(origin)} }} velocity {{ box {vector(velocity)} }} "
               f"acceleration {{ box {vector(acceleration)} }} rotate {{ box {vector(v / 360 for v in rotation)} }} "
               f"size {{ box {vector(v for v in start for _ in range(2))} }} "
               f"tint {{ box {vector(tint)} }} fade {{ box {vector(fade)} }} }}")
        yield "motion { size { envelope linear } fade { envelope linear } }"
        yield (f"end {{ size {{ box {vector(v for v in end for _ in range(2))} }} "
               f"fade {{ box {vector(final)} }} }}")
        yield "}"
        yield "}"


def generate(members, read):
    output = {}
    materials = []
    for shader, source in IMAGES.items():
        name = shader.split("/")[-1]
        image = "textures/jk3/env/" + source.split("/")[-1]
        output[image] = read(members[source])
        blend = "blend" if source.endswith(".tga") else "add"
        materials += ["jk3/env/" + name, "{", "translucent", "noShadows", "twoSided", "{",
                      "blend " + blend, "map " + image, "clamp", "vertexColor", "}", "}"]
    output["materials/jk3/env.mtr"] = ("\n".join(materials) + "\n").encode("ascii")
    for name in ("fire_wall", "waterfall_mist", "waterfall_splash"):
        source = read(members[f"effects/env/{name}.efx"]).decode("ascii").replace("\r", "")
        sections = re.split(r"(?im)^(?:Oriented)?Particle\s*\{", source)
        if sections[0].strip() or len(sections) != (2 if name == "waterfall_mist" else 3):
            raise ValueError(f"Unsupported particle profile {name}")
        lines = [f"effect effects/jk3/{name}", "{", "size 512"]
        for index, text in enumerate(sections[1:]):
            lines.extend(particle(text, name, index))
        output[f"effects/jk3/{name}.fx"] = ("\n".join(lines + ["}", ""])).encode("ascii")
    return output
