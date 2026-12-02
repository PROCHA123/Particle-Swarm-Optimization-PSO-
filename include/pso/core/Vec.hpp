#pragma once

/**
 * @file Vec.hpp
 * @brief Plantilla de vector matematico con gestion manual de memoria (RAII y Regla de Cinco).
 *
 * QUE hace: Representa vectores de dimension arbitraria en R^n (posiciones, velocidades,
 *           mejores globales/personales) con operadores aritmeticos naturales.
 * POR QUE existe: Permite escribir la ecuacion de PSO casi identica a la formula matematica
 *                 (v = w*v + c1*r1*(pbest - x) + c2*r2*(gbest - x)) y demuestra el manejo
 *                 explicito de memoria dinamica mediante RAII sin depender de std::vector.
 * REQUISITO: Sobrecarga de operadores + Memoria dinamica y RAII (Regla de Cinco) + Plantillas.
 * RESPONSABLE: Integrante A (Core matematico).
 */

#include "pso/errors/Exceptions.hpp"

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <ostream>
#include <sstream>
#include <utility>

namespace pso {

/**
 * @brief Vector dinamico generico de tamanio fijo tras su construccion (para algebra de PSO).
 *
 * Administra directamente un arreglo dinamico con new[] / delete[] para ilustrar
 * RAII (Resource Acquisition Is Initialization) y la Regla de Cinco.
 *
 * @tparam T Tipo de los elementos (tipicamente double o float).
 */
template <typename T>
class Vec {
public:
    /**
     * @brief Constructor por defecto: crea un vector vacio (size == 0, data == nullptr).
     */
    Vec() noexcept : data_(nullptr), size_(0) {}

    /**
     * @brief Construye un vector de 'size' elementos inicializados por valor (0 para numericos).
     * @param size Numero de dimensiones del vector.
     */
    explicit Vec(std::size_t size)
        : data_(size > 0 ? new T[size]() : nullptr), size_(size) {}

    /**
     * @brief Construye un vector de 'size' elementos rellenados con 'initialValue'.
     * @param size Numero de dimensiones.
     * @param initialValue Valor inicial asignado a cada componente.
     */
    Vec(std::size_t size, const T& initialValue)
        : data_(size > 0 ? new T[size] : nullptr), size_(size) {
        if (data_ != nullptr) {
            std::fill(data_, data_ + size_, initialValue);
        }
    }

    /**
     * @brief Construye un vector a partir de una lista de inicializacion (ej. Vec<double>{1.0, 2.0}).
     * @param init Lista de valores iniciales.
     */
    Vec(std::initializer_list<T> init)
        : data_(init.size() > 0 ? new T[init.size()] : nullptr), size_(init.size()) {
        if (data_ != nullptr) {
            std::copy(init.begin(), init.end(), data_);
        }
    }

    // =========================================================================
    // REGLA DE CINCO (Rule of Five)
    // Como Vec administra un recurso crudo (puntero data_ reservado con new[]),
    // los metodos generados por defecto por el compilador harian copias
    // superficiales del puntero. Implementamos los 5 metodos explicitamente.
    // =========================================================================

    /**
     * @brief 1. Destructor: libera el arreglo dinamico con delete[].
     *
     * Que problema evita: Fugas de memoria (memory leaks) cuando un Vec sale de ambito
     * o es destruido dentro de contenedores/particulas.
     */
    ~Vec() noexcept {
        delete[] data_;
        data_ = nullptr;
        size_ = 0;
    }

    /**
     * @brief 2. Constructor de copia: realiza una copia profunda (deep copy) del buffer.
     *
     * Que problema evita: Copia superficial (shallow copy), donde dos objetos Vec
     * apuntarian al mismo bloque de memoria y provocarian doble liberacion (double free)
     * al destruirse o corrupcion de datos al modificar uno de ellos.
     *
     * @param other Vector fuente del cual se copian los elementos.
     */
    Vec(const Vec& other)
        : data_(other.size_ > 0 ? new T[other.size_] : nullptr), size_(other.size_) {
        if (data_ != nullptr) {
            std::copy(other.data_, other.data_ + other.size_, data_);
        }
    }

