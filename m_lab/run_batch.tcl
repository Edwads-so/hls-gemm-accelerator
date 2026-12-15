# run_batch.tcl -- ONE Tcl script for every m-series batch (m, m5d, m5o, mv).
#
# Do not call this file directly; use ./run_batch.sh <batch> (it sets BATCH).
#   BATCH    = which config list to run: m | m5d | m5o | mv
#   VERSIONS = optional subset, e.g. VERSIONS="m0 m4"
#
# Flow per config (docs/METHODOLOGY.md §4): csim_design -> csynth_design -> cosim_design.
# EVERYTHING for one config (including open_project, set_part, create_clock)
# is inside one catch {}, so a failing config never aborts the rest of the batch
# (docs/METHODOLOGY.md §4).

set part  xc7z020clg400-1
set clock 10

set M_TB  src_m/gemm_m_tb.cpp
set MV_TB src_mv/gemm_mv_tb.cpp

# Each config: {name  design-source  testbench  extra-cflags  run-cosim(0/1)}
# extra-cflags (-D...) go to BOTH the design and the testbench.
set batches [dict create]

# m: baselines m0..m5 (rerun under 2026.1 so new results are comparable)
dict set batches m [list \
    [list m0      src_m/gemm_m0.cpp      $M_TB "" 1] \
    [list m1      src_m/gemm_m1.cpp      $M_TB "" 1] \
    [list m2      src_m/gemm_m2.cpp      $M_TB "" 1] \
    [list m3      src_m/gemm_m3.cpp      $M_TB "" 1] \
    [list m4      src_m/gemm_m4.cpp      $M_TB "" 1] \
    [list m5_u2   src_m/gemm_m5_u2.cpp   $M_TB "" 1] \
    [list m5_u4   src_m/gemm_m5_u4.cpp   $M_TB "" 1] \
    [list m5_u8   src_m/gemm_m5_u8.cpp   $M_TB "" 1] \
    [list m5_u16  src_m/gemm_m5_u16.cpp  $M_TB "" 1] \
]

# m5d: m5_uF + DEPENDENCE false on c_buffer (is the m5 dependence false?)
dict set batches m5d [list \
    [list m5d_u2  src_m/gemm_m5d_u2.cpp  $M_TB "" 1] \
    [list m5d_u4  src_m/gemm_m5d_u4.cpp  $M_TB "" 1] \
    [list m5d_u8  src_m/gemm_m5d_u8.cpp  $M_TB "" 1] \
    [list m5d_u16 src_m/gemm_m5d_u16.cpp $M_TB "" 1] \
]

# m5o: m5_uF + loop order k-i-j (outer product). Structural fix, no pragma tricks.
dict set batches m5o [list \
    [list m5o_u2  src_m/gemm_m5o_u2.cpp  $M_TB "" 1] \
    [list m5o_u4  src_m/gemm_m5o_u4.cpp  $M_TB "" 1] \
    [list m5o_u8  src_m/gemm_m5o_u8.cpp  $M_TB "" 1] \
    [list m5o_u16 src_m/gemm_m5o_u16.cpp $M_TB "" 1] \
]

# mv: wide 512-bit bus (hls::vector<float,16>)
dict set batches mv [list \
    [list m6   src_mv/gemm_m6.cpp   $MV_TB ""              1] \
    [list m7   src_mv/gemm_m7.cpp   $MV_TB ""              1] \
    [list m8   src_mv/gemm_m8.cpp   $MV_TB "-DTRANSPOSE_A" 1] \
    [list m8n  src_mv/gemm_m8n.cpp  $MV_TB "-DA_SCALAR"    1] \
]

if {![info exists ::env(BATCH)] || ![dict exists $batches $::env(BATCH)]} {
    puts "ERROR: set BATCH to one of: [dict keys $batches]"
    exit 1
}
set configs [dict get $batches $::env(BATCH)]

set failed {}
foreach cfg $configs {
    lassign $cfg v src tb flags cosim

    if {[info exists ::env(VERSIONS)] && [lsearch -exact $::env(VERSIONS) $v] < 0} {
        continue
    }

    # run_batch.sh reads these marker lines to know which projects ran
    puts "BATCH_CONFIG: $v"
    set t0 [clock seconds]

    if {[catch {
        open_project -reset prj_$v
        set_top gemm
        if {$flags ne ""} {
            add_files $src     -cflags $flags
            add_files -tb $tb  -cflags $flags
        } else {
            add_files $src
            add_files -tb $tb
        }
        open_solution -reset sol
        set_part $part
        create_clock -period $clock
        config_compile -pipeline_loops 0   ;# nothing is pipelined unless a pragma says so
        csim_design
        csynth_design
        if {$cosim} {
            cosim_design
        }
    } msg]} {
        puts "!!!!! $v FAILED: $msg"
        lappend failed $v
    }
    catch {close_project}
    puts "BATCH_TIME: $v [expr {[clock seconds] - $t0}] s"
}

if {[llength $failed] > 0} {
    puts "BATCH_FAILED: $failed"
} else {
    puts "BATCH_FAILED: none"
}
exit
