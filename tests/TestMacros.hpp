#pragma once

/**
 * @file TestMacros.hpp
 * @brief Macros minimas de asercion propias (sin dependencias externas como Catch2 o GTest).
 *
 * QUE hace: Provee PSO_ASSERT y PSO_ASSERT_THROWS para verificar condiciones y
 *           excepciones en tiempo de ejecucion, reportando archivo y linea al fallar.
 * POR QUE existe: El proyecto prohibe dependencias externas; usar macros propias
 *                 funciona incluso en Release (a diferencia de assert() que se desactiva
 *                 con -DNDEBUG).
 * REQUISITO: Restricciones tecnicas (pruebas con asserts propios, sin Catch2).
 * RESPONSABLE: Equipo completo.
 */

#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

// Verifica que una condicion booleana sea verdadera; si falla, lanza std::runtime_error
// para que el runner reporte exactamente la prueba fallida y retorne != 0.
#define PSO_ASSERT(cond)                                                              \
    do {                                                                              \
        if (!(cond)) {                                                                \
            std::ostringstream pso_oss_;                                              \
            pso_oss_ << "Fallo PSO_ASSERT(" #cond ") en " << __FILE__ << ":"         \
                     << __LINE__;                                                     \
            throw std::runtime_error(pso_oss_.str());                                 \
        }                                                                             \
    } while (false)

// Verifica que una expresion lance una excepcion del tipo exacto (o derivado) esperado.
#define PSO_ASSERT_THROWS(expr, ExceptionType)                                        \
    do {                                                                              \
        bool pso_caught_ = false;                                                     \
        try {                                                                         \
            (void)(expr);                                                             \
        } catch (const ExceptionType&) {                                              \
            pso_caught_ = true;                                                       \
        } catch (const std::exception& pso_ex_) {                                     \
            std::ostringstream pso_oss_;                                              \
            pso_oss_ << "Fallo PSO_ASSERT_THROWS(" #expr ", " #ExceptionType          \
                     << "): lanzo otra excepcion: " << pso_ex_.what()                 \
                     << " en " << __FILE__ << ":" << __LINE__;                        \
            throw std::runtime_error(pso_oss_.str());                                 \
        }                                                                             \
        if (!pso_caught_) {                                                           \
            std::ostringstream pso_oss_;                                              \
            pso_oss_ << "Fallo PSO_ASSERT_THROWS(" #expr ", " #ExceptionType          \
                     << "): no lanzo excepcion en " << __FILE__ << ":" << __LINE__;   \
            throw std::runtime_error(pso_oss_.str());                                 \
        }                                                                             \
    } while (false)