    /**
     * @brief 3. Operador de asignacion por copia (idioma copy-and-swap).
     *
     * Que problema evita: Fugas de memoria del buffer previo del objeto destino,
     * doble liberacion y problemas de autoasignacion (v = v). Ademas garantiza
     * seguridad fuerte ante excepciones: si new[] falla, *this queda intacto.
     *
     * @param other Vector fuente a copiar.
     * @return Referencia a *this.
     */
    Vec& operator=(const Vec& other) {
        if (this == &other) {
            return *this;
        }
        Vec temp(other);
        swap(temp);
        return *this;
    }

    /**
     * @brief 4. Constructor de movimiento: transfiere la propiedad del buffer en O(1).
     *
     * Que problema evita: Copias profundas costosas e innecesarias cuando se retornan
     * vectores temporales desde operadores (+, -, *) o funciones. Al dejar el objeto
     * origen en nullptr, evita tambien que el destructor del temporal libere la memoria
     * transferida (double free). Marcado noexcept para que std::vector lo use al crecer.
     *
     * @param other Vector temporal del cual se roba el buffer.
     */
    Vec(Vec&& other) noexcept
        : data_(other.data_), size_(other.size_) {
        other.data_ = nullptr;
        other.size_ = 0;
    }

    /**
     * @brief 5. Operador de asignacion por movimiento: libera el buffer actual y roba el ajeno.
     *
     * Que problema evita: Fugas de memoria del buffer que poseia *this antes de la
     * asignacion, copias innecesarias en reasignaciones y doble liberacion si no se
     * nulificara other.data_. Verifica auto-movimiento (v = std::move(v)).
     *
     * @param other Vector temporal fuente.
     * @return Referencia a *this.
     */
    Vec& operator=(Vec&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        delete[] data_;
        data_ = other.data_;
        size_ = other.size_;
        other.data_ = nullptr;
        other.size_ = 0;
        return *this;
    }

    // =========================================================================
    // Utilidades de capacidad e iteracion
    // =========================================================================

    /** @brief Retorna el numero de dimensiones del vector. */
    std::size_t size() const noexcept { return size_; }

    /** @brief Indica si el vector tiene dimension 0. */
    bool empty() const noexcept { return size_ == 0; }

    /** @brief Acceso directo al puntero subyacente (util para E/S binaria y bucles criticos). */
    T* data() noexcept { return data_; }

    /** @brief Acceso directo constante al puntero subyacente. */
    const T* data() const noexcept { return data_; }

    T* begin() noexcept { return data_; }
    T* end() noexcept { return data_ + size_; }
    const T* begin() const noexcept { return data_; }
    const T* end() const noexcept { return data_ + size_; }

    /**
     * @brief Intercambia los contenidos de dos vectores en O(1) sin lanzar excepciones.
     * @param other Vector con el que se intercambian puntero y tamanio.
     */
    void swap(Vec& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
    }

    // =========================================================================
    // Operadores de acceso con verificacion de limites
    // =========================================================================

    /**
     * @brief Acceso mutable al elemento en la posicion 'index'.
     * @param index Indice en [0, size()).
     * @return Referencia al elemento.
     * @throws InvalidParameterException si index >= size().
     */
    T& operator[](std::size_t index) {
        checkBounds(index);
        return data_[index];
    }

    /**
     * @brief Acceso constante al elemento en la posicion 'index'.
     * @param index Indice en [0, size()).
     * @return Referencia constante al elemento.
     * @throws InvalidParameterException si index >= size().
     */
    const T& operator[](std::size_t index) const {
        checkBounds(index);
        return data_[index];
    }

    // =========================================================================
    // Operadores aritmeticos y de comparacion
    // =========================================================================

    /**
     * @brief Suma componente a componente sobre el vector actual.
     * @param other Vector sumando de la misma dimension.
     * @return Referencia a *this.
     * @throws DimensionMismatchException si las dimensiones difieren.
     */
    Vec& operator+=(const Vec& other) {
        checkSameSize(other, "operator+=");
        for (std::size_t i = 0; i < size_; ++i) {
            data_[i] += other.data_[i];
        }
        return *this;
    }

