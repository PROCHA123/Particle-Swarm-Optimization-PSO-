#pragma once

/**
 * @file Checkpoint.hpp
 * @brief Serializacion binaria completa del estado del enjambre para pausar y reanudar corridas.
 *
 * QUE hace: Guarda y restaura en un archivo binario ("PSOC") toda la configuracion PSOConfig,
 *           la iteracion siguiente, evaluaciones acumuladas, gbest y el estado completo de
 *           cada particula (posicion, velocidad, pbest, fitness y estado del RNG).
 * POR QUE existe: Permite reanudar corridas largas (--resume archivo.ckpt) obteniendo la
 *                 misma secuencia exacta que si la ejecucion nunca se hubiera interrumpido.
 * REQUISITO: Archivos binarios (Checkpoint).
 * RESPONSABLE: Integrante D (E/S binaria).
 */

#include "pso/core/PSOConfig.hpp"
#include "pso/core/Swarm.hpp"

#include <cstddef>
#include <string>

namespace pso {

/**
 * @brief Datos completos recuperados al cargar un archivo de checkpoint.
 */
struct CheckpointData {
    PSOConfig config;
    Swarm swarm;
    std::size_t nextIteration = 0;
};

/**
 * @brief Utilidad estatica para guardar y cargar checkpoints binarios ("PSOC").
 */
class Checkpoint {
public:
    /**
     * @brief Guarda en disco el estado completo del enjambre y configuracion.
     * @param path Ruta del archivo .ckpt.
     * @param config Configuracion actual de PSO.
     * @param swarm Estado actual del enjambre.
     * @param nextIteration Indice de la siguiente iteracion a ejecutar al reanudar.
     * @throws IOException si falla la apertura o escritura en disco.
     */
    static void save(const std::string& path,
                     const PSOConfig& config,
                     const Swarm& swarm,
                     std::size_t nextIteration);

    /**
     * @brief Carga un checkpoint binario validando magic number ("PSOC") y version.
     * @param path Ruta del archivo .ckpt.
     * @return CheckpointData con config, swarm y nextIteration listos para reanudar.
     * @throws IOException si el archivo no existe o falla la lectura.
     * @throws FileFormatException si el formato o magic number esta corrupto.
     */
    static CheckpointData load(const std::string& path);
};

} // namespace pso
