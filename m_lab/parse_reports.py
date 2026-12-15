#!/usr/bin/env python3
"""Summarize csynth.xml + cosim.rpt reports into one table.
Usage:  python3 parse_reports.py                 -> every prj_* folder here
        python3 parse_reports.py prj_m4 prj_m7   -> only these projects
"""
import glob, os, sys
import xml.etree.ElementTree as ET

def txt(node, path, default="-"):
    if node is None:
        return default
    v = node.findtext(path)
    return v.strip() if v and v.strip() else default

def lat_range(lat):
    """'min~max' when best and worst case differ, otherwise one number."""
    lo, hi = txt(lat, "Best-caseLatency"), txt(lat, "Worst-caseLatency")
    return hi if lo == hi else lo + "~" + hi

def cosim_result(prj):
    """From the C/RTL cosim report: 'Pass/<avg latency>/<total cycles>' or '-'.
    total = cycles for the WHOLE testbench run (all calls of the function)."""
    for f in glob.glob(os.path.join(prj, "*", "sim", "report", "*cosim.rpt")):
        for line in open(f, errors="ignore"):
            if "Verilog" in line or "VHDL" in line:
                cells = [c.strip() for c in line.split("|") if c.strip()]
                # the report has one row per RTL language; skip the one not simulated (NA)
                if len(cells) >= 2 and cells[1] not in ("Pass", "Fail"):
                    continue
                # cells: RTL, Status, lat min, lat avg, lat max,
                #        interval min, avg, max, total execution time
                if len(cells) >= 9:
                    return "/".join([cells[1], cells[3], cells[8]])
                if len(cells) >= 4:
                    return cells[1] + "/" + cells[3]
                return " ".join(cells[1:3])
    return "-"

rows, loops = [], []
for prj in (sys.argv[1:] or sorted(glob.glob("prj_*"))):
    ver = prj[len("prj_"):]
    files = glob.glob(os.path.join(prj, "*", "syn", "report", "csynth.xml"))
    if not files:
        rows.append([ver, "no report"] + ["-"] * 8)
        continue
    root = ET.parse(files[0]).getroot()
    perf = root.find(".//PerformanceEstimates")
    lat = perf.find("SummaryOfOverallLatency") if perf is not None else None
    tim = perf.find("SummaryOfTimingAnalysis") if perf is not None else None
    res = root.find(".//AreaEstimates/Resources")
    dsp = txt(res, "DSP")
    if dsp == "-":
        dsp = txt(res, "DSP48E")
    rows.append([ver,
                 lat_range(lat),
                 cosim_result(prj),
                 txt(lat, "Interval-max"),
                 txt(tim, "EstimatedClockPeriod"),
                 dsp, txt(res, "BRAM_18K"), txt(res, "FF"), txt(res, "LUT"),
                 txt(res, "URAM")])
    ll = perf.find("SummaryOfLoopLatency") if perf is not None else None
    if ll is not None:
        for lp in ll.iter():
            if lp is ll or lp.find("TripCount") is None:
                continue
            loops.append([ver, lp.tag, txt(lp, "TripCount"),
                          txt(lp, "IterationLatency"),
                          txt(lp, "PipelineII"), txt(lp, "Latency")])

def table(header, data):
    w = [max(len(str(r[i])) for r in [header] + data) for i in range(len(header))]
    line = lambda r: "  ".join(str(c).ljust(w[i]) for i, c in enumerate(r))
    print(line(header)); print("  ".join("-" * x for x in w))
    for r in data: print(line(r))

if not rows:
    sys.exit("No prj_* folders found. Run ./run.sh first.")
print("\n=== Overall (cycles; clock target 10 ns) ===")
table(["ver", "latency", "cosim(st/avg/total)", "interval", "est_clk(ns)", "DSP", "BRAM18K", "FF", "LUT", "URAM"], rows)
if loops:
    print("\n=== Loops ===")
    table(["ver", "loop", "trip", "iter_lat", "II", "latency"], loops)
