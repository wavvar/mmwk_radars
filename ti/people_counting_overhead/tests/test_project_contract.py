#!/usr/bin/env python3
"""Static contract checks for the standalone overhead 6843 project."""

from __future__ import annotations

import sys
import xml.etree.ElementTree as ET
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
XWR6843 = ROOT / "xwr6843"
PROJECT = XWR6843 / "firmware" / "overhead"
RTB = XWR6843 / "itb"

DSS_NAME = "overhead_3d_people_track_6843_dss"
MSS_NAME = "overhead_3d_people_track_6843_mss"


def fail(message: str) -> None:
    raise AssertionError(message)


def check_file(path: Path) -> None:
    if not path.is_file():
        fail(f"missing file: {path}")
    if path.is_symlink():
        fail(f"source tree must not contain filesystem symlink: {path}")


def check_projects() -> None:
    dss = PROJECT / f"{DSS_NAME}.projectspec"
    mss = PROJECT / f"{MSS_NAME}.projectspec"
    check_file(dss)
    check_file(mss)

    dss_root = ET.parse(dss).getroot()
    mss_root = ET.parse(mss).getroot()
    dss_project = dss_root.find("project")
    mss_project = mss_root.find("project")
    if dss_project is None or mss_project is None:
        fail("both projectspecs need a project element")
    if dss_project.get("name") != DSS_NAME:
        fail("unexpected overhead DSS project name")
    if mss_project.get("name") != MSS_NAME:
        fail("unexpected overhead MSS project name")
    imported = mss_root.find("import")
    if imported is None or imported.get("spec") != dss.name:
        fail("MSS must import the overhead DSS projectspec")
    if mss_project.get("references") != dss_project.get("name"):
        fail("MSS must reference the overhead DSS project")

    for path in (dss, mss):
        text = path.read_text(encoding="utf-8")
        if "RTB_INSTALL_DIR" in text or "MODIFIED_SDK3_DATAPATH" in text:
            fail(f"legacy Toolbox path variable remains in {path}")
        if "radar_toolbox_4_30_00_06" in text:
            fail(f"absolute Radar Toolbox path remains in {path}")
        if "${RTB_ROOT}" not in text:
            fail(f"RTB_ROOT is not used by {path}")
        if 'action="link"' in text:
            fail(f"project sources must be copied into the CCS workspace: {path}")

        for entry in ET.parse(path).getroot().findall(".//file"):
            source = entry.get("path")
            if not source:
                fail(f"file entry without a path in {path}")
            if source.startswith("${RTB_ROOT}/"):
                resolved = RTB / source.removeprefix("${RTB_ROOT}/")
            elif source.startswith("${"):
                continue
            else:
                resolved = PROJECT / source
            if not resolved.exists():
                fail(f"projectspect file entry does not exist: {source} from {path}")

    dss_text = dss.read_text(encoding="utf-8")
    mss_text = mss.read_text(encoding="utf-8")
    if "OVERHEAD_MOUNT_CONFIG" not in dss_text or "OVERHEAD_MOUNT_CONFIG" not in mss_text:
        fail("both projects must define OVERHEAD_MOUNT_CONFIG")
    if "mono ${COM_TI_MMWAVE_SDK_INSTALL_DIR}/packages/scripts/ImageCreator/out2rprc/out2rprc.exe" not in dss_text:
        fail("DSS post-build must use the Linux-compatible out2rprc invocation")
    if "${ConfigName}/overhead_3d_people_track_6843_dss.bin" not in mss_text:
        fail("MSS post-build must select the DSS output for the active configuration")
    if "/Debug/overhead_3d_people_track_6843_dss.bin" in mss_text:
        fail("MSS post-build must not hardcode the Debug DSS output")


def check_range_fft_and_layout() -> None:
    mss = PROJECT / "mss" / "mss_main.c"
    dss = PROJECT / "dss" / "dss_main.c"
    mss_text = mss.read_text(encoding="utf-8")
    dss_text = dss.read_text(encoding="utf-8")
    marker = "memset((void *)&objDetPreStartR4fCfg, 0, sizeof(objDetPreStartR4fCfg));"
    if marker not in mss_text:
        fail("Range DPU pre-start configuration must be cleared per sub-frame")
    for value in (
        "rangeFFTtuning.fftOutputDivShift = 1",
        "rangeFFTtuning.fftOutputDivShift = 2",
        "rangeFFTtuning.numLastButterflyStagesToScale = 2",
        "rangeFFTtuning.numLastButterflyStagesToScale = 1",
    ):
        if value not in mss_text:
            fail(f"missing Range FFT tuning assignment: {value}")
    if "#define BUILDFORMETHOD2" not in dss_text:
        fail("overhead DSS must retain Capon method 2 memory layout")


def check_itb() -> None:
    required = [
        RTB / "source/ti/common/cplx_types.h",
        RTB / "source/ti/common/mmwdemo_tlv.h",
        RTB / "source/ti/common/swpform.h",
        RTB / "custom_sdk_files/sdk3/dpc/capon3d/src/objectdetection.c",
        RTB / "custom_sdk_files/sdk3/dpc/objdetrangehwa/src/objdetrangehwa.c",
        RTB / "custom_sdk_files/sdk3/dpu/capon3d/src/radarProcess.c",
        RTB / "custom_sdk_files/sdk3/dpu/rangeprochwa/src/rangeprochwa.c",
        RTB / "custom_sdk_files/sdk3/dpu/trackerproc_overhead/src/trackerproc_3d.c",
        RTB / "custom_sdk_files/sdk3/dpu/trackerproc_overhead/src/height_detection.c",
        RTB / "custom_sdk_files/sdk3/dpu/trackerproc_overhead/packages/ti/alg/gtrack/gtrack.h",
        RTB / "custom_sdk_files/sdk3/dpu/trackerproc_overhead/packages/ti/alg/gtrack/lib/libgtrack3D.ae674",
        RTB / "custom_sdk_files/sdk3/dpu/trackerproc_overhead/packages/ti/alg/gtrack/lib/libgtrack3D.aer4f",
    ]
    for path in required:
        check_file(path)
    for path in RTB.rglob("*"):
        if path.is_symlink():
            fail(f"RTB resource tree must not contain filesystem symlink: {path}")


def check_chirps() -> None:
    expected = {
        "pt_6843_3d_aop_overhead_3m_radial.cfg",
        "pt_6843_3d_aop_overhead_3m_radial_low_bw.cfg",
        "pt_6843_3d_aop_overhead_3m_radial_staticRetention.cfg",
        "pt_6843_3d_ods_overhead_3m_radial.cfg",
        "pt_6843_3d_ods_overhead_3m_radial_low_bw.cfg",
        "pt_6843_3d_ods_overhead_3m_radial_staticRetention.cfg",
        "pt_6843_3d_ods_overhead_8m_60degtilt_staticRetention.cfg",
    }
    actual = {path.name for path in (XWR6843 / "chirps").glob("*.cfg")}
    if not expected.issubset(actual):
        fail(f"missing overhead chirp cfg files: {sorted(expected - actual)}")
    for path in (XWR6843 / "chirps").glob("*.cfg"):
        check_file(path)
        if "sensorPosition" not in path.read_text(encoding="utf-8"):
            fail(f"chirp cfg has no sensorPosition: {path}")


def main() -> int:
    check_projects()
    check_range_fft_and_layout()
    check_itb()
    check_chirps()
    print("PASS: standalone 6843 overhead People Counting project contract")
    return 0


if __name__ == "__main__":
    sys.exit(main())
