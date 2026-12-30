# TI 6843 Overhead People Counting

这是 TI Radar Toolbox 4.30.00.06 中 `Overhead_3D_People_Tracking` 的独立 6843 工程，面向顶部安装的人员检测、三维定位、跟踪和人数统计。

它和侧装工程 `people_counting` 使用相同的 Capon、Range DPU、tracker 和 GTRACK 源码闭包，但保留顶部安装所需的算法和参数。

## 目录结构

```text
xwr6843/
  chirps/                    # 顶部安装配置文件
  firmware/overhead/        # DSS + MSS projectspec 和应用源码
  itb/                      # 独立构建所需的 TI 公共文件和算法闭包
```

`itb/` 包含本工程实际使用的 `source/ti/common` 文件、Capon DPC/DPU、Range DPU、tracker runtime、GTRACK 头文件和 6843 的 GTRACK 库。CCS、MMWAVE SDK、Mathlib、DSPLib 和 TI 编译器仍由构建环境提供。

## 使用 build_radar.sh 构建

以下命令从 `mmwk_sdk` 根目录执行。

`ITB_ROOT` 是 projectspec 使用的 CCS 路径宏。它可以在命令行中指向随项目携带的 `itb/`，也可以指向另一个布局兼容的独立 ITB 目录。
`build_radar.sh` 会在本次 CCS 导入前临时绑定这个路径变量，构建结束后恢复原始 projectspec，因此源码文件中不会写入本机的绝对路径。

```bash
PEOPLE_ROOT="$(realpath ../mmwk_radars/ti/people_counting_overhead/xwr6843)"

ITB_ROOT="$PEOPLE_ROOT/itb" \
  ./scripts/build_radar.sh \
  --chip xwr6843 \
  --project-path "$PEOPLE_ROOT/firmware/overhead" \
  --project-name overhead_3d_people_track_6843 \
  --layout dual \
  --config Release \
  --artifact-dir "$PEOPLE_ROOT/build/Release"
```

需要替换 ITB 根目录时，只需修改 `ITB_ROOT`。构建器路径仍遵循 `build_radar.sh` 的既有规则，也可以显式增加 `--builder /path/to/mmwk_build`。

默认推荐的配置文件是 `pt_6843_3d_aop_overhead_3m_radial.cfg`。低带宽和静态保持配置也保留在同一目录中。

## 顶部安装工程的保留项

- 使用 `OVERHEAD_MOUNT_CONFIG`，DSS 侧启用 Capon method 2 的内存布局。
- 保留顶部安装的坐标系、传感器俯仰角和跟踪参数。
- 保留 AOP 和 ODS 的 3 米配置，以及 ODS 8 米、60 度倾角配置。
- Range FFT 预启动结构体在每个子帧配置前清零，并按 Range FFT 点数明确设置缩放参数。

## 来源和边界

- 应用源码来自 TI Radar Toolbox 4.30.00.06 的 `Industrial_and_Personal_Electronics/People_Tracking/Overhead_3D_People_Tracking/src/6843`。
- ITB 文件只包含本工程构建闭包，没有复制 Toolbox 的预编译 demo bin 和 HTML 文档。
- TI 源文件中的原始版权和许可说明保持不变。
