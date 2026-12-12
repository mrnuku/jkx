"""Update hidden point declarations in existing Kejim exports without rebuilding geometry."""

import hashlib
import json
import re
import zipfile

from launch_play import ROOT, check_campaign


MARKER = re.compile(
    rb'(?m)^"classname" "func_static"\r?\n"name" "q3_(?:combat_point|navgoal|look_point|'
    rb'camera_path|aim_prop|ref_tag)_[^"\r\n]+"\r?\n[^{}]*?(?=^\})'
)


def point_class(match):
    entity = match[0]
    if any(key not in entity for key in (b'"hide" "1"', b'"solid" "0"', b'"origin"', b'"q3_source_entity"')):
        return entity
    if b'"model"' in entity:
        return entity
    return entity.replace(b'"func_static"', b'"info_map_marker"', 1)


def refresh(root):
    check_campaign(root)
    with zipfile.ZipFile(root / "jkx/jkx.pk4") as package:
        if b"entityDef info_map_marker " not in package.read("def/script_runner.def"):
            raise ValueError("Stage the matching JKX package first")
    receipt = root / "campaign.json"
    manifest = json.loads(receipt.read_bytes())
    changes = {}
    for name in manifest["maps"].values():
        for suffix in (".map", "_no_solid_leaves.map"):
            path = root / f"jkx/maps/{name}{suffix}"
            if not path.is_file():
                continue
            source = path.read_bytes()
            result = MARKER.sub(point_class, source)
            if result == source:
                continue
            changes[path] = (source, result)
            if suffix == ".map":
                key = path.relative_to(root).as_posix()
                manifest["outputSha256"][key] = hashlib.sha256(result).hexdigest()
            print(path.name, result.count(b'"info_map_marker"') - source.count(b'"info_map_marker"'))
    if not changes:
        return
    changes[receipt] = (receipt.read_bytes(), (json.dumps(manifest, indent=2) + "\n").encode())
    written = []
    try:
        for path, (source, data) in changes.items():
            if path.read_bytes() != source:
                raise ValueError(f"Changed during refresh: {path}")
            path.write_bytes(data)
            written.append(path)
        check_campaign(root)
    except BaseException:
        for path in reversed(written):
            path.write_bytes(changes[path][0])
        raise


if __name__ == "__main__":
    refresh(ROOT / ".install")