    /**
     * @brief Resta componente a componente sobre el vector actual.
     * @param other Vector sustraendo de la misma dimension.
     * @return Referencia a *this.
     * @throws DimensionMismatchException si las dimensiones difieren.
     */
    Vec& operator-=(const Vec& other) {
        checkSameSize(other, "operator-=");
        for (std::size_t i = 0; i < size_; ++i) {
            data_[i] -= other.data_[i];
        }
        return *this;
    }

    /**
     * @brief Suma de dos vectores (reutiliza operator+= para no duplicar logica).
     * @throws DimensionMismatchException si las dimensiones difieren.
     */
    Vec operator+(const Vec& other) const {
        checkSameSize(other, "operator+");
        Vec result(*this);
        result += other;
        return result;
    }

    /**
     * @brief Resta de dos vectores (reutiliza operator-= para no duplicar logica).
     * @throws DimensionMismatchException si las dimensiones difieren.
     */
    Vec operator-(const Vec& other) const {
        checkSameSize(other, "operator-");
        Vec result(*this);
        result -= other;
        return result;
    }

    /**
     * @brief Producto vector * escalar.
     * @param scalar Factor escalar.
     * @return Nuevo Vec escalado.
     */
    Vec operator*(const T& scalar) const {
        Vec result(size_);
        for (std::size_t i = 0; i < size_; ++i) {
            result.data_[i] = data_[i] * scalar;
        }
        return result;
    }

    /**
     * @brief Producto elemento a elemento (Hadamard): (a * b)[i] = a[i] * b[i].
     *
     * Util en PSO para multiplicar vectores aleatorios r1, r2 por (pbest - x) y (gbest - x).
     *
     * @throws DimensionMismatchException si las dimensiones difieren.
     */
    Vec operator*(const Vec& other) const {
        checkSameSize(other, "operator*");
        Vec result(size_);
        for (std::size_t i = 0; i < size_; ++i) {
            result.data_[i] = data_[i] * other.data_[i];
        }
        return result;
    }

    /**
     * @brief Producto escalar * vector (definido como hidden friend).
     *
     * Por que hidden friend y no plantilla externa: al no ser una plantilla
     * independiente sino una funcion amiga generada para Vec<T>, C++ permite
     * conversiones implicitas en el escalar (por ejemplo: 2 * vecDouble).
     */
    friend Vec operator*(const T& scalar, const Vec& vec) {
        return vec * scalar;
    }

    /**
     * @brief Compara igualdad exacta de dimension y de cada elemento.
     */
    bool operator==(const Vec& other) const noexcept {
        if (size_ != other.size_) {
            return false;
        }
        for (std::size_t i = 0; i < size_; ++i) {
            if (!(data_[i] == other.data_[i])) {
                return false;
            }
        }
        return true;
    }

    /**
     * @brief Desigualdad logica basada en operator==.
     */
    bool operator!=(const Vec& other) const noexcept {
        return !(*this == other);
    }

    /**
     * @brief Imprime el vector en formato legible: [v0, v1, ..., vn-1].
     */
    friend std::ostream& operator<<(std::ostream& os, const Vec& vec) {
        os << '[';
        for (std::size_t i = 0; i < vec.size_; ++i) {
            if (i > 0) {
                os << ", ";
            }
            os << vec.data_[i];
        }
        os << ']';
        return os;
    }

private:
    void checkBounds(std::size_t index) const {
        if (index >= size_) {
            std::ostringstream oss;
            oss << "Indice fuera de rango en Vec: indice=" << index << ", tamanio=" << size_;
            throw InvalidParameterException(oss.str());
        }
    }

    void checkSameSize(const Vec& other, const char* op) const {
        if (size_ != other.size_) {
            throw DimensionMismatchException(size_, other.size_, std::string("Vec::") + op);
        }
    }

    T* data_;
    std::size_t size_;
};

// TODO(equipo): Si se requiere optimizar expresiones compuestas sin temporales en dimensiones muy altas, evaluar vectorizacion SIMD o sobrecarga con move (Vec&& + const Vec&).

} // namespace pso
