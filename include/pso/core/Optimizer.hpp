#pragma once

/**
 * @file Optimizer.hpp
 * @brief Interfaz abstracta Optimizer y declaracion de SequentialPSO (y ParallelPSO en Fase 3).
 *
 * QUE hace: Define el contrato polimorfico Optimizer::run(fn, config) y la clase
 *           derivada secuencial SequentialPSO, ademas de un callback opcional por iteracion.
 * POR QUE existe: Permite intercambiar de forma transparente el motor secuencial y el
 *                 paralelo en pruebas, benchmarks y aplicacion CLI.
 * REQUISITO: POO y polimorfismo (Optimizer abstracta + SequentialPSO).
 * RESPONSABLE: Integrante A (SequentialPSO) / Integrante C (ParallelPSO en Fase 3).
 */

#include "pso/core/PSOConfig.hpp"
#include "pso/core/Result.hpp"
#include "pso/core/Swarm.hpp"
#include "pso/functions/ObjectiveFunction.hpp"

#include <atomic>
#include <cstddef>
#include <functional>

namespace pso {

/**
 * @brief Callback opcional invocado al concluir cada iteracion (para logs y progreso CLI).
 */
using IterationCallback = std::function<void(std::size_t iter,
                                             double gbestFitness,
                                             const Vec<double>& gbestPosition,
                                             const Swarm& swarm)>;

/**
 * @brief Clase base abstracta para algoritmos de optimizacion por enjambre de particulas.
 */
class Optimizer {
public:
    virtual ~Optimizer() = default;

    /**
     * @brief Ejecuta el algoritmo PSO completo desde cero sobre la funcion objetivo dada.
     * @param function Funcion objetivo a minimizar.
     * @param config Hiperparametros y configuracion de ejecucion.
     * @return Result con la mejor solucion, fitness, evaluaciones y tiempo.
     * @throws InvalidParameterException si config contiene valores invalidos.
     */
    virtual Result run(const ObjectiveFunction& function, const PSOConfig& config) = 0;

    /**
     * @brief Registra un callback opcional invocado tras cada iteracion.
     */
    void setIterationCallback(IterationCallback callback) {
        callback_ = std::move(callback);
    }

protected:
    IterationCallback callback_;
};

/**
 * @brief Implementacion secuencial (monohilo) y sincrona del algoritmo PSO.
 */
class SequentialPSO final : public Optimizer {
public:
    Result run(const ObjectiveFunction& function, const PSOConfig& config) override;

    /**
     * @brief Reanuda la optimizacion secuencial a partir de un enjambre ya existente (Checkpoint).
     * @param function Funcion objetivo a minimizar.
     * @param config Configuracion de la corrida.
     * @param swarm Enjambre restaurado desde checkpoint.
     * @param startIteration Iteracion inicial desde la cual reanudar.
     */
    Result runFromSwarm(const ObjectiveFunction& function,
                        const PSOConfig& config,
                        Swarm& swarm,
                        std::size_t startIteration = 0);
};

/**
 * @brief Implementacion paralela y sincrona de PSO usando ThreadPool.
 *
 * Reparte las particulas en bloques contiguos en cada iteracion, sincroniza con una
 * barrera basada en std::future, reduce los mejores locales de cada bloque bajo
 * std::mutex y mantiene reproducibilidad exacta respecto a SequentialPSO.
 */
class ParallelPSO final : public Optimizer {
public:
    Result run(const ObjectiveFunction& function, const PSOConfig& config) override;

    /**
     * @brief Reanuda la optimizacion paralela a partir de un enjambre ya existente.
     */
    Result runFromSwarm(const ObjectiveFunction& function,
                        const PSOConfig& config,
                        Swarm& swarm,
                        std::size_t startIteration = 0);

    /**
     * @brief Solicita la detencion segura al concluir la iteracion en curso (thread-safe).
     */
    void requestStop() noexcept {
        stopRequested_.store(true, std::memory_order_release);
    }

    /**
     * @brief Limpia la bandera de detencion para reutilizar la instancia en otra corrida.
     */
    void resetStop() noexcept {
        stopRequested_.store(false, std::memory_order_release);
    }

    /** @brief Consulta si se solicito detener la ejecucion anticipadamente. */
    bool isStopRequested() const noexcept {
        return stopRequested_.load(std::memory_order_acquire);
    }

    /** @brief Retorna el contador atomico de evaluaciones de la ultima corrida. */
    std::size_t evaluationCount() const noexcept {
        return evaluationCounter_.load(std::memory_order_acquire);
    }

private:
    std::atomic<bool> stopRequested_{false};
    std::atomic<std::size_t> evaluationCounter_{0};
};

// TODO(equipo): Agregar parada anticipada por tolerancia de fitness o estancamiento usando stopRequested_.

} // namespace pso
