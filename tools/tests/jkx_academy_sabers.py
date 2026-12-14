"""Exercise Academy saber configuration in the existing Yavin profile."""
from jkx_academy_force import PROFILE, ROOT, RUNTIME, Path, argparse, native_run, re


def run(q4):
    text = (RUNTIME / "jkx/def/jk3_sabers.def").read_text()
    entries = dict(re.findall(r"entityDef jk3_saber_(\w+) \{([^}]*)\}", text))
    assert len(entries) == 29 and "yoda" not in entries
    for name, body in entries.items():
        fields = dict(re.findall(r'"([^"]+)" "([^"]*)"', body))
        if name == "empty":
            assert "hilt" not in fields and fields["saberLength"] == "0"
            continue
        model = fields["hilt"].removesuffix("_model")
        assert (RUNTIME / f"jkx/models/jk3/{model}.md5mesh").is_file(), model
        for blade in range(1, int(fields.get("numBlades", "1")) + 1):
            assert len(fields[f"blade{blade}_axis"].split()) == 9
            assert len(fields[f"blade{blade}_origin"].split()) == 3
    name = "academy-saber-config"
    cfg = PROFILE / "jkx/configs/academy_sabers.cfg"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1",
                "com_skipLoadingContinue 1", "devmap jk3/yavin1b", "waitMsec 10000", "notarget",
                "give all", "pm_thirdPerson 1", "testWeaponScope weapon_saber", "waitMsec 1800",
                "saber single_2 single_3", "saberColor 1 green", "saberColor 2 purple", "waitMsec 1400",
                "screenshot sabpair", "saberAttackCycle", "waitMsec 400", "saber dual_1",
                "saberColor 1 blue orange", "waitMsec 1200", "screenshot sabstaff",
                "saberBlade 1 2 0", "waitMsec 400", "saberAttackCycle", "saber yoda",
                "saber dual_1 single_2", "saber", "waitMsec 500", "saveGame sab_config_probe",
                "waitMsec 1200", "saber single_1", "waitMsec 400", "loadGame sab_config_probe",
                "waitMsec 2200", "saber", "waitMsec 400", "quit"]
    if cfg.exists():
        raise FileExistsError(cfg)
    try:
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        (PROFILE / (name + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", name, ["+exec", "configs/" + cfg.name],
                         180, visible=True)
    finally:
        cfg.unlink(missing_ok=True)
    rows = [line for line in log.splitlines() if "Academy saber [" in line]
    print("\n".join(rows))
    assert "SABER_EXTRA slot=2 blade=1 length=40.0 radius=3.0" in log
    assert log.count("SABER_EXTRA slot=1 blade=2 length=32.0 radius=3.0") >= 3
    assert "blades=1/1 style=6 colors=green/" in rows[2] and rows[2].endswith("/purple")
    assert "blades=1/0 style=2" in rows[3]
    assert "blades=1/0 style=2" in rows[6]
    assert "Saber selection rejected [yoda]" in log and "Saber selection rejected [dual_1]" in log
    assert "blades=3/0 style=7 colors=blue/orange" in rows[-1] and rows[-1] == rows[-3]


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
