# TI 6843 People Counting

这是 TI Radar Toolbox 4.30.00.06 中 `3D_People_Tracking` 的独立 6843 工程，目标是墙装或侧装场景的人体检测、定位、跟踪和人数统计。

本目录不使用 `Overhead_3D_People_Tracking` 工程。上游源码中的 `trackerproc_overhead` 目录名是该 People Counting 工程实际引用的 tracker 实现路径，为了保持 TI 的 include 路径和 ABI，目录名在独立副本中保留。

## 目录结构

```text
xwr6843/
  chirps/                    # TI 3D People Tracking cfg
  firmware/side/             # DSS + MSS projectspec 和应用源码
  itb/                       # 独立构建所需的 TI 公共文件和算法闭包
```

`itb/` 包含本工程实际使用的 `source/ti/common` 文件、Capon DPC/DPU、Range DPU、tracker runtime、GTRACK 头文件和 6843 的 GTRACK 库。CCS、MMWAVE SDK、Mathlib、DSPLib 和 TI 编译器仍由构建环境提供。

## 使用 build_radar.sh 构建

以下命令从 `mmwk_sdk` 根目录执行。

`ITB_ROOT` 是 projectspec 使用的 CCS 路径宏。它可以在命令行中指向随项目携带的 `itb/`，也可以指向另一个布局兼容的独立 ITB 目录。
`build_radar.sh` 会在本次 CCS 导入前临时绑定这个路径变量，构建结束后恢复原始 projectspec，因此源码文件中不会写入本机的绝对路径。

```bash
PEOPLE_ROOT="$(realpath ../mmwk_radars/ti/people_counting/xwr6843)"

ITB_ROOT="$PEOPLE_ROOT/itb" \
  ./scripts/build_radar.sh \
  --chip xwr6843 \
  --project-path "$PEOPLE_ROOT/firmware/side" \
  --project-name 3D_people_track_6843 \
  --layout dual \
  --config Release \
  --artifact-dir "$PEOPLE_ROOT/build/Release"
```

需要替换 ITB 根目录时，只需修改 `ITB_ROOT`。构建器路径仍遵循 `build_radar.sh` 的既有规则，也可以显式增加 `--builder /path/to/mmwk_build`。

默认推荐的配置文件是 `chirps/AOP_6m_default.cfg`。其他 AOP、ISK 和 ODS 配置保留在同一目录中。

## 来源和边界

- 应用源码来自 TI Radar Toolbox 4.30.00.06 的 `Industrial_and_Personal_Electronics/People_Tracking/3D_People_Tracking/src/6843`。
- ITB 文件只包含本工程构建闭包，没有复制 Toolbox 的预编译 demo bin 和 HTML 文档。
- TI 源文件中的原始版权和许可说明保持不变。
