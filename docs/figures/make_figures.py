#!/usr/bin/env python3
"""Generate the README figures as plain SVG (no third-party packages).

All numbers come from m_lab/results/2026.1/results_*.txt (cosim cycles,
estimated clock) and m_lab/results/2023.1/results_m_2023.1_excerpt.txt.
Wall-clock time = cosim cycles x max(10 ns, estimated clock).

    python3 docs/figures/make_figures.py      # writes journey.svg, clock_for_ii.svg
"""
import math, os

HERE = os.path.dirname(os.path.abspath(__file__))
INK, GREY, RED, MUTED, LINE = "#1f2328", "#b8bec6", "#e8452c", "#59636e", "#d8dee4"
FONT = "Helvetica, Arial, sans-serif"

def us(cycles, clk_ns=10.0):
    """Wall-clock microseconds at max(10 ns, estimated clock)."""
    return cycles * max(10.0, clk_ns) / 1000.0

def fmt(v):
    return f"{v/1000:.2f} ms" if v >= 1000 else (f"{v:.1f} µs" if v < 100 else f"{v:.0f} µs")

def logx(v, lo, hi, x0, w):
    return x0 + (math.log10(v) - math.log10(lo)) / (math.log10(hi) - math.log10(lo)) * w

def svg(width, height, body):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
            f'viewBox="0 0 {width} {height}" font-family="{FONT}">'
            f'<rect width="100%" height="100%" rx="10" fill="#ffffff"/>{body}</svg>\n')

def axis(x0, w, y, lo, hi, ticks):
    out = []
    for t, lab in ticks:
        x = logx(t, lo, hi, x0, w)
        out.append(f'<line x1="{x:.1f}" y1="52" x2="{x:.1f}" y2="{y}" stroke="{LINE}"/>'
                   f'<text x="{x:.1f}" y="{y+18}" font-size="12" fill="{MUTED}" text-anchor="middle">{lab}</text>')
    return "".join(out)

TICKS = [(10, "10 µs"), (100, "100 µs"), (1000, "1 ms"), (10000, "10 ms")]

# ---------- Figure 1: optimization journey (wall-clock per 32x32 GEMM) ----------
J = [  # label, detail, cycles, est clock (ns), timing met?
    ("m0", "naive: every access goes to DDR", 732249, 7.30, True),
    ("m1", "on-chip BRAM buffers (load, compute, store)", 371825, 7.30, True),
    ("m3", "pipeline inner loop (fadd recurrence)", 34864, 47.44, False),
    ("m4", "loop interchange i-k-j, II = 1", 34870, 7.40, True),
    ("m5o_u16", "outer-product order, 16 MACs/cycle", 4150, 7.30, True),
    ("m7", "+ 512-bit AXI bus", 2229, 7.30, True),
]
def journey():
    W, x0, w, top, rh = 860, 290, 400, 60, 46
    lo, hi = 10, 20000
    H = top + rh * len(J) + 56
    b = [f'<text x="24" y="34" font-size="18" font-weight="700" fill="{INK}">Time per 32×32 float GEMM, Vitis HLS 2026.1 cosim</text>',
         axis(x0, w, top + rh * len(J), lo, hi, TICKS)]
    base = us(J[0][2], J[0][3])
    for i, (n, d, cyc, clk, ok) in enumerate(J):
        y = top + i * rh
        t = us(cyc, clk)
        xe = logx(t, lo, hi, x0, w)
        col = INK if ok else RED
        b.append(f'<text x="24" y="{y+20}" font-size="14" font-weight="700" fill="{INK}">{n}</text>'
                 f'<text x="24" y="{y+37}" font-size="12" fill="{MUTED}">{d}</text>'
                 f'<rect x="{x0}" y="{y+10}" width="{xe-x0:.1f}" height="20" rx="3" fill="{col}"/>'
                 f'<text x="{xe+8:.1f}" y="{y+25}" font-size="13" fill="{INK}">{fmt(t)}'
                 f'{"" if i == 0 else f" · {base/t:.0f}×"}{"" if ok else " (clock 47 ns)"}</text>')
    b.append(f'<text x="24" y="{H-14}" font-size="12" fill="{MUTED}">Time = cosim cycles × max(10 ns, estimated clock). '
             f'Red = timing not met. Speed-ups relative to m0.</text>')
    return svg(W, H, "".join(b))

# ---------- Figure 2: cycles can lie (apparent vs actual time) ----------
C = [  # label, cycles, est clock
    ("m5_u2 · 2023.1 (II = 4)", 67825, 9.094),
    ("m5_u2 · 2026.1 (II = 1)", 18478, 101.281),
    ("m5_u8 · 2026.1 (II = 1)", 6190, 101.281),
    ("m5_u16 · 2026.1 (II = 1)", 4142, 100.583),
    ("m5o_u16 · 2026.1 (II = 1)", 4150, 7.30),
    ("m7 · 2026.1 (II = 1)", 2229, 7.30),
]
def clock_for_ii():
    W, x0, w, top, rh = 860, 250, 430, 60, 48
    lo, hi = 10, 5000
    H = top + rh * len(C) + 70
    b = [f'<text x="24" y="34" font-size="18" font-weight="700" fill="{INK}">"II = 1" bought with a 101 ns clock: apparent vs actual time</text>',
         axis(x0, w, top + rh * len(C), lo, hi, TICKS[:3])]
    for i, (n, cyc, clk) in enumerate(C):
        y = top + i * rh
        a, r = us(cyc), us(cyc, clk)
        bad = clk > 10.0
        xa, xr = logx(a, lo, hi, x0, w), logx(r, lo, hi, x0, w)
        b.append(f'<text x="24" y="{y+27}" font-size="13" fill="{INK}">{n}</text>'
                 f'<rect x="{x0}" y="{y+8}" width="{xa-x0:.1f}" height="13" rx="2" fill="{GREY}"/>'
                 f'<rect x="{x0}" y="{y+24}" width="{xr-x0:.1f}" height="13" rx="2" fill="{RED if bad else INK}"/>'
                 f'<text x="{xr+8:.1f}" y="{y+35}" font-size="12" fill="{INK}">{fmt(r)}'
                 f'{f"  (clock {clk:.0f} ns)" if bad else ""}</text>')
    ly = H - 34
    b.append(f'<rect x="24" y="{ly-10}" width="14" height="10" fill="{GREY}"/><text x="44" y="{ly}" font-size="12" fill="{MUTED}">apparent: cycles × 10 ns</text>'
             f'<rect x="230" y="{ly-10}" width="14" height="10" fill="{INK}"/><text x="250" y="{ly}" font-size="12" fill="{MUTED}">actual, timing met</text>'
             f'<rect x="400" y="{ly-10}" width="14" height="10" fill="{RED}"/><text x="420" y="{ly}" font-size="12" fill="{MUTED}">actual, fadd squeezed to 1 cycle (timing failed)</text>'
             f'<text x="24" y="{H-12}" font-size="12" fill="{MUTED}">Same source code for both m5_u2 rows. Log scale.</text>')
    return svg(W, H, "".join(b))

for name, fn in (("journey.svg", journey), ("clock_for_ii.svg", clock_for_ii)):
    with open(os.path.join(HERE, name), "w") as f:
        f.write(fn())
    print("wrote", name)
