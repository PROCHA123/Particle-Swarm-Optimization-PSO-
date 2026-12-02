#pragma once

/**
 * @file Timer.hpp
 * @brief Utilidades de medicion de tiempo de alta resolucion con std::chrono::steady_clock.
 *
 * QUE hace: Provee la plantilla generica timeIt(Func&&) que mide el tiempo de ejecucion
 *           de cualquier invocable en segundos, ademas de un cronometro simple Timer.
 * POR QUE existe: Usa std::chrono::steady_clock (reloj monotono que no retrocede ante
 *                 ajustes del reloj del sistema) para medir corridas y benchmarks con precision.
 * REQUISITO: Plantillas propias (timeIt<Func>) + Medicion de rendimiento.
 * RESPONSABLE: Integrante D (Utilidades / E/S / Benchmark).
 */

#include <chrono>
#include <utility>

namespace pso {

/**
 * @brief Cronometro sencillo basado en std::chrono::steady_clock.
 */
class Timer {
public:
    Timer() noexcept : start_(std::chrono::steady_clock::now()) {}

    /** @brief Reinicia el punto de referencia al instante actual. */
    void reset() noexcept {
        start_ = std::chrono::steady_clock::now();
    }

    /** @brief Retorna los segundos transcurridos desde la construccion o ultimo reset(). */
    double elapsedSeconds() const noexcept {
        const auto now = std::chrono::steady_clock::now();
        return std::chrono::duration<double>(now - start_).count();
    }

private:
    std::chrono::steady_clock::time_point start_;
};

/**
 * @brief Mide el tiempo de ejecucion de cualquier callable (lambda, functor, funcion).
 * @tparam Func Tipo invocable sin argumentos.
 * @param func Funcion o lambda a cronometrar.
 * @return Duracion en segundos (double).
 */
template <typename Func>
double timeIt(Func&& func) {
    const auto start = std::chrono::steady_clock::now();
    std::forward<Func>(func)();
    const auto end = std::chrono::steady_clock::now();
    return std::chrono::duration<double>(end - start).count();
}

} // namespace pso
