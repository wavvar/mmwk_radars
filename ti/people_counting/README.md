# TI 6843 People Counting

This is the standalone 6843 project derived from TI Radar Toolbox 4.30.00.06
`3D_People_Tracking` for wall-mounted or side-mounted people detection,
localization and tracking.

This project keeps the upstream `trackerproc_overhead` directory name because
the original People Counting application uses that tracker implementation path
for its include structure and ABI. It does not use the separate
`Overhead_3D_People_Tracking` application.

## Layout

```text
xwr6843/
  chirps/                    # 3D People Tracking chirp profiles
  firmware/side/             # DSS and MSS projectspecs and application source
  itb/                       # Standalone source, headers and library closure
```

The exact TI Toolbox version, CCS dependencies, `RTB_ROOT` setup, import flow
and build procedure are documented in [`ti/README.md`](../README.md).

The recommended chirp profile is `chirps/AOP_6m_default.cfg`. Other AOP, ISK
and ODS profiles are kept in the same directory.

The application source corresponds to
`Industrial_and_Personal_Electronics/People_Tracking/3D_People_Tracking/src/6843`
in TI Radar Toolbox 4.30.00.06. The bundled RTB resource directory contains only the files used
by this project. It does not include the Toolbox prebuilt demo image or HTML
documentation.
