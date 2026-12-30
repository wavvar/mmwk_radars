# TI radar projects

The code under this directory is derived from Texas Instruments Radar Toolbox
**4.30.00.06**. The repository keeps the source files, headers, GTRACK
archives, chirp profiles and CCS `.projectspec` files required by the standalone
projects. TI copyright and license notices remain in the source files.

The source baselines are:

- `Industrial_and_Personal_Electronics/People_Tracking/3D_People_Tracking`
  for [`people_counting`](people_counting).
- `Industrial_and_Personal_Electronics/People_Tracking/Overhead_3D_People_Tracking`
  for [`people_counting_overhead`](people_counting_overhead).
- `Out_Of_Box_Demo` for [`out_of_box_6843`](out_of_box_6843) and
  [`xwrl6432_tracking`](xwrl6432_tracking).
- `Industrial_and_Personal_Electronics/Motion_and_Presence_Detection` for
  [`xwrl6432_presence`](xwrl6432_presence).

The projects do not require a separate Toolbox source checkout through their
project files. The Toolbox version above is the source, configuration and tuning
baseline. Keep that release available when comparing source changes, chirp
profiles or tuning documentation.

## Project layout

```text
ti/
  README.md
  people_counting/             # xWR6843 side-mounted 3D tracking
  people_counting_overhead/    # xWR6843 overhead 3D tracking
  out_of_box_6843/             # xWR6843AOP Out-of-Box Demo
  xwrl6432_tracking/           # xWRL6432AOP tracking demo
  xwrl6432_presence/           # xWRL6432AOP motion and presence demo
```

The 6843 people-counting projects carry their custom Capon and Range DPU,
tracker, common headers, GTRACK headers and GTRACK libraries under `itb/`.
The 6843 Out-of-Box project uses the registered TI mmWave SDK product for its
standard SDK source and libraries. The 6432 Presence project carries the
Toolbox SDK5 custom datapath and driver source under `custom_sdk_files/sdk5`.

## xWR6843 projects

This section covers the current 6843 import and build flow. The projects are
imported and built in the CCS graphical interface through TI `.projectspec`
files.

### CCS dependencies

Install these products and tools in CCS before importing a project. The exact
versions below come from the project specifications.

| Dependency | Version or requirement | Used by |
| --- | --- | --- |
| TI Radar Toolbox | 4.30.00.06 source and configuration baseline | All projects |
| TI mmWave SDK | 03.05.00.04 for people counting, 03.06.00.00-LTS for OOB | 6843 projects |
| TI SYS/BIOS | 6.73.01.01 | 6843 projects |
| TI Mathlib C674x | Installed and registered in CCS | 6843 DSS |
| TI DSPLIB C64Px / C674x | Installed and registered in CCS | 6843 projects |
| TI C6000 Code Generation Tools | 8.3.3 | 6843 DSS |
| TI ARM Code Generation Tools | 16.9.6.LTS | 6843 MSS |

CCS must be able to discover these products from its Products configuration.
TI documents the product registration requirement for ProjectSpec imports in
[ProjectSpecs in Code Composer Studio](https://software-dl.ti.com/ccs/esd/documents/ccs_projectspecs.html).

### Set the RTB_ROOT path variable

`RTB_ROOT` is the CCS Path variable used by the standalone 6843 people-counting
projects to locate their bundled resource tree. Set it before importing those
projects so CCS can resolve their projectspec file entries.

1. Open `Window > Preferences > Code Composer Studio > Build > Variables`.
2. Add a variable named `RTB_ROOT` with type **Path**.
3. Set it to the absolute path of the selected project's `itb/` directory.

Use one value per project. The side project uses
`ti/people_counting/xwr6843/itb`, and the overhead project uses
`ti/people_counting_overhead/xwr6843/itb`.

Do not point `RTB_ROOT` at the old Toolbox `custom_sdk_files` directory. The
standalone resource trees in this repository are the intended inputs.

### Import and build the people-counting projects

1. Start CCS and select a workspace.
2. Confirm the required products appear in `Window > Preferences > Code Composer Studio > Products`.
3. Select `Project > Import CCS Projects`.
4. Browse to one of these directories.

   - Side mount: `ti/people_counting/xwr6843/firmware/side`
   - Overhead mount: `ti/people_counting_overhead/xwr6843/firmware/overhead`

5. Import the MSS `.projectspec`. Its `<import>` entry brings the matching DSS project into the workspace. If CCS lists both projectspec files, select both.
6. Check `Properties > Build > Variables` for both DSS and MSS projects and confirm `RTB_ROOT` resolves to the selected project's `itb/` directory.
7. Select `Project > Build Configurations > Set Active > Release`.
8. Build DSS, then build MSS. The MSS post-build steps combine the MSS image, RadarSS image and DSS image into the complete radar firmware.

The generated firmware names are:

- Side mount: `3D_people_track_6843_demo.bin`
- Overhead mount: `overhead_3d_people_track_6843_demo.bin`

### Import and build the 6843 Out-of-Box project

1. Install the TI mmWave SDK and ARM compiler products declared by the ProjectSpec.
2. Select `Project > Import CCS Projects` and open `ti/out_of_box_6843/xwr6843/firmware`.
3. Import `out_of_box_6843_aop.projectspec`.
4. Select the `Debug` configuration and choose `Build Project`.
5. The post-build steps generate `out_of_box_6843_aop.bin`.

The recommended configuration is `ti/out_of_box_6843/xwr6843/chirps/out_of_box_6843_aop.cfg`.

The people-counting projects also retain `Debug`, and the overhead DSS project
retains a low-bandwidth configuration. Use matching MSS, DSS and chirp
configuration names for those profiles.

## xWRL6432 projects

The 6432 projects use TI MMWAVE-L-SDK and TI Arm Clang. The current local build
uses MMWAVE-L-SDK **05.05.04.02**.

### Import and build the AOP tracking project

1. Install MMWAVE-L-SDK and the TI Arm Clang compiler in CCS.
2. Select `Project > Import CCS Projects` and open `ti/xwrl6432_tracking/xwrl6432/firmware`.
3. Import `mmwave_demo_oob_xwrl6432_aop.projectspec`.
4. Select `Release` and choose `Build Project`.
5. The post-build step generates `mmwave_demo.Release.appimage`.

The RDF tracking configuration is
`ti/xwrl6432_tracking/xwrl6432/chirps/ti_6432aop_tracking.cfg`.

### Import and build the AOP Presence project

1. Install MMWAVE-L-SDK 05.05.04.02, SysConfig and the TI Arm Clang compiler in CCS.
2. Select `Project > Import CCS Projects` and open `ti/xwrl6432_presence/xwrl6432/firmware`.
3. Import `presence_and_motion_detection_xwrl6432_AOP.projectspec`.
4. Select `Release` and choose `Build Project`.
5. The post-build step generates `motion_and_presence_detection_demo_aop.Release.appimage`.

The RDF presence configuration is
`ti/xwrl6432_presence/xwrl6432/chirps/presence.cfg`.

The 6843 Vital Signs resource in RDF remains prebuilt-only. TI Radar Toolbox
4.30.00.06 includes the 6843 Vital Signs binary and configuration but does not
include a 6843 Vital Signs source projectspec, so no buildable source project
was added for it.
