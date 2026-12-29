# Copyright (C) 2026 JKX
"""Check the shared startup scripts packaged for Outcast and Academy."""
import argparse
from pathlib import Path
from zipfile import ZipFile


def verify_icarus(reference):
    """Check helper contracts once in their startup unit, independent of generated callback bodies."""
    events_path = "scripts/common/icarus_events.script"
    with ZipFile(reference) as pack:
        events = pack.read(events_path).decode("ascii")
        helpers = pack.read("scripts/common/icarus.script").decode("ascii")
    if helpers.count(f'#include "{events_path}"') != 1 or "scriptEvent " in helpers:
        raise ValueError("Shared ICARUS helpers must import the native event declarations once")
    for signature in (
        "float setNamedLeader( string target )", "float jkxSetViewEntity( string target )",
        "float jkxViewTarget( string target )", "float setCaptureGoal( string target )",
        "float jkxWatchTarget( string target )", "float setNamedEnemy( string target )",
        "void jkxWait( float seconds )", "entity jkxFindTag( string tag )",
        "float jkxWaitForParm( float slot )", "void useNamedTarget( string target, string source )",
    ):
        if events.count(f"scriptEvent {signature};") != 1:
            raise ValueError(f"Missing or duplicated ICARUS event {signature}")
    for name, sequence in {
        "JoinGroup": ("owner.jkxCallTask( name, 1 )", "sys.waitFrame()"),
        "PollLocation": ("owner.jkxMatchLocation( label ) == 1", "sys.waitFrame()"),
        "JoinNavGoal": ('owner.getKey( "navgoal_serial" ) != serial', "status = owner.jkxNavGoalStatus( goal )",
                        "return status > 0;"),
        "Teleport": ("while ( moved == 0 )", "sys.wait( 0.1 );", "moved = owner.jkxTryTeleport( dest );"),
        "SetTaggedOrigin": ("entity marker = sys.jkxOwnerTag( owner, tag );", "if ( !owner || !marker )",
                            "owner.jkxSetScriptOrigin( marker.getOrigin() )"),
        "ClaimTeleport": ('owner.setKey( "script_move_task", "" )', 'owner.setKey( "roff_assignment", "" )'),
        "Place": ('slot = "navgoal_serial"; status = owner.jkxTryTeleport( dest )',
                  "else { request = jkxIcarusClaimTeleport( owner ); }", "thread jkxIcarusRetryPlacement("),
        "RetryPlacement": ("owner.getFloatKey( slot ) != request", "owner.jkxRetrySolid()"),
    }.items():
        definition = f" jkxIcarus{name}( entity owner"
        if helpers.count(definition) != 1:
            raise ValueError(f"Missing or duplicated ICARUS helper {name}")
        body = helpers.split(definition)[1].split("\n}", 1)[0]
        if name == "SetTaggedOrigin" and 'marker.getFloatKey( "ref_tag" )' in body:
            raise ValueError("Tagged actor placement must use the marker origin directly")
        for token in sequence:
            _, matched, body = body.partition(token)
            if not matched:
                raise ValueError(f"Missing or reordered ICARUS operation in {name}: {token}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, required=True)
    args = parser.parse_args()
    verify_icarus(args.build_dir / "content/jkx/jkx.pk4")
    print("Verified shared ICARUS declarations and task helpers")


if __name__ == "__main__":
    main()
