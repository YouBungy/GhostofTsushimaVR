"""Compile the actual contact adapter with deterministic test-only mutex ownership.

Only Service's access visibility is changed in an isolated header copy. Production
acquisition, generation checks, geometry, solver and pose transaction are compiled
unchanged. No game, graphics device, installed files or settings are touched.
"""
import argparse
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--baseline", type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    source = args.baseline.resolve() if args.baseline else root / "mod/src"
    service = (source / "contact_service.h").read_text()
    assert service.count("class Service {") == 1
    service = service.replace("class Service {", "class Service { public: // isolated test visibility only")
    prepare_boundary = "auto scene=cache.prepare(*copy.batch,copy.request.epoch,copy.time);"
    assert service.count(prepare_boundary) == 1
    service = "void contactTestAfterPrepare();\n" + service.replace(
        prepare_boundary, prepare_boundary + "contactTestAfterPrepare();")
    (out / "contact_service_public.h").write_text(service)
    control = (root / "mod/src/contact_control.h").read_text()
    control = control.replace('"contact_service.h"', '"contact_service_public.h"')
    (out / "contact_control_public.h").write_text(control)
    adapter = (source / "contact_game.inc").read_text()
    commit_boundary = "const auto applied=workspace.apply("
    assert adapter.count(commit_boundary) == 1
    adapter = adapter.replace(commit_boundary,
        "if(contactTestRevokeBeforeCommit)contact_control::service.submit({});\n" + commit_boundary)
    (out / "contact_game_actual.inc").write_text(adapter)
    fixture = (root / "tools/contact_game_test.cpp").read_text().split("int main(){", 1)[0]
    fixture = fixture.replace('"../mod/src/contact_control.h"', '"contact_control_public.h"')
    fixture = fixture.replace('#include "../mod/src/contact_game.inc"',
        'static bool contactTestRevokeBeforeCommit=false;\n#include "contact_game_actual.inc"')
    fixture = fixture.replace('"../mod/src/', '"')
    fixture += (root / "tools/contact_contention_fixture.cpp").read_text()
    translation = out / "contact_contention_test.cpp"
    translation.write_text(fixture)
    exe = out / "contact_contention_test.exe"
    command = [str(args.compiler / "clang++.exe"), "-std=c++17", "-O2", "-static",
               "-I" + str(out), "-I" + str(root / "mod/src"), str(translation), "-o", str(exe)]
    if args.baseline:
        command.insert(1, "-DCONTACT_BASELINE")
    subprocess.run(command, check=True)
    cases = ["busy"] if args.baseline else ["busy", "stale", "disabled", "cut", "null", "changed",
                                            "prepare", "basis", "coverage", "pending", "inflight",
                                            "rollback", "bow", "throwable", "revoked_solve", "revoked_clear", "preparing",
                                            "replacement", "moved_replacement", "publication_inflight"]
    results = []
    for case in cases:
        result = subprocess.run([str(exe), case], capture_output=True, text=True)
        results.append(result.stdout + result.stderr)
        (out / "results.txt").write_text("".join(results))
        print(results[-1], end="")
        if result.returncode:
            raise SystemExit(result.returncode)


if __name__ == "__main__":
    main()
