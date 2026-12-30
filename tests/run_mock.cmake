if(NOT DEFINED MIRROR OR NOT DEFINED CHILD OR NOT DEFINED REPORT)
  message(FATAL_ERROR "missing test paths")
endif()
file(REMOVE "${REPORT}")
execute_process(COMMAND "${MIRROR}" --backend "${CHILD}" --player "${CHILD}"
  --benchmark --duration 2 --output "${REPORT}"
  RESULT_VARIABLE rc OUTPUT_VARIABLE log ERROR_VARIABLE err TIMEOUT 30)
message(STATUS "${log}\n${err}")
if(NOT rc EQUAL 0 OR NOT log MATCHES "MOCK_PIPE_OK")
  message(FATAL_ERROR "mock transport failed: ${rc}")
endif()
file(READ "${REPORT}" report)
string(JSON completed GET "${report}" completed)
string(JSON cpu_n GET "${report}" metrics cpu_pct_total samples)
string(JSON ram_n GET "${report}" metrics working_set_mib_sum samples)
if(NOT completed OR cpu_n LESS 1 OR ram_n LESS 1)
  message(FATAL_ERROR "benchmark did not complete or lacked process metrics")
endif()
# Refuse an existing benchmark path.
execute_process(COMMAND "${MIRROR}" --backend "${CHILD}" --player "${CHILD}" --benchmark --duration 2 --output "${REPORT}"
  RESULT_VARIABLE rc TIMEOUT 10)
if(rc EQUAL 0)
  message(FATAL_ERROR "existing output was accepted")
endif()
