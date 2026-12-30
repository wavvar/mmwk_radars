# MMWK TI radar projects

This repository contains standalone TI 6843 people-counting projects that can
be built without a checkout of TI Radar Toolbox.

## Projects

- `ti/people_counting` is the wall or side-mount 3D people-tracking project.
- `ti/people_counting_overhead` is the ceiling or overhead 3D people-tracking
  project.

Each project carries its source, headers, GTRACK libraries, chirp profiles and
CCS `.projectspec` files. CCS, the TI mmWave SDK, Mathlib, DSPLib and TI
compilers remain external toolchain dependencies.

## Build

Run the SDK helper from the `mmwk_sdk` repository and point `ITB_ROOT` at the
project's bundled ITB directory.

```bash
PROJECT_ROOT="$(realpath ../mmwk_radars/ti/people_counting/xwr6843)"
ITB_ROOT="$PROJECT_ROOT/itb" \
  ./scripts/build_radar.sh \
  --chip xwr6843 \
  --project-path "$PROJECT_ROOT/firmware/side" \
  --project-name 3D_people_track_6843 \
  --layout dual \
  --config Release \
  --artifact-dir "$PROJECT_ROOT/build/Release"
```

The overhead project uses the same command shape with its `firmware/overhead`
directory and project name `overhead_3d_people_track_6843`.

`ITB_ROOT` is a CCS project variable. The SDK helper binds it for the build and
restores the project files after the build, so local absolute paths are not
stored in the source tree.
