cmake_minimum_required(VERSION 3.28)
project(demos CXX)

# Motor local con AE_ENGINE_DIR o fijo con AE_ENGINE_GIT_TAG.
set(AE_ENGINE_DIR "" CACHE PATH "AwesomeEngine checkout consumed by this project")
set(AE_ENGINE_GIT_REPOSITORY "" CACHE STRING "AwesomeEngine repository fetched with FetchContent")
set(AE_ENGINE_GIT_TAG "" CACHE STRING "Fixed AwesomeEngine tag or commit (never a moving branch)")

if(AE_ENGINE_DIR)
  if(NOT EXISTS "${AE_ENGINE_DIR}/cmake/AwesomeEngineProject.cmake")
    message(FATAL_ERROR "AE_ENGINE_DIR='${AE_ENGINE_DIR}' is not an AwesomeEngine checkout (cmake/AwesomeEngineProject.cmake is missing)")
  endif()
  add_subdirectory("${AE_ENGINE_DIR}" "${CMAKE_BINARY_DIR}/AwesomeEngine")
elseif(AE_ENGINE_GIT_REPOSITORY AND AE_ENGINE_GIT_TAG)
  if(AE_ENGINE_GIT_TAG MATCHES "^(main|master|develop|HEAD)$")
    message(FATAL_ERROR "AE_ENGINE_GIT_TAG must be a fixed tag or commit, not the moving branch '${AE_ENGINE_GIT_TAG}'")
  endif()
  include(FetchContent)
  FetchContent_Declare(awesome_engine GIT_REPOSITORY "${AE_ENGINE_GIT_REPOSITORY}" GIT_TAG "${AE_ENGINE_GIT_TAG}")
  FetchContent_MakeAvailable(awesome_engine)
else()
  message(FATAL_ERROR "AwesomeEngine was not found. Pass -DAE_ENGINE_DIR=<engine checkout> for local development, "
                      "or -DAE_ENGINE_GIT_REPOSITORY=<url> -DAE_ENGINE_GIT_TAG=<fixed tag or commit>. "
                      "The installed package mode (find_package) is not published yet.")
endif()

# Ejecutable con el menú del motor y las escenas propias.
ae_add_project(demos)

# Pruebas del registro, el menú, la entrada y los ciclos.
include(CTest)
if(BUILD_TESTING)
  ae_add_project_test(demos.registry PROJECT demos SOURCES Tests/RegistryTests.cpp LABELS "demos;headless")
  # Comprueba que las demos leen la entrada solo por el motor.
  ae_add_project_test(demos.input PROJECT demos SOURCES Tests/InputTests.cpp LABELS "demos;headless")
  target_compile_definitions(demos_input PRIVATE DEMOS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  # Ciclos del menú a cada juego sin crecer ni tocar récords.
  if(WIN32)
    ae_add_project_test(demos.cycles PROJECT demos SOURCES Tests/CyclesTests.cpp LABELS "demos")
    target_link_libraries(demos_cycles PRIVATE awesome_engine_project_factory psapi)
    set_tests_properties(demos.cycles PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
  endif()
endif()

# Sonda de rendimiento del menú y el Runner, fuera de CTest.
if(AE_PERFORMANCE_PROBES AND WIN32)
  ae_add_project_probe(demos_menu_runner_probe PROJECT demos SOURCES Tests/Performance/MenuRunnerProbe.cpp)
endif()