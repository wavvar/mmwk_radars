# MMWK TI radar projects

This repository contains standalone TI radar firmware projects and the source
closures needed to import them into Code Composer Studio.

The main documentation is in [`ti/README.md`](ti/README.md). It records the TI
Radar Toolbox source version, CCS product dependencies, the `RTB_ROOT` variable
used by the standalone 6843 projects, and the build steps for the xWR6843 and
xWRL6432 projects.

The current projects are:

- [`ti/people_counting`](ti/people_counting) for wall or side-mounted 6843 tracking.
- [`ti/people_counting_overhead`](ti/people_counting_overhead) for overhead 6843 tracking and counting.
- [`ti/out_of_box_6843`](ti/out_of_box_6843) for the 6843AOP Out-of-Box Demo.
- [`ti/xwrl6432_tracking`](ti/xwrl6432_tracking) for the 6432AOP tracking demo.
- [`ti/xwrl6432_presence`](ti/xwrl6432_presence) for the 6432AOP motion and presence demo.
