/**
 * @file ThreadPool.cpp
 * @brief Implementacion del ciclo de vida y bucle trabajador de ThreadPool.
 *
 * QUE hace: Lanza los hilos trabajadores, ejecuta tareas extraidas de ThreadSafeQueue
 *           hasta que la cola se cierre y se vacie, y garantiza join() en shutdown/~ThreadPool.
 * POR QUE existe: Separa la logica no plantilla del pool en src/.
 * REQUISITO: Multihilos (ThreadPool + RAII).
 * RESPONSABLE: Integrante C (Concurrencia).
 */

#include "pso/concurrency/ThreadPool.hpp"

namespace pso {

ThreadPool::ThreadPool(std::size_t numThreads) {
    if (numThreads == 0) {
        throw InvalidParameterException("ThreadPool requiere al menos 1 hilo trabajador");
    }

    workers_.reserve(numThreads);
    for (std::size_t i = 0; i < numThreads; ++i) {
        workers_.emplace_back(&ThreadPool::workerLoop, this);
    }
}

ThreadPool::~ThreadPool() {
    shutdown();
}

void ThreadPool::shutdown() {
    // Primero cerramos la cola para despertar a cualquier trabajador bloqueado en pop().
    tasks_.close();

    // Luego esperamos a que cada hilo termine cualquier tarea en curso y salga del bucle.
    for (std::thread& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

void ThreadPool::workerLoop() {
    std::function<void()> task;
    // pop() retorna false solo cuando tasks_ esta cerrada Y vacia.
    while (tasks_.pop(task)) {
        task();
    }
}

} // namespace pso
