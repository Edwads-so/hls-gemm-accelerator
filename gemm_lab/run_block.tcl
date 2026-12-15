# Batch run for the block matrix multiplication experiments (book section 7.3).
# Each config: {name  source  extra-cflags  run-cosim(0/1)}
# extra-cflags are passed to BOTH the design and the testbench,
# e.g. "-DBS_VAL=8" changes BLOCK_SIZE to 8 (see src_block/block_mm.h).
# To run only some configs:  VERSIONS="v7d" ./run_block.sh

set part xc7z020clg400-1

set configs [list \
    [list v7a      block_v7a.cpp  ""            0] \
    [list v7b      block_v7b.cpp  ""            0] \
    [list v7c      block_v7c.cpp  ""            0] \
    [list v7d      block_v7d.cpp  ""            1] \
    [list v7d_bs8  block_v7d.cpp  "-DBS_VAL=8"  1] \
    [list v7e      block_v7e.cpp  ""            0] \
]

set failed {}

foreach cfg $configs {
    set v      [lindex $cfg 0]
    set src    [lindex $cfg 1]
    set flags  [lindex $cfg 2]
    set cosim  [lindex $cfg 3]

    if {[info exists ::env(VERSIONS)] && [lsearch -exact $::env(VERSIONS) $v] < 0} {
        continue
    }

    puts "==================== $v ===================="
    open_project -reset prj_$v
    set_top blockmatmul
    if {$flags ne ""} {
        add_files src_block/$src -cflags $flags
        add_files -tb src_block/block_tb.cpp -cflags $flags
    } else {
        add_files src_block/$src
        add_files -tb src_block/block_tb.cpp
    }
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
