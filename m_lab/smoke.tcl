# smoke.tcl -- 1-minute check BEFORE launching a long batch (docs/METHODOLOGY.md §4).
#   Step 1: set_part / create_clock / config_compile work (license + part OK)
#   Step 2: csim of m7 (hls::vector code compiles and gives correct C results)
# Prints SMOKE_PART_OK / SMOKE_CSIM_OK, or SMOKE_..._FAIL with the error.
if {[catch {
    open_project -reset prj_smoke
    set_top gemm
    add_files src_mv/gemm_m7.cpp
    add_files -tb src_mv/gemm_mv_tb.cpp
    open_solution -reset sol
    set_part xc7z020clg400-1
    create_clock -period 10
    config_compile -pipeline_loops 0
} msg]} {
    puts "SMOKE_PART_FAIL: $msg"
    exit 1
}
puts "SMOKE_PART_OK"
if {[catch {csim_design} msg]} {
    puts "SMOKE_CSIM_FAIL: $msg"
} else {
    puts "SMOKE_CSIM_OK"
}
catch {close_project}
exit
