#pragma once

/**
 * @file ConfigParser.hpp
 * @brief Lector de archivos de configuracion clave=valor y argumentos de linea de comandos.
 *
 * QUE hace: Parsea archivos .cfg linea por linea y argumentos CLI de pso_app,
 *           construyendo un PSOConfig valido y opciones de ejecucion (CliOptions).
 * POR QUE existe: Desacopla el parseo de texto y CLI de main.cpp y reporta errores
 *                 exactos con ConfigParseException (incluyendo el numero de linea).
 * REQUISITO: Archivos y configuracion (ConfigParser) + CLI completa + Excepciones.
 * RESPONSABLE: Integrante D.
 */

#include "pso/core/PSOConfig.hpp"

#include <cstddef>
#include <string>

namespace pso {

/**
 * @brief Opciones completas decodificadas desde linea de comandos (y archivo .cfg opcional).
 */
struct CliOptions {
    bool showHelp = false;
    bool readLogMode = false;
    bool hasRecordIndex = false;
    bool hasItersOverride = false;
    std::size_t recordIndex = 0;

    std::string configFile;
    std::string readLogPath;
    std::string resumePath;
    std::string checkpointPath;

    PSOConfig config;
};

/**
 * @brief Parser estatico de archivos clave=valor y argumentos argv[].
 */
class ConfigParser {
public:
    /**
     * @brief Lee un archivo de configuracion 'clave=valor' y actualiza 'config'.
     * @param path Ruta al archivo .cfg.
     * @param config Configuracion destino que se sobreescribe con las claves leidas.
     * @throws IOException si el archivo no existe o no se puede abrir.
     * @throws ConfigParseException si hay sintaxis invalida, clave desconocida o valor erroneo,
     *                              indicando el numero de linea exacto.
     */
    static void parseFile(const std::string& path, PSOConfig& config);

    /**
     * @brief Parsea los argumentos CLI de pso_app (aplicando --config primero si existe).
     * @throws ConfigParseException si falta un argumento o un valor es invalido.
     * @throws IOException si se especifico --config y el archivo no existe.
     */
    static CliOptions parseArgs(int argc, char* argv[]);

    /**
     * @brief Retorna el texto de ayuda de uso de la linea de comandos.
     */
    static std::string usageText(const std::string& programName);
};

} // namespace pso
