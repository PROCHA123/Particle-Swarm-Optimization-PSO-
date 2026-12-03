/**
 * @file ConfigParser.cpp
 * @brief Implementacion del parser de configuracion (.cfg) y argumentos CLI.
 *
 * QUE hace: Valida sintaxis clave=valor, numeros enteros/reales estrictos y banderas CLI.
 * POR QUE existe: Evita conversiones silenciosas invalidas (como std::stoull("-1") o
 *                 sufijos basura) y reporta la linea exacta del fallo.
 * REQUISITO: ConfigParser + Excepciones con numero de linea.
 * RESPONSABLE: Integrante D.
 */

#include "pso/io/ConfigParser.hpp"
#include "pso/errors/Exceptions.hpp"

#include <cctype>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace pso {

namespace {

std::string trim(const std::string& text) {
    std::size_t first = 0;
    while (first < text.size() && std::isspace(static_cast<unsigned char>(text[first]))) {
        ++first;
    }
    std::size_t last = text.size();
    while (last > first && std::isspace(static_cast<unsigned char>(text[last - 1]))) {
        --last;
    }
    return text.substr(first, last - first);
}

std::size_t parseStrictSize(const std::string& value,
                            std::size_t lineNumber,
                            const std::string& keyName) {
    if (value.empty() || value[0] == '-') {
        throw ConfigParseException(
            lineNumber, "Valor entero sin signo invalido para '" + keyName + "': '" + value + "'");
    }
    try {
        std::size_t pos = 0;
        const unsigned long long parsed = std::stoull(value, &pos, 10);
        if (pos != value.size()) {
            throw ConfigParseException(
                lineNumber, "Caracteres invalidos en entero para '" + keyName + "': '" + value + "'");
        }
        return static_cast<std::size_t>(parsed);
    } catch (const ConfigParseException&) {
        throw;
    } catch (const std::exception&) {
        throw ConfigParseException(
            lineNumber, "No se pudo convertir a entero '" + keyName + "': '" + value + "'");
    }
}

std::uint64_t parseStrictUint64(const std::string& value,
                                std::size_t lineNumber,
                                const std::string& keyName) {
    return static_cast<std::uint64_t>(parseStrictSize(value, lineNumber, keyName));
}

double parseStrictDouble(const std::string& value,
                         std::size_t lineNumber,
                         const std::string& keyName) {
    if (value.empty()) {
        throw ConfigParseException(lineNumber, "Valor decimal vacio para '" + keyName + "'");
    }
    try {
        std::size_t pos = 0;
        const double parsed = std::stod(value, &pos);
        if (pos != value.size()) {
            throw ConfigParseException(
                lineNumber, "Caracteres invalidos en numero real para '" + keyName + "': '" + value + "'");
        }
        return parsed;
    } catch (const ConfigParseException&) {
        throw;
    } catch (const std::exception&) {
        throw ConfigParseException(
            lineNumber, "No se pudo convertir a numero real '" + keyName + "': '" + value + "'");
    }
}

void applyKeyValue(const std::string& key,
                   const std::string& value,
                   std::size_t lineNumber,
                   PSOConfig& config) {
    if (key == "function") {
        config.functionName = value;
    } else if (key == "particles") {
        config.numParticles = parseStrictSize(value, lineNumber, key);
    } else if (key == "dim") {
        config.dimensions = parseStrictSize(value, lineNumber, key);
    } else if (key == "iters") {
        config.maxIterations = parseStrictSize(value, lineNumber, key);
    } else if (key == "w") {
        config.w = parseStrictDouble(value, lineNumber, key);
    } else if (key == "c1") {
        config.c1 = parseStrictDouble(value, lineNumber, key);
    } else if (key == "c2") {
        config.c2 = parseStrictDouble(value, lineNumber, key);
    } else if (key == "vmax") {
        config.vMaxFraction = parseStrictDouble(value, lineNumber, key);
    } else if (key == "threads") {
        config.numThreads = parseStrictSize(value, lineNumber, key);
    } else if (key == "seed") {
        config.seed = parseStrictUint64(value, lineNumber, key);
    } else if (key == "topology") {
        config.topology = value;
    } else if (key == "log") {
        config.logFile = value;
    } else if (key == "log_interval") {
        config.logInterval = parseStrictSize(value, lineNumber, key);
    } else {
        throw ConfigParseException(lineNumber, "Clave desconocida: '" + key + "'");
    }
}

std::string requireNextArg(int& index, int argc, char* argv[], const std::string& flag) {
    if (index + 1 >= argc) {
        throw ConfigParseException(0, "La opcion '" + flag + "' requiere un valor");
    }
    ++index;
    return argv[index];
}

} // namespace

void ConfigParser::parseFile(const std::string& path, PSOConfig& config) {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw IOException("No se pudo abrir el archivo de configuracion: '" + path + "'");
    }

    std::string rawLine;
    std::size_t lineNumber = 0;
    while (std::getline(in, rawLine)) {
        ++lineNumber;
        const std::string line = trim(rawLine);
        if (line.empty() || line[0] == '#' || line[0] == ';') {
            continue;
        }

        const std::size_t eqPos = line.find('=');
        if (eqPos == std::string::npos) {
            throw ConfigParseException(lineNumber, "Se esperaba formato 'clave=valor'");
        }

        const std::string key = trim(line.substr(0, eqPos));
        const std::string value = trim(line.substr(eqPos + 1));

        if (key.empty()) {
            throw ConfigParseException(lineNumber, "Clave vacia antes de '='");
        }
        if (value.empty()) {
            throw ConfigParseException(lineNumber, "Valor vacio para la clave '" + key + "'");
        }

        applyKeyValue(key, value, lineNumber, config);
    }
}

