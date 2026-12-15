# Batch run: C simulation + C synthesis (+ optional C/RTL cosim) per config.
# Each config: {name  source  testbench  extra-cflags  run-cosim(0/1)}
# extra-cflags passes macros to the design file, e.g. "-DN=64"; "" = none
# Each config gets its own project folder prj_<name>; old folders are kept.
# To run only some configs:  VERSIONS="v4 v5c" ./run.sh

set part xc7z020clg400-1

set configs [list \
    [list v0      gemm_v0.cpp        gemm_tb.cpp       ""               0] \
    [list v1      gemm_v1.cpp        gemm_tb.cpp       ""               0] \
    [list v2      gemm_v2.cpp        gemm_tb.cpp       ""               0] \
    [list v3      gemm_v3.cpp        gemm_tb.cpp       ""               1] \
    [list v4      gemm_v4.cpp        gemm_tb_float.cpp ""               1] \
    [list v5a     gemm_v5a.cpp       gemm_tb_float.cpp ""               0] \
    [list v5b     gemm_v5b.cpp       gemm_tb_float.cpp ""               0] \
    [list v5c     gemm_v5c.cpp       gemm_tb_float.cpp ""               1] \
    [list v6_u2   gemm_v6_u2.cpp     gemm_tb.cpp       ""               0] \
    [list v6_u4   gemm_v6_u4.cpp     gemm_tb.cpp       ""               0] \
    [list v6_u8   gemm_v6_u8.cpp     gemm_tb.cpp       ""               0] \
    [list v6_u16  gemm_v6_u16.cpp    gemm_tb.cpp       ""               0] \
]

set failed {}

foreach cfg $configs {
    set v      [lindex $cfg 0]
    set src    [lindex $cfg 1]
    set tb     [lindex $cfg 2]
    set flags  [lindex $cfg 3]
    set cosim  [lindex $cfg 4]

    if {[info exists ::env(VERSIONS)] && [lsearch -exact $::env(VERSIONS) $v] < 0} {
        continue
    }

    puts "==================== $v ===================="
    open_project -reset prj_$v
    set_top gemm
    if {$flags ne ""} {
        add_files src/$src -cflags $flags
    } else {
        add_files src/$src
    }
    add_files -tb src/$tb
    open_solution -reset sol
    set_part $part
    create_clock -period 10
    config_compile -pipeline_loops 0

    if {[catch {
        csim_design
        csynth_design
        if {$cosim} {
            cosim_design
        }
    } msg]} {
        puts "!!!!! $v FAILED: $msg"
        lappend failed $v
    }
    close_project
}

if {[llength $failed] > 0} {
    puts "Configs that failed: $failed"
} else {
    puts "All configs finished."
}
exit
