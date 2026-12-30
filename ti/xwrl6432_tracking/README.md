# TI xWRL6432 AOP Tracking Demo

This project is the xWRL6432AOP mmWave Out-of-Box Tracking Demo from TI Radar
Toolbox 4.30.00.06. It is the source project for the RDF
`ti_6432aop_tracking.appimage` resource.

## Layout

```text
xwrl6432/
  chirps/                    # AOP tracking chirp configuration
  firmware/                  # CCS ProjectSpec and boot-image makefile
```

The project uses the registered TI MMWAVE-L-SDK product and TI Arm Clang
compiler. The boot-image makefile keeps the normal appimage generation flow and
uses the non-authenticated image that matches the RDF resource role.

## CCS build

1. Install TI MMWAVE-L-SDK 05.05.x and the TI Arm Clang compiler in CCS.
2. Select `Project > Import CCS Projects` and open `xwrl6432/firmware`.
3. Import `mmwave_demo_oob_xwrl6432_aop.projectspec`.
4. Select the `Release` configuration and choose `Build Project`.
5. The post-build step generates `mmwave_demo.Release.appimage`.

The recommended RDF configuration is `chirps/ti_6432aop_tracking.cfg`.
