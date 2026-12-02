#pragma once

/**
 * @file RingBuffer.hpp
 * @brief Buffer circular generico de capacidad fija para historial reciente de convergencia.
 *
 * QUE hace: Almacena hasta N elementos en un arreglo circular sobrescribiendo el mas
 *           antiguo cuando se llena, permitiendo acceso indexado O(1) en orden cronologico.
 * POR QUE existe: Permite mantener una ventana acotada en memoria (ej. las ultimas 50
 *                 iteraciones de fitness) sin crecer indefinidamente en corridas largas.
 * REQUISITO: Plantillas propias (RingBuffer<T>).
 * RESPONSABLE: Integrante D (Utilidades / E/S).
 */

#include "pso/errors/Exceptions.hpp"

#include <cstddef>
#include <ostream>
#include <sstream>
#include <utility>
#include <vector>

namespace pso {

/**
 * @brief Buffer circular FIFO de capacidad fija N.
 * @tparam T Tipo de los elementos almacenados.
 */
template <typename T>
class RingBuffer {
public:
    /**
     * @brief Construye un RingBuffer con capacidad fija 'capacity'.
     * @param capacity Capacidad maxima (> 0).
     * @throws InvalidParameterException si capacity == 0.
     */
    explicit RingBuffer(std::size_t capacity)
        : buffer_(capacity), capacity_(capacity) {
        if (capacity == 0) {
            throw InvalidParameterException("RingBuffer: la capacidad debe ser > 0");
        }
    }

    /**
     * @brief Inserta una copia del elemento; si esta lleno, sobrescribe el mas antiguo.
     */
    void push(const T& value) {
        buffer_[writeIndex_] = value;
        advanceIndices();
    }

    /**
     * @brief Inserta un elemento moviendolo; si esta lleno, sobrescribe el mas antiguo.
     */
    void push(T&& value) {
        buffer_[writeIndex_] = std::move(value);
        advanceIndices();
    }

    /**
     * @brief Acceso de solo lectura en orden cronologico: 0 es el mas antiguo, size()-1 el mas reciente.
     * @throws InvalidParameterException si index >= size().
     */
    const T& operator[](std::size_t index) const {
        if (index >= count_) {
            std::ostringstream oss;
            oss << "RingBuffer: indice fuera de rango (" << index << " >= " << count_ << ")";
            throw InvalidParameterException(oss.str());
        }
        const std::size_t start = full() ? writeIndex_ : 0;
        const std::size_t physical = (start + index) % capacity_;
        return buffer_[physical];
    }

    /**
     * @brief Retorna el ultimo elemento insertado.
     * @throws InvalidParameterException si el buffer esta vacio.
     */
    const T& latest() const {
        if (empty()) {
            throw InvalidParameterException("RingBuffer::latest: el buffer esta vacio");
        }
        return (*this)[count_ - 1];
    }

    /** @brief Vacia logicamente el buffer manteniendo su capacidad reservada. */
    void clear() noexcept {
        writeIndex_ = 0;
        count_ = 0;
    }

    std::size_t size() const noexcept { return count_; }
    std::size_t capacity() const noexcept { return capacity_; }
    bool empty() const noexcept { return count_ == 0; }
    bool full() const noexcept { return count_ == capacity_; }

    /**
     * @brief Copia los elementos almacenados en un std::vector en orden cronologico.
     */
    std::vector<T> toVector() const {
        std::vector<T> result;
        result.reserve(count_);
        for (std::size_t i = 0; i < count_; ++i) {
            result.push_back((*this)[i]);
        }
        return result;
    }

    friend std::ostream& operator<<(std::ostream& os, const RingBuffer& rb) {
        os << '[';
        for (std::size_t i = 0; i < rb.count_; ++i) {
            if (i > 0) {
                os << ", ";
            }
            os << rb[i];
        }
        os << ']';
        return os;
    }

private:
    void advanceIndices() noexcept {
        writeIndex_ = (writeIndex_ + 1) % capacity_;
        if (count_ < capacity_) {
            ++count_;
        }
    }

    std::vector<T> buffer_;
    std::size_t capacity_ = 0;
    std::size_t writeIndex_ = 0;
    std::size_t count_ = 0;
};

} // namespace pso
