# TI 6843 Overhead People Counting

这是 TI Radar Toolbox 4.30.00.06 中 `Overhead_3D_People_Tracking` 的独立 6843 工程，面向顶部安装的人员检测、三维定位、跟踪和人数统计。

它和侧装工程 `people_counting` 使用相同的 Capon、Range DPU、tracker 和 GTRACK 源码闭包，但保留顶部安装所需的算法和参数。

## 目录结构

```text
xwr6843/
  chirps/                    # 顶部安装配置文件
  firmware/overhead/         # DSS + MSS projectspec 和应用源码
  itb/                       # 随仓库提供的源码、头文件和库闭包
```

## 依赖

源码基线是 TI Radar Toolbox 4.30.00.06 的
`Industrial_and_Personal_Electronics/People_Tracking/Overhead_3D_People_Tracking`。
CCS 中需要安装项目声明的 TI mmWave SDK 03.05.00.04、SYS/BIOS 6.73.01.01、
TI Mathlib C674x、TI DSPLIB C64Px/C674x、C6000 CGT 8.3.3 和 ARM CGT 16.9.6.LTS。

工程源码和 ITB 闭包已经在本目录中。CCS 不需要访问 Toolbox 的源码目录，
但建议保留 TI Radar Toolbox 4.30.00.06 作为配置、调参文档和源版本对照。

## 在 CCS 中导入和构建

1. 在 CCS 的 `Window > Preferences > Code Composer Studio > Products` 中确认依赖产品已经安装。
2. 在 `Window > Preferences > Code Composer Studio > Build > Variables` 中建立类型为 **Path** 的 `ITB_ROOT`，值为本目录的 `xwr6843/itb` 绝对路径。
3. 选择 `Project > Import CCS Projects`，浏览到 `xwr6843/firmware/overhead`。
4. 导入 `overhead_3d_people_track_6843_mss.projectspec`。它会同时导入同目录的 DSS 工程。
5. 检查 DSS 和 MSS 两个项目的 `Properties > Build > Variables`，确认 `ITB_ROOT` 已解析到本目录的 `itb`。
6. 将活动配置设为 `Release`，先构建 `overhead_3d_people_track_6843_dss`，再构建 `overhead_3d_people_track_6843_mss`。
7. 构建完成后，MSS 后置步骤会生成 `overhead_3d_people_track_6843_demo.bin`。

工程文件通过 `${ITB_ROOT}` 引用 ITB。不要把该变量指向 TI Toolbox 的旧
`custom_sdk_files` 目录，也不要把本机绝对路径写回 projectspec。

默认推荐的配置文件是 `pt_6843_3d_aop_overhead_3m_radial.cfg`。低带宽和静态保持配置也保留在同一目录中。

## 顶部安装工程的保留项

- 使用 `OVERHEAD_MOUNT_CONFIG`，DSS 侧启用 Capon method 2 的内存布局。
- 保留顶部安装的坐标系、传感器俯仰角和跟踪参数。
- 保留 AOP 和 ODS 的 3 米配置，以及 ODS 8 米、60 度倾角配置。
- Range FFT 预启动结构体在每个子帧配置前清零，并按 Range FFT 点数明确设置缩放参数。

## 来源和边界

- 应用源码来自 TI Radar Toolbox 4.30.00.06 的 `Industrial_and_Personal_Electronics/People_Tracking/Overhead_3D_People_Tracking/src/6843`。
- ITB 文件只包含本工程实际构建闭包，没有复制 Toolbox 的预编译 demo bin 和 HTML 文档。
- TI 源文件中的原始版权和许可说明保持不变。
