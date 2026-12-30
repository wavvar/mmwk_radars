# TI 6843 Overhead People Counting

This is the standalone 6843 project derived from TI Radar Toolbox 4.30.00.06
`Overhead_3D_People_Tracking` for overhead-mounted people detection, 3D
localization, tracking and counting.

It shares the Capon, Range DPU, tracker and GTRACK source closure with the side
project while retaining the overhead-specific algorithms and parameters.

## Layout

```text
xwr6843/
  chirps/                    # Overhead chirp profiles
  firmware/overhead/         # DSS and MSS projectspecs and application source
  itb/                       # Standalone source, headers and library closure
```

The exact TI Toolbox version, CCS dependencies, `RTB_ROOT` setup, import flow
and build procedure are documented in [`ti/README.md`](../README.md).

The recommended chirp profile is
`chirps/pt_6843_3d_aop_overhead_3m_radial.cfg`. Low-bandwidth and static
retention profiles are also included.

The overhead project retains the following behavior from the TI application.

- `OVERHEAD_MOUNT_CONFIG` and the Capon method 2 memory layout.
- Overhead coordinate, sensor pitch and tracker parameters.
- AOP and ODS 3 m profiles plus the ODS 8 m, 60 degree tilt profile.
- Per-subframe Range FFT pre-start clearing and explicit Range FFT scaling.

The application source corresponds to
`Industrial_and_Personal_Electronics/People_Tracking/Overhead_3D_People_Tracking/src/6843`
in TI Radar Toolbox 4.30.00.06. The bundled RTB resource directory contains only the files used
by this project. It does not include the Toolbox prebuilt demo image or HTML
documentation.
