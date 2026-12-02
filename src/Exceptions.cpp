/**
 * @file Exceptions.cpp
 * @brief Implementacion de los constructores y metodos auxiliares de la jerarquia PSOException.
 *
 * QUE hace: Implementa los mensajes formateados y getters de las excepciones declaradas
 *           en include/pso/errors/Exceptions.hpp.
 * POR QUE existe: Mantiene la declaracion separada de la definicion en src/ para evitar
 *                 duplicar codigo objeto de las vtables en multiples unidades de traduccion.
 * REQUISITO: Excepciones + Estructura headers/src.
 * RESPONSABLE: Integrante A (Core / Manejo de errores).
 */

#include "pso/errors/Exceptions.hpp"

#include <sstream>

namespace pso {

namespace {

// Helper local para armar el mensaje de discrepancia de dimensiones sin duplicar logica.
std::string formatDimensionMessage(std::size_t expected,
                                   std::size_t actual,
                                   const std::string& context) {
    std::ostringstream oss;
    oss << "Dimensiones incompatibles";
    if (!context.empty()) {
        oss << " en " << context;
    }
    oss << ": se esperaba " << expected << ", se recibio " << actual;
    return oss.str();
}

// Helper local para anteponer el numero de linea cuando el error viene de un archivo .cfg.
std::string formatConfigMessage(std::size_t lineNumber, const std::string& message) {
    std::ostringstream oss;
    if (lineNumber > 0) {
        oss << "Error de configuracion en linea " << lineNumber << ": ";
    } else {
        oss << "Error de configuracion: ";
    }
    oss << message;
    return oss.str();
}

} // namespace

PSOException::PSOException(const std::string& message)
    : std::runtime_error(message) {}

InvalidParameterException::InvalidParameterException(const std::string& message)
    : PSOException(message) {}

DimensionMismatchException::DimensionMismatchException(std::size_t expected,
                                                       std::size_t actual,
                                                       const std::string& context)
    : PSOException(formatDimensionMessage(expected, actual, context)),
      expected_(expected),
      actual_(actual) {}

DimensionMismatchException::DimensionMismatchException(const std::string& message)
    : PSOException(message) {}

std::size_t DimensionMismatchException::expected() const noexcept {
    return expected_;
}

std::size_t DimensionMismatchException::actual() const noexcept {
    return actual_;
}

ConfigParseException::ConfigParseException(std::size_t lineNumber, const std::string& message)
    : PSOException(formatConfigMessage(lineNumber, message)),
      line_(lineNumber) {}

std::size_t ConfigParseException::line() const noexcept {
    return line_;
}

FileFormatException::FileFormatException(const std::string& message)
    : PSOException(message) {}

IOException::IOException(const std::string& message)
    : PSOException(message) {}

UnknownFunctionException::UnknownFunctionException(const std::string& functionName)
    : PSOException("Funcion objetivo desconocida: '" + functionName + "'") {}

} // namespace pso
