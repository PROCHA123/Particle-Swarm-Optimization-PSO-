# ==============================================================================
# CMakeLists.txt - Configuracion principal de compilacion para pso-cpp
# ==============================================================================
# QUE hace: Define los targets del proyecto (pso_lib, pso_tests, y en fases
#           posteriores pso_app y pso_bench), las banderas de compilacion C++17,
#           hilos, CTest y soporte para AddressSanitizer / UBSan.
# POR QUE existe: Permite compilar de forma reproducible en Linux, macOS y
#                 Windows con CMake >= 3.16 sin depender de un IDE concreto.
# REQUISITO: Ingenieria basica (CMake >= 3.16, C++17, -Wall -Wextra -Wpedantic,
#            Threads, CTest, target asan).
# RESPONSABLE: Integrante A (Arquitectura / Build / Core).
# ==============================================================================

cmake_minimum_required(VERSION 3.16)

project(pso-cpp
    VERSION 1.0.0
    DESCRIPTION "Biblioteca y aplicacion de consola de Particle Swarm Optimization en C++17"
    LANGUAGES CXX
)

# ------------------------------------------------------------------------------
# Estandar C++17 obligatorio y sin extensiones propietarias (-std=c++17)
# ------------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Por defecto compilamos en Release si el usuario no especifico CMAKE_BUILD_TYPE
# (para generadores de configuracion unica como Ninja o Make).
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Tipo de compilacion (Debug, Release, RelWithDebInfo)" FORCE)
endif()

# ------------------------------------------------------------------------------
# Hilos del sistema (pthread en Linux/macOS, hilos nativos en Windows)
# ------------------------------------------------------------------------------
find_package(Threads REQUIRED)

# ------------------------------------------------------------------------------
# Banderas de advertencia estrictas + opcion de Sanitizers (ASan + UBSan)
# ------------------------------------------------------------------------------
option(ENABLE_ASAN "Compilar con AddressSanitizer y UndefinedBehaviorSanitizer" OFF)
option(ENABLE_UBSAN "Compilar solo con UndefinedBehaviorSanitizer (util si el toolchain no incluye libasan)" OFF)

add_library(pso_compile_options INTERFACE)

if(MSVC)
    target_compile_options(pso_compile_options INTERFACE /W4 /EHsc)
    if(ENABLE_ASAN)
        target_compile_options(pso_compile_options INTERFACE /fsanitize=address /Zi)
    endif()
else()
    target_compile_options(pso_compile_options INTERFACE -Wall -Wextra -Wpedantic)
    if(ENABLE_ASAN)
        # -g -O1 conserva trazas de pila legibles y buen rendimiento bajo ASan/UBSan
        target_compile_options(pso_compile_options INTERFACE -fsanitize=address,undefined -g -O1 -fno-omit-frame-pointer)
        target_link_options(pso_compile_options INTERFACE -fsanitize=address,undefined)
    elseif(ENABLE_UBSAN)
        target_compile_options(pso_compile_options INTERFACE -fsanitize=undefined -g -O1 -fno-omit-frame-pointer)
        target_link_options(pso_compile_options INTERFACE -fsanitize=undefined)
    elseif(MINGW)
        # En MinGW enlazamos estaticamente libstdc++/libgcc/winpthread para que los .exe
        # funcionen sin depender de tener las DLL de MinGW en el PATH del sistema.
        target_link_options(pso_compile_options INTERFACE -static)
    endif()
endif()

# ------------------------------------------------------------------------------
# Biblioteca principal: pso_lib
# ------------------------------------------------------------------------------
set(PSO_LIB_SOURCES
    src/Exceptions.cpp
    src/Rastrigin.cpp
    src/Sphere.cpp
    src/Rosenbrock.cpp
    src/Ackley.cpp
    src/FunctionFactory.cpp
    src/Random.cpp
    src/PSOConfig.cpp
    src/Result.cpp
    src/Particle.cpp
    src/Swarm.cpp
    src/Topology.cpp
    src/SequentialPSO.cpp
    src/ThreadPool.cpp
    src/ParallelPSO.cpp
    src/ResultLog.cpp
    src/Checkpoint.cpp
    src/ConfigParser.cpp
)

add_library(pso_lib STATIC ${PSO_LIB_SOURCES})
target_include_directories(pso_lib
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_link_libraries(pso_lib
    PUBLIC
        Threads::Threads
        pso_compile_options
)

# ------------------------------------------------------------------------------
# Aplicacion de consola: pso_app
# ------------------------------------------------------------------------------
add_executable(pso_app src/main.cpp)
target_link_libraries(pso_app PRIVATE pso_lib)

# ------------------------------------------------------------------------------
# Benchmark de rendimiento: pso_bench
# ------------------------------------------------------------------------------
add_executable(pso_bench bench/benchmark.cpp)
target_link_libraries(pso_bench PRIVATE pso_lib)

# ------------------------------------------------------------------------------
# Pruebas unitarias (CTest) - sin dependencias externas
# ------------------------------------------------------------------------------
enable_testing()

set(PSO_TEST_SOURCES
    tests/test_main.cpp
    tests/test_vec.cpp
    tests/test_exceptions.cpp
    tests/test_functions.cpp
    tests/test_pso.cpp
    tests/test_io.cpp
)

add_executable(pso_tests ${PSO_TEST_SOURCES})
target_link_libraries(pso_tests PRIVATE pso_lib)

add_test(NAME test_vec COMMAND pso_tests vec)
add_test(NAME test_exceptions COMMAND pso_tests exceptions)
add_test(NAME test_functions COMMAND pso_tests functions)
add_test(NAME test_pso COMMAND pso_tests pso)
add_test(NAME test_io COMMAND pso_tests io)

# ------------------------------------------------------------------------------
# Target 'asan': configura, compila y ejecuta las pruebas en una subcarpeta
# build-asan con -fsanitize=address,undefined -g -O1.
# Nota: En toolchains MinGW de Windows que no incluyen libasan.a, este paso
# fallara al enlazar; en Linux/macOS/WSL/Clang con compiler-rt funciona directo.
# ------------------------------------------------------------------------------
add_custom_target(asan
    COMMAND ${CMAKE_COMMAND} -S "${CMAKE_CURRENT_SOURCE_DIR}" -B "${CMAKE_BINARY_DIR}/asan"
            -G "${CMAKE_GENERATOR}"
            -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
            -DCMAKE_BUILD_TYPE=Debug
            -DENABLE_ASAN=ON
    COMMAND ${CMAKE_COMMAND} --build "${CMAKE_BINARY_DIR}/asan"
    COMMAND ${CMAKE_CTEST_COMMAND} --test-dir "${CMAKE_BINARY_DIR}/asan" --output-on-failure
    COMMENT "Compilando y ejecutando pruebas con AddressSanitizer + UBSan (-fsanitize=address,undefined -g -O1)"
    USES_TERMINAL
)

# TODO(equipo): Fase 4 - agregar ResultLog, Checkpoint, ConfigParser a pso_lib, tests/test_io.cpp y ejecutable pso_app.
# TODO(equipo): Fase 5 - agregar ejecutable pso_bench (bench/benchmark.cpp).
