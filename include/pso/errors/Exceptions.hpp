#pragma once

/**
 * @file Exceptions.hpp
 * @brief Jerarquia de excepciones personalizadas para la biblioteca pso-cpp.
 *
 * QUE hace: Define la clase base PSOException (heredada de std::runtime_error)
 *           y sus especializaciones para parametros invalidos, dimensiones
 *           incompatibles, errores de parseo, formato de archivo, E/S y funciones
 *           objetivo desconocidas.
 * POR QUE existe: Permite distinguir la causa exacta de cada fallo en tiempo de
 *                 ejecucion y capturar errores de forma estructurada en main()
 *                 para retornar un codigo de salida distinto de cero sin abortar.
 * REQUISITO: Excepciones (jerarquia PSOException y validacion de errores).
 * RESPONSABLE: Integrante A (Core / Manejo de errores).
 */

#include <cstddef>
#include <stdexcept>
#include <string>

namespace pso {

/**
 * @brief Excepcion base de toda la biblioteca PSO.
 *
 * Hereda de std::runtime_error para integrarse con bloques catch estandar,
 * manteniendo un tipo comun que permite atrapar cualquier error propio del dominio.
 */
class PSOException : public std::runtime_error {
public:
    /**
     * @brief Construye la excepcion con un mensaje descriptivo.
     * @param message Descripcion legible del error ocurrido.
     */
    explicit PSOException(const std::string& message);

    ~PSOException() noexcept override = default;
};

/**
 * @brief Se lanza cuando un parametro de entrada o indice esta fuera de rango.
 *
 * Ejemplos: w <= 0, numero de particulas == 0, hilos < 1 o indice de Vec >= size.
 */
class InvalidParameterException : public PSOException {
public:
    /**
     * @brief Construye una excepcion de parametro invalido.
     * @param message Detalle del parametro y la restriccion violada.
     */
    explicit InvalidParameterException(const std::string& message);
};

/**
 * @brief Se lanza cuando dos vectores o estructuras tienen dimensiones incompatibles.
 *
 * Ejemplo: sumar Vec<double> de tamanio 3 con otro de tamanio 5.
 */
class DimensionMismatchException : public PSOException {
public:
    /**
     * @brief Construye la excepcion indicando las dimensiones esperadas y recibidas.
     * @param expected Dimension esperada.
     * @param actual Dimension recibida.
     * @param context Operacion donde ocurrio la discrepancia.
     */
    DimensionMismatchException(std::size_t expected,
                               std::size_t actual,
                               const std::string& context = "");

    /**
     * @brief Construye la excepcion con un mensaje personalizado.
     * @param message Descripcion del desajuste de dimensiones.
     */
    explicit DimensionMismatchException(const std::string& message);

    /** @brief Retorna la dimension esperada (0 si se construyo solo con mensaje). */
    std::size_t expected() const noexcept;

    /** @brief Retorna la dimension recibida (0 si se construyo solo con mensaje). */
    std::size_t actual() const noexcept;

private:
    std::size_t expected_ = 0;
    std::size_t actual_ = 0;
};

/**
 * @brief Se lanza al encontrar errores de sintaxis o valores invalidos en archivos de configuracion o CLI.
 */
class ConfigParseException : public PSOException {
public:
    /**
     * @brief Construye la excepcion asociando el numero de linea donde fallo el parser.
     * @param lineNumber Numero de linea (1-based; 0 si proviene de argumentos CLI).
     * @param message Descripcion del error de parseo.
     */
    ConfigParseException(std::size_t lineNumber, const std::string& message);

    /** @brief Retorna el numero de linea del archivo de configuracion (0 si no aplica). */
    std::size_t line() const noexcept;

private:
    std::size_t line_ = 0;
};

/**
 * @brief Se lanza cuando un archivo binario (log o checkpoint) tiene magic number o version corrupta.
 */
class FileFormatException : public PSOException {
public:
    /**
     * @brief Construye la excepcion de formato de archivo invalido.
     * @param message Detalle de la inconsistencia detectada en el archivo.
     */
    explicit FileFormatException(const std::string& message);
};

/**
 * @brief Se lanza ante fallos de apertura, lectura o escritura en disco.
 */
class IOException : public PSOException {
public:
    /**
     * @brief Construye la excepcion de entrada/salida.
     * @param message Detalle de la operacion de archivo que fallo.
     */
    explicit IOException(const std::string& message);
};

/**
 * @brief Se lanza cuando FunctionFactory recibe un nombre de funcion no registrado.
 */
class UnknownFunctionException : public PSOException {
public:
    /**
     * @brief Construye la excepcion para una funcion objetivo desconocida.
     * @param functionName Nombre solicitado que no existe en la fabrica.
     */
    explicit UnknownFunctionException(const std::string& functionName);
};

// TODO(equipo): Si se agregan topologias dinamicas via CLI, considerar anadir UnknownTopologyException.

} // namespace pso
