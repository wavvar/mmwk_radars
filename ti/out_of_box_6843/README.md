# TI 6843 Out-of-Box Demo

This project is the xWR6843AOP Out-of-Box Demo from TI Radar Toolbox
4.30.00.06. It provides the standard 6843 point-cloud firmware used by the
`radar68xx` RDF resource.

## Layout

```text
xwr6843/
  chirps/                    # AOP chirp configuration
  firmware/                  # CCS ProjectSpec
```

The application source and TI libraries are supplied by the registered TI
mmWave SDK product in CCS. The project specification is kept here so the exact
TI example and build configuration remain reproducible.

## CCS build

1. Install the TI mmWave SDK and compiler products declared by the ProjectSpec.
2. Select `Project > Import CCS Projects` and open `xwr6843/firmware`.
3. Import `out_of_box_6843_aop.projectspec`.
4. Select the `Debug` configuration and choose `Build Project`.
5. The post-build steps generate `out_of_box_6843_aop.bin`.

The recommended RDF configuration is `chirps/out_of_box_6843_aop.cfg`.
