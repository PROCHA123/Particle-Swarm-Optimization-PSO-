#pragma once

/**
 * @file ThreadPool.hpp
 * @brief Pool de N hilos trabajadores reutilizables sobre ThreadSafeQueue.
 *
 * QUE hace: Crea un conjunto fijo de hilos trabajadores que consumen tareas
 *           std::function<void()> desde una ThreadSafeQueue, expone submit() con
 *           std::future para esperar resultados/barreras y cierra limpiamente en ~ThreadPool().
 * POR QUE existe: Crear y destruir hilos del sistema operativo en cada una de las 1000
 *                 iteraciones de PSO destruiria el rendimiento. Un pool los reutiliza.
 * REQUISITO: Multihilos (ThreadPool con submit -> std::future y destructor RAII con close+join).
 * RESPONSABLE: Integrante C (Concurrencia).
 */

#include "pso/concurrency/ThreadSafeQueue.hpp"
#include "pso/errors/Exceptions.hpp"

#include <cstddef>
#include <functional>
#include <future>
#include <memory>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace pso {

/**
 * @brief Pool de hilos de tamanio fijo con cierre ordenado RAII.
 */
class ThreadPool {
public:
    /**
     * @brief Inicia 'numThreads' hilos trabajadores listos para procesar tareas.
     * @param numThreads Cantidad de hilos (>= 1).
     * @throws InvalidParameterException si numThreads == 0.
     */
    explicit ThreadPool(std::size_t numThreads);

    /**
     * @brief Cierra la cola de tareas y espera (join) a que todos los hilos terminen.
     *
     * Que problema evita: Si ~ThreadPool() no hiciera close() + join(), los hilos
     * seguirian accediendo a 'tasks_' despues de que ThreadPool fuera destruido
     * (use-after-free / std::terminate por std::thread aun joinable).
     */
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    ThreadPool(ThreadPool&&) = delete;
    ThreadPool& operator=(ThreadPool&&) = delete;

    /**
     * @brief Encola una tarea invocable y devuelve un std::future para sincronizar/leer resultado.
     *
     * Nota sobre C++17: usamos std::invoke_result_t (estandar en C++17) y std::make_shared
     * sobre std::packaged_task para envolverla en std::function<void()> sin usar new crudo.
     *
     * @throws PSOException si el pool ya fue cerrado.
     */
    template <typename Func, typename... Args>
    auto submit(Func&& func, Args&&... args)
        -> std::future<std::invoke_result_t<Func, Args...>> {
        using ReturnType = std::invoke_result_t<Func, Args...>;

        auto task = std::make_shared<std::packaged_task<ReturnType()>>(
            std::bind(std::forward<Func>(func), std::forward<Args>(args)...));

        std::future<ReturnType> future = task->get_future();

        if (!tasks_.push([task]() { (*task)(); })) {
            throw PSOException("ThreadPool::submit: no se puede encolar en un pool cerrado");
        }
        return future;
    }

    /**
     * @brief Cierra la cola y hace join de todos los trabajadores (idempotente).
     */
    void shutdown();

    /**
     * @brief Retorna el numero de hilos trabajadores del pool.
     */
    std::size_t threadCount() const noexcept { return workers_.size(); }

private:
    void workerLoop();

    ThreadSafeQueue<std::function<void()>> tasks_;
    std::vector<std::thread> workers_;
};

} // namespace pso
