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

The projects do not reference a Toolbox source checkout through the project
files. The Toolbox version above is the source, configuration and tuning
baseline. Keep that Toolbox release available when comparing source changes,
chirp profiles or tuning documentation.

## Project layout

```text
ti/
  README.md
  people_counting/
    xwr6843/
      chirps/
      firmware/side/
      itb/
  people_counting_overhead/
    xwr6843/
      chirps/
      firmware/overhead/
      itb/
```

Each `itb/` directory is the self-contained source and library closure for its
project. It includes the custom Capon and Range DPU code, tracker code, common
headers, GTRACK headers and 6843 GTRACK libraries.

## xWR6843 projects

This section describes the current 6843 import and build flow. The projects are
imported and built in the CCS graphical interface through the TI
`.projectspec` files.

### CCS dependencies

Install the following products and tools in CCS before importing a project.
The versions are the ones declared in the project specifications.

| Dependency | Version or requirement | Used by |
| --- | --- | --- |
| TI Radar Toolbox | 4.30.00.06 source and configuration baseline | Both projects |
| TI mmWave SDK | 03.05.00.04 (`com.ti.MMWAVE_SDK`) | Both projects |
| TI SYS/BIOS | 6.73.01.01 | Both projects |
| TI Mathlib C674x | Installed and registered in CCS | DSS |
| TI DSPLIB C64Px / C674x | Installed and registered in CCS | DSS and MSS |
| TI C6000 Code Generation Tools | 8.3.3 | DSS |
| TI ARM Code Generation Tools | 16.9.6.LTS | MSS |

CCS must be able to discover these products from its Products configuration.
TI documents the product registration requirement for ProjectSpec imports in
[ProjectSpecs in Code Composer Studio](https://software-dl.ti.com/ccs/esd/documents/ccs_projectspecs.html).

### Set the ITB_ROOT path variable

`ITB_ROOT` is a CCS Path variable that points to the bundled ITB directory.
Set it before importing the projects so CCS can resolve the files listed in the
`.projectspec` files.

1. Open `Window > Preferences > Code Composer Studio > Build > Variables`.
2. Add a variable named `ITB_ROOT` with type **Path**.
3. Set its value to the absolute path of the project ITB directory.

Use one value per project. For example, the side project uses
`ti/people_counting/xwr6843/itb`, and the overhead project uses
`ti/people_counting_overhead/xwr6843/itb`.

Do not point `ITB_ROOT` at the old Toolbox `custom_sdk_files` directory. The
standalone ITB closures in this repository are the intended input.

### Import the 6843 projects

1. Start CCS and select a workspace.
2. Confirm the products above appear in `Window > Preferences > Code Composer Studio > Products`.
3. Select `Project > Import CCS Projects`.
4. Browse to one of these directories.

   - Side mount: `ti/people_counting/xwr6843/firmware/side`
   - Overhead mount: `ti/people_counting_overhead/xwr6843/firmware/overhead`

5. Import the MSS `.projectspec` file. Its `<import>` entry brings the matching DSS project into the workspace. If CCS lists both projectspec files, select both.
6. Check `Properties > Build > Variables` for both DSS and MSS projects and confirm that `ITB_ROOT` resolves to the selected project directory.

CCS reads the ProjectSpec and generates workspace projects. The source entries
use `action="copy"`, so the source files are copied into the generated CCS
project during import and the repository files remain unchanged. The official
CCS menu flow is described in [ProjectSpecs in Code Composer Studio](https://software-dl.ti.com/ccs/esd/documents/ccs_projectspecs.html).

### Build the 6843 projects

1. Select `Project > Build Configurations > Set Active > Release`.
2. Build the DSS project.
3. Build the MSS project after DSS completes. The MSS post-build steps combine the MSS image, RadarSS image and DSS image into the complete radar firmware.
4. Check the CCS Console for compiler and linker errors.

The generated firmware names are:

- Side mount: `3D_people_track_6843_demo.bin`
- Overhead mount: `overhead_3d_people_track_6843_demo.bin`

`Debug` is also available. The overhead DSS projectspec retains a low-bandwidth
configuration. Use matching MSS, DSS and chirp configuration names when using
that profile.

Recommended chirp profiles are `AOP_6m_default.cfg` for the side project and
`pt_6843_3d_aop_overhead_3m_radial.cfg` for the overhead project. Additional
AOP, ISK and ODS profiles remain under each project's `chirps/` directory.

## xWRL6432 projects

A dedicated 6432 section will be added here when the xWRL6432 projects are
introduced. It will document the required TI products, CCS import paths, build
configurations, output names and chirp profiles for that device family.
