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
file(READ "${REPORT}" unchanged)
if(NOT unchanged STREQUAL report)
  message(FATAL_ERROR "existing output changed")
endif()

# A fresh pipeline must still work after each failure.
foreach(mode IN ITEMS disconnect player eof)
  set(ENV{MIRROR_FIXTURE} "${mode}")
  set(path "${REPORT}.${mode}")
  file(REMOVE "${path}")
  execute_process(COMMAND "${MIRROR}" --backend "${CHILD}" --player "${CHILD}"
    --benchmark --duration 10 --output "${path}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE log ERROR_VARIABLE err TIMEOUT 15)
  set(expected 1)
  if(mode STREQUAL "eof")
    set(expected 2)
  endif()
  if(NOT rc STREQUAL "${expected}" OR (NOT mode STREQUAL "player" AND NOT log MATCHES "MOCK_PIPE_OK"))
    message(FATAL_ERROR "${mode}: ${rc} ${log} ${err}")
  endif()
  file(READ "${path}" partial)
  string(JSON complete GET "${partial}" completed)
  string(JSON cpu_type TYPE "${partial}" metrics cpu_pct_total)
  if(complete OR NOT cpu_type STREQUAL "NULL")
    message(FATAL_ERROR "invalid partial report")
  endif()
endforeach()

# CreateProcess fails after the reader starts. A leaked reader holds the log pipe open.
set(bad "${REPORT}.invalid.exe")
file(WRITE "${bad}" "synthetic invalid executable")
execute_process(COMMAND "${MIRROR}" --backend "${bad}" --player "${CHILD}"
  RESULT_VARIABLE rc OUTPUT_VARIABLE log ERROR_VARIABLE err TIMEOUT 10)
file(REMOVE "${bad}")
if(NOT rc STREQUAL "1" OR NOT err MATCHES "CreateProcessW")
  message(FATAL_ERROR "unexpected launch failure result: ${rc} ${err}")
endif()

set(ENV{MIRROR_FIXTURE} "replay")
file(REMOVE "${REPORT}.replay")
file(WRITE "${REPORT}.synthetic" "fixture only")
execute_process(COMMAND "${MIRROR}" --player "${CHILD}" --replay "${REPORT}.synthetic"
  --benchmark --duration 2 --output "${REPORT}.replay"
  RESULT_VARIABLE rc TIMEOUT 12)
file(READ "${REPORT}.replay" replay)
string(JSON complete GET "${replay}" completed)
if(NOT rc STREQUAL "0" OR NOT complete)
  message(FATAL_ERROR "console-free replay did not close cleanly: ${rc}")
endif()
