#!/usr/bin/env python3
"""Static contract checks for the standalone 6843 People Counting project."""

from __future__ import annotations

import sys
import xml.etree.ElementTree as ET
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
XWR6843 = ROOT / "xwr6843"
PROJECT = XWR6843 / "firmware" / "side"
RTB = XWR6843 / "itb"


def fail(message: str) -> None:
    raise AssertionError(message)


def check_file(path: Path) -> None:
    if not path.is_file():
        fail(f"missing file: {path}")
    if path.is_symlink():
        fail(f"source tree must not contain filesystem symlink: {path}")


def check_projects() -> None:
    dss = PROJECT / "3D_people_track_6843_dss.projectspec"
    mss = PROJECT / "3D_people_track_6843_mss.projectspec"
    check_file(dss)
    check_file(mss)
    dss_root = ET.parse(dss).getroot()
    mss_root = ET.parse(mss).getroot()
    dss_project = dss_root.find("project")
    mss_project = mss_root.find("project")
    if dss_project is None or mss_project is None:
        fail("both projectspecs need a project element")
    if dss_project.get("name") != "3D_people_track_6843_dss":
        fail("unexpected DSS project name")
    if mss_project.get("name") != "3D_people_track_6843_mss":
        fail("unexpected MSS project name")
    imported = mss_root.find("import")
    if imported is None or imported.get("spec") != dss.name:
        fail("MSS must import the People Counting DSS projectspec")
    if mss_project.get("references") != dss_project.get("name"):
        fail("MSS must reference the DSS project")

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

    mss_text = mss.read_text(encoding="utf-8")
    if "/Debug/3D_people_track_6843_dss.bin" in mss_text:
        fail("MSS post-build still hardcodes the Debug DSS output")
    if "${ConfigName}/3D_people_track_6843_dss.bin" not in mss_text:
        fail("MSS post-build must select the DSS output for the active configuration")
    if "WALL_MOUNT_CONFIG" not in dss.read_text(encoding="utf-8") or "WALL_MOUNT_CONFIG" not in mss_text:
        fail("both projects must define WALL_MOUNT_CONFIG")

    for path in (dss, mss):
        root = ET.parse(path).getroot()
        for entry in root.findall(".//file"):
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
    chirps = sorted((XWR6843 / "chirps").glob("*.cfg"))
    if len(chirps) < 1:
        fail("at least one chirp cfg is required")
    if not (XWR6843 / "chirps" / "AOP_6m_default.cfg").is_file():
        fail("recommended AOP_6m_default.cfg is missing")


def check_range_fft() -> None:
    mss = PROJECT / "mss" / "mss_main.c"
    text = mss.read_text(encoding="utf-8")
    marker = "memset((void *)&objDetPreStartR4fCfg, 0, sizeof(objDetPreStartR4fCfg));"
    if marker not in text:
        fail("Range DPU pre-start configuration must be cleared per sub-frame")
    for value in (
        "rangeFFTtuning.fftOutputDivShift = 1",
        "rangeFFTtuning.fftOutputDivShift = 2",
        "rangeFFTtuning.numLastButterflyStagesToScale = 2",
        "rangeFFTtuning.numLastButterflyStagesToScale = 1",
    ):
        if value not in text:
            fail(f"missing Range FFT tuning assignment: {value}")


def main() -> int:
    check_projects()
    check_itb()
    check_chirps()
    check_range_fft()
    print("PASS: standalone 6843 People Counting project contract")
    return 0


if __name__ == "__main__":
    sys.exit(main())
