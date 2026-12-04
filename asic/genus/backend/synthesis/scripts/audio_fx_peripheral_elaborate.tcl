# Elaboracao do audio_fx_peripheral.

set PROJECT_DIR $env(PROJECT_DIR)
set TECH_DIR $env(TECH_DIR)
set HDL_NAME $env(HDL_NAME)

set BEST_LIB_OPERATING_CONDITION PVT_1P32V_0C
set WORST_LIB_OPERATING_CONDITION PVT_0P9V_125C
set WORST_LIST {slow_vdd1v0_basicCells.lib}
set BEST_LIST  {fast_vdd1v2_basicCells.lib}
set LEF_LIST   {gsclib045_tech.lef gsclib045_macro.lef}
set QRC_LIST ${TECH_DIR}/gpdk045_v_6_0/qrc/rcworst/qrcTechFile

source ${PROJECT_DIR}/backend/synthesis/scripts/common/path.tcl
source ${SCRIPT_DIR}/common/tech.tcl

set RPT_ELAB_DIR ${BACKEND_DIR}/synthesis/reports_elaboration
file mkdir ${RPT_ELAB_DIR}

set_db init_hdl_search_path ${RTL_DIR}
set_db hdl_track_filename_row_col true
set_db auto_ungroup none

set rtl_files {
    audio_fx_types_pkg.sv
    low_pass_filter.sv
    hard_clipper.sv
    bitcrusher.sv
    delay_controller.sv
    audio_delay.sv
    audio_volume.sv
    audio_fx_core.sv
    delay_memory_model.sv
    audio_fx_peripheral.sv
}

read_hdl -language sv $rtl_files
elaborate ${HDL_NAME}
set_top_module ${HDL_NAME}

check_design -unresolved ${HDL_NAME} > ${RPT_ELAB_DIR}/${HDL_NAME}_check_design.rpt
check_library > ${RPT_ELAB_DIR}/${HDL_NAME}_check_library.rpt

puts "GENUS ELABORATION COMPLETED"
puts "REPORTS=${RPT_ELAB_DIR}"

exit
