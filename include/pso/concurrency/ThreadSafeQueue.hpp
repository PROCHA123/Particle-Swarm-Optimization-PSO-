#pragma once

/**
 * @file ThreadSafeQueue.hpp
 * @brief Cola generica thread-safe bloqueante con cierre ordenado (close).
 *
 * QUE hace: Implementa una cola FIFO protegida por std::mutex y sincronizada con
 *           std::condition_variable para comunicar productores y consumidores.
 * POR QUE existe: Sirve como canal de tareas entre hilos llamadores y los trabajadores
 *                 de ThreadPool, evitando espera activa (busy-waiting) y deadlocks al
 *                 destruir el pool gracias al metodo close().
 * REQUISITO: Plantillas propias (ThreadSafeQueue<T>) + Multihilos.
 * RESPONSABLE: Integrante C (Concurrencia).
 */

#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <queue>
#include <utility>

namespace pso {

/**
 * @brief Cola concurrente productor-consumidor acotada por estado abierto/cerrado.
 * @tparam T Tipo de elemento almacenado (tipicamente std::function<void()>).
 */
template <typename T>
class ThreadSafeQueue {
public:
    ThreadSafeQueue() = default;
    ~ThreadSafeQueue() = default;

    // No copiable ni movible porque std::mutex y std::condition_variable no lo son.
    ThreadSafeQueue(const ThreadSafeQueue&) = delete;
    ThreadSafeQueue& operator=(const ThreadSafeQueue&) = delete;
    ThreadSafeQueue(ThreadSafeQueue&&) = delete;
    ThreadSafeQueue& operator=(ThreadSafeQueue&&) = delete;

    /**
     * @brief Inserta un elemento al final de la cola y despierta a un consumidor.
     *
     * Prevencion de condiciones de carrera: tanto la verificacion de closed_ como la
     * insercion en queue_ se realizan bajo el mismo std::mutex. Si un hilo cerrara la
     * cola entre ambos pasos sin mutex, se podria insertar una tarea huerfana.
     *
     * @param value Elemento a encolar (se mueve para evitar copias innecesarias).
     * @return true si se encolo con exito; false si la cola ya estaba cerrada.
     */
    bool push(T value) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (closed_) {
                return false;
            }
            queue_.push(std::move(value));
        }
        // Notificar fuera de la seccion critica evita que el hilo despertado choque
        // inmediatamente con el mutex aun retenido por el productor.
        cvNotEmpty_.notify_one();
        return true;
    }

    /**
     * @brief Extrae el primer elemento bloqueando si la cola esta vacia.
     *
     * Prevencion de condiciones de carrera y despertares espurios:
     * cvNotEmpty_.wait() usa un predicado [this] { return closed_ || !queue_.empty(); }
     * evaluado atomicamente bajo el lock. Si se cierra la cola y aun quedan tareas
     * pendientes, primero se drenan todas antes de retornar false.
     *
     * @param out Referencia destino donde se mueve el elemento extraido.
     * @return true si se obtuvo un elemento; false si la cola fue cerrada y esta vacia.
     */
    bool pop(T& out) {
        std::unique_lock<std::mutex> lock(mutex_);
        cvNotEmpty_.wait(lock, [this]() { return closed_ || !queue_.empty(); });

        if (queue_.empty()) {
            // Solo llegamos aqui con queue_.empty() cuando closed_ == true.
            return false;
        }

        out = std::move(queue_.front());
        queue_.pop();
        return true;
    }

    /**
     * @brief Marca la cola como cerrada y despierta a TODOS los consumidores dormidos.
     *
     * Por que notify_all(): si hay N hilos bloqueados en pop(), notify_one() solo
     * despertaria a uno y el resto quedaria bloqueado para siempre (deadlock en join).
     */
    void close() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
        }
        cvNotEmpty_.notify_all();
    }

    /**
     * @brief Indica si la cola ya fue cerrada.
     */
    bool isClosed() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return closed_;
    }

    /**
     * @brief Retorna el numero aproximado de elementos en espera en este instante.
     */
    std::size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }

private:
    std::queue<T> queue_;
    mutable std::mutex mutex_;
    std::condition_variable cvNotEmpty_;
    bool closed_ = false;
};

} // namespace pso
