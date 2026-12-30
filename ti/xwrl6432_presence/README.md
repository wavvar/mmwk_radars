# TI xWRL6432 AOP Motion and Presence Demo

This project is the AOP Motion and Presence Detection Demo from TI Radar
Toolbox 4.30.00.06. It provides the xWRL6432 presence resource used by the RDF
`radarl64xx` family.

## Layout

```text
xwrl6432/
  chirps/                    # Presence configuration
  firmware/                  # CCS ProjectSpec and boot-image makefile
  source/                    # Application source copied from the Toolbox
  custom_sdk_files/sdk5/     # TI datapath and driver source closure
```

The project uses TI MMWAVE-L-SDK 05.05.04.02 and TI Arm Clang. The application
source and the Toolbox SDK5 custom datapath files are included in this project.

## CCS build

1. Install TI MMWAVE-L-SDK 05.05.04.02, SysConfig and the TI Arm Clang compiler in CCS.
2. Select `Project > Import CCS Projects` and open `xwrl6432/firmware`.
3. Import `presence_and_motion_detection_xwrl6432_AOP.projectspec`.
4. Select the `Release` configuration and choose `Build Project`.
5. The post-build step generates `motion_and_presence_detection_demo_aop.Release.appimage`.

The RDF configuration is `chirps/presence.cfg`.
