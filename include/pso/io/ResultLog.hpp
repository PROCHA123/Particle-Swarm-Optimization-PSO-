#pragma once

/**
 * @file ResultLog.hpp
 * @brief Escritura y lectura binaria con acceso aleatorio para logs de iteraciones PSO.
 *
 * QUE hace: Guarda un encabezado fijo ("PSO1", version, dim, nParticles, nRecords)
 *           seguido de registros de tamanio fijo por iteracion (iter, gbestFitness,
 *           gbestPos[dim]) y permite leer cualquier registro k en O(1) con seekg().
 * POR QUE existe: Permite auditar corridas grandes sin parsear texto y consultar
 *                 iteraciones puntuales (--read-log archivo.bin --record K) sin
 *                 cargar todo el archivo en memoria.
 * REQUISITO: Archivos binarios (ResultLog con header fijo, registros fijos, seekg,
 *            write/read + reinterpret_cast y comentarios de padding/portabilidad).
 * RESPONSABLE: Integrante D (E/S binaria).
 */

#include "pso/core/Vec.hpp"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace pso {

/**
 * @brief Encabezado binario fijo de un archivo ResultLog (20 bytes exactos).
 *
 * Todos los campos son de 1 o 4 bytes (char[4] + 4 * uint32_t), por lo que no hay
 * bytes de relleno (padding) internos ni al final en arquitecturas de 32 y 64 bits.
 */
struct ResultLogHeader {
    char magic[4] = {'P', 'S', 'O', '1'};
    std::uint32_t version = 1;
    std::uint32_t dim = 0;
    std::uint32_t nParticles = 0;
    std::uint32_t nRecords = 0;
};

static_assert(sizeof(ResultLogHeader) == 20,
              "ResultLogHeader debe medir exactamente 20 bytes sin padding");

/**
 * @brief Registro decodificado correspondiente a una iteracion guardada en ResultLog.
 */
struct LogRecord {
    std::uint32_t iter = 0;
    double gbestFitness = 0.0;
    Vec<double> gbestPos;
};

/**
 * @brief Administrador RAII de archivos binarios de log PSO ("PSO1").
 */
class ResultLog {
public:
    /**
     * @brief Abre o crea un archivo binario para escritura, escribiendo el encabezado inicial.
     * @param path Ruta del archivo .bin de salida.
     * @param dim Dimension de los vectores de posicion.
     * @param nParticles Cantidad de particulas de la corrida.
     * @throws IOException si no se puede abrir/crear el archivo.
     * @throws InvalidParameterException si dim == 0 o nParticles == 0.
     */
    static ResultLog create(const std::string& path,
                            std::uint32_t dim,
                            std::uint32_t nParticles);

    /**
     * @brief Abre un archivo binario existente en modo solo lectura y valida su magic/version.
     * @param path Ruta del archivo .bin.
     * @throws IOException si el archivo no existe o no se puede abrir.
     * @throws FileFormatException si el magic number o la version son invalidos.
     */
    static ResultLog openForRead(const std::string& path);

    ResultLog(ResultLog&&) noexcept = default;
    ResultLog& operator=(ResultLog&&) noexcept = default;
    ResultLog(const ResultLog&) = delete;
    ResultLog& operator=(const ResultLog&) = delete;

    /**
     * @brief Cierra el archivo actualizando el conteo nRecords en el encabezado si estaba en escritura.
     */
    ~ResultLog() noexcept;

    /**
     * @brief Agrega un registro de iteracion de tamanio fijo al final del archivo.
     * @throws DimensionMismatchException si gbestPos.size() != header.dim.
     * @throws IOException si el archivo no esta abierto en escritura o falla el disco.
     */
    void appendRecord(std::uint32_t iter, double gbestFitness, const Vec<double>& gbestPos);

    /**
     * @brief Lee el k-esimo registro en O(1) usando seekg(headerSize + k * recordSize).
     * @param k Indice 0-based del registro.
     * @throws InvalidParameterException si k >= nRecords().
     * @throws FileFormatException / IOException si ocurre un error o archivo truncado.
     */
    LogRecord readRecord(std::size_t k) const;

    /**
     * @brief Lee todos los registros almacenados secuencialmente.
     */
    std::vector<LogRecord> readAllRecords() const;

    /**
     * @brief Actualiza nRecords en disco y cierra el flujo explicitamente.
     */
    void close();

    const ResultLogHeader& header() const noexcept { return header_; }
    std::size_t recordCount() const noexcept { return header_.nRecords; }
    std::size_t recordSize() const noexcept;
    static constexpr std::size_t headerSize() noexcept { return sizeof(ResultLogHeader); }

private:
    enum class Mode { Read, Write, Closed };

    ResultLog(std::string path, Mode mode, ResultLogHeader header, std::fstream stream);

    std::string path_;
    Mode mode_ = Mode::Closed;
    ResultLogHeader header_;
    mutable std::fstream file_;
};

} // namespace pso