CliOptions ConfigParser::parseArgs(int argc, char* argv[]) {
    CliOptions options;

    // Primera pasada: si existe --config, lo cargamos primero para que las banderas
    // de linea de comandos tengan prioridad y puedan sobreescribir valores del archivo.
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--config") {
            options.configFile = requireNextArg(i, argc, argv, arg);
            parseFile(options.configFile, options.config);
        }
    }

    // Segunda pasada: parseo completo de opciones CLI.
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            options.showHelp = true;
            return options;
        } else if (arg == "--config") {
            (void)requireNextArg(i, argc, argv, arg);
        } else if (arg == "--function") {
            applyKeyValue("function", requireNextArg(i, argc, argv, arg), 0, options.config);
        } else if (arg == "--particles") {
            applyKeyValue("particles", requireNextArg(i, argc, argv, arg), 0, options.config);
        } else if (arg == "--dim") {
            applyKeyValue("dim", requireNextArg(i, argc, argv, arg), 0, options.config);
        } else if (arg == "--iters") {
            applyKeyValue("iters", requireNextArg(i, argc, argv, arg), 0, options.config);
            options.hasItersOverride = true;
        } else if (arg == "--w") {
            applyKeyValue("w", requireNextArg(i, argc, argv, arg), 0, options.config);
        } else if (arg == "--c1") {
            applyKeyValue("c1", requireNextArg(i, argc, argv, arg), 0, options.config);
        } else if (arg == "--c2") {
            applyKeyValue("c2", requireNextArg(i, argc, argv, arg), 0, options.config);
        } else if (arg == "--vmax") {
            applyKeyValue("vmax", requireNextArg(i, argc, argv, arg), 0, options.config);
        } else if (arg == "--threads") {
            applyKeyValue("threads", requireNextArg(i, argc, argv, arg), 0, options.config);
        } else if (arg == "--seed") {
            applyKeyValue("seed", requireNextArg(i, argc, argv, arg), 0, options.config);
        } else if (arg == "--topology") {
            applyKeyValue("topology", requireNextArg(i, argc, argv, arg), 0, options.config);
        } else if (arg == "--log") {
            applyKeyValue("log", requireNextArg(i, argc, argv, arg), 0, options.config);
        } else if (arg == "--log-interval") {
            applyKeyValue("log_interval", requireNextArg(i, argc, argv, arg), 0, options.config);
        } else if (arg == "--checkpoint") {
            options.checkpointPath = requireNextArg(i, argc, argv, arg);
        } else if (arg == "--resume") {
            options.resumePath = requireNextArg(i, argc, argv, arg);
        } else if (arg == "--read-log") {
            options.readLogMode = true;
            options.readLogPath = requireNextArg(i, argc, argv, arg);
        } else if (arg == "--record") {
            options.hasRecordIndex = true;
            options.recordIndex = parseStrictSize(requireNextArg(i, argc, argv, arg), 0, "record");
        } else {
            throw ConfigParseException(0, "Argumento desconocido: '" + arg + "'");
        }
    }

    if (options.hasRecordIndex && !options.readLogMode) {
        throw ConfigParseException(0, "'--record' solo puede usarse junto con '--read-log'");
    }

    return options;
}

std::string ConfigParser::usageText(const std::string& programName) {
    std::ostringstream oss;
    oss << "Uso: " << programName << " [opciones]\n\n"
        << "Opciones de optimizacion:\n"
        << "  --config <archivo.cfg>   Carga configuracion clave=valor (CLI la sobreescribe)\n"
        << "  --function <nombre>      rastrigin | sphere | rosenbrock | ackley\n"
        << "  --particles <N>          Numero de particulas (> 0)\n"
        << "  --dim <D>                Dimension del problema (> 0)\n"
        << "  --iters <M>              Iteraciones maximas (> 0)\n"
        << "  --w <valor>              Factor de inercia (0, 2]\n"
        << "  --c1 <valor>             Coeficiente cognitivo (0, 4]\n"
        << "  --c2 <valor>             Coeficiente social (0, 4]\n"
        << "  --vmax <fraccion>        Fraccion del dominio para velocidad maxima (0, 1]\n"
        << "  --threads <T>            Numero de hilos (>= 1)\n"
        << "  --seed <S>               Semilla del generador aleatorio\n"
        << "  --topology <tipo>        global | ring\n"
        << "  --log <archivo.bin>      Guarda historial binario PSO1 por iteracion\n"
        << "  --log-interval <N>       Imprime progreso en consola cada N iteraciones\n"
        << "  --checkpoint <arch.ckpt> Guarda checkpoint al finalizar para reanudar luego\n"
        << "  --resume <arch.ckpt>     Reanuda corrida desde checkpoint guardado\n\n"
        << "Modo inspeccion de log binario:\n"
        << "  --read-log <archivo.bin> [--record K]\n\n"
        << "Ayuda:\n"
        << "  -h, --help               Muestra esta ayuda\n";
    return oss.str();
}

} // namespace pso
