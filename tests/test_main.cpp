/**
 * @file test_main.cpp
 * @brief Punto de entrada unificado para el ejecutable pso_tests registrado en CTest.
 *
 * QUE hace: Ejecuta todas las suites de prueba o una suite especifica pasada por argumento
 *           (por ejemplo: 'pso_tests vec' o 'pso_tests exceptions').
 * POR QUE existe: Permite compilar un unico ejecutable pso_tests como pide CMakeLists.txt
 *                 y registrar casos individuales en CTest sin conflictos de multiples main().
 * REQUISITO: Pruebas unitarias sin dependencias externas + CTest.
 * RESPONSABLE: Equipo completo.
 */

#include <iostream>
#include <stdexcept>
#include <string>

namespace pso::tests {
void runVecTests();
void runExceptionsTests();
void runFunctionsTests();
void runPsoTests();
void runIoTests();
} // namespace pso::tests

int main(int argc, char* argv[]) {
    const std::string suite = (argc > 1) ? argv[1] : "all";

    try {
        if (suite == "all" || suite == "vec") {
            pso::tests::runVecTests();
        }
        if (suite == "all" || suite == "exceptions") {
            pso::tests::runExceptionsTests();
        }
        if (suite == "all" || suite == "functions") {
            pso::tests::runFunctionsTests();
        }
        if (suite == "all" || suite == "pso") {
            pso::tests::runPsoTests();
        }
        if (suite == "all" || suite == "io") {
            pso::tests::runIoTests();
        }
        if (suite != "all" && suite != "vec" && suite != "exceptions" &&
            suite != "functions" && suite != "pso" && suite != "io") {
            std::cerr << "Suite de pruebas desconocida: " << suite << "\n";
            return 2;
        }
    } catch (const std::exception& ex) {
        std::cerr << "[FALLO] " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
