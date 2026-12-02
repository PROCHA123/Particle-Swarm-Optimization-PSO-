/**
 * @file ResultLog.cpp
 * @brief Implementacion de lectura/escritura binaria con acceso aleatorio para ResultLog.
 *
 * QUE hace: Serializa y deserializa el encabezado "PSO1" y registros fijos usando
 *           ostream::write / istream::read y reinterpret_cast.
 * POR QUE existe: Permite acceso aleatorio directo a cualquier iteracion k con seekg().
 *
 * NOTAS SOBRE PADDING Y PORTABILIDAD:
 * 1. Padding: Si definieramos una struct { uint32_t iter; double gbestFitness; }, el
 *    compilador insertaria 4 bytes de relleno (padding) entre 'iter' (4 B) y
 *    'gbestFitness' (8 B) para alinear el double a frontera de 8 bytes. Para evitar
 *    desperdicio y ambiguedad entre compiladores, escribimos campo por campo de forma
 *    contigua: [uint32_t iter][double gbestFitness][double * dim].
 * 2. Portabilidad: Este formato asume el mismo orden de bytes (endianness, little-endian
 *    en x86_64) y representacion IEEE-754 de double entre el escritor y el lector. Para
 *    intercambio entre arquitecturas big/little-endian se requeriria normalizar byte order.
 *
 * REQUISITO: Archivos binarios (ResultLog).
 * RESPONSABLE: Integrante D.
 */

#include "pso/io/ResultLog.hpp"
#include "pso/errors/Exceptions.hpp"

#include <cstring>
#include <sstream>
#include <utility>

namespace pso {

namespace {
constexpr char kMagic[4] = {'P', 'S', 'O', '1'};
constexpr std::uint32_t kVersion = 1;
} // namespace

ResultLog::ResultLog(std::string path, Mode mode, ResultLogHeader header, std::fstream stream)
    : path_(std::move(path)),
      mode_(mode),
      header_(header),
      file_(std::move(stream)) {}

ResultLog::~ResultLog() noexcept {
    try {
        close();
    } catch (...) {
        // Un destructor nunca debe propagar excepciones al exterior.
    }
}

ResultLog ResultLog::create(const std::string& path,
                            std::uint32_t dim,
                            std::uint32_t nParticles) {
    if (dim == 0 || nParticles == 0) {
        throw InvalidParameterException("ResultLog::create requiere dim > 0 y nParticles > 0");
    }

    std::fstream stream(path, std::ios::binary | std::ios::out | std::ios::trunc);
    if (!stream.is_open()) {
        throw IOException("No se pudo crear el archivo de log binario: '" + path + "'");
    }

    ResultLogHeader header;
    std::memcpy(header.magic, kMagic, 4);
    header.version = kVersion;
    header.dim = dim;
    header.nParticles = nParticles;
    header.nRecords = 0;

    stream.write(reinterpret_cast<const char*>(&header), sizeof(ResultLogHeader));
    if (!stream.good()) {
        throw IOException("Error al escribir el encabezado en '" + path + "'");
    }

    return ResultLog(path, Mode::Write, header, std::move(stream));
}

ResultLog ResultLog::openForRead(const std::string& path) {
    std::fstream stream(path, std::ios::binary | std::ios::in);
    if (!stream.is_open()) {
        throw IOException("No se pudo abrir el archivo de log binario: '" + path + "'");
    }

    ResultLogHeader header;
    stream.read(reinterpret_cast<char*>(&header), sizeof(ResultLogHeader));
    if (!stream.good()) {
        throw FileFormatException("Archivo de log binario truncado o encabezado incompleto: '" + path + "'");
    }

    if (std::memcmp(header.magic, kMagic, 4) != 0) {
        throw FileFormatException("Magic number invalido en '" + path + "' (se esperaba 'PSO1')");
    }
    if (header.version != kVersion) {
        throw FileFormatException("Version no soportada en '" + path + "'");
    }
    if (header.dim == 0) {
        throw FileFormatException("Dimension invalida (0) en encabezado de '" + path + "'");
    }

    return ResultLog(path, Mode::Read, header, std::move(stream));
}

std::size_t ResultLog::recordSize() const noexcept {
    // Tamanio fijo exacto sin padding: iter (4B) + gbestFitness (8B) + dim * double (8B * dim)
    return sizeof(std::uint32_t) + sizeof(double) +
           static_cast<std::size_t>(header_.dim) * sizeof(double);
}

void ResultLog::appendRecord(std::uint32_t iter,
                             double gbestFitness,
                             const Vec<double>& gbestPos) {
    if (mode_ != Mode::Write || !file_.is_open()) {
        throw IOException("ResultLog::appendRecord: el log no esta abierto para escritura");
    }
    if (gbestPos.size() != header_.dim) {
        throw DimensionMismatchException(header_.dim, gbestPos.size(), "ResultLog::appendRecord");
    }

    file_.write(reinterpret_cast<const char*>(&iter), sizeof(std::uint32_t));
    file_.write(reinterpret_cast<const char*>(&gbestFitness), sizeof(double));
    file_.write(reinterpret_cast<const char*>(gbestPos.data()),
                static_cast<std::streamsize>(gbestPos.size() * sizeof(double)));

    if (!file_.good()) {
        throw IOException("Error al escribir registro en el log binario '" + path_ + "'");
    }

    ++header_.nRecords;
}

LogRecord ResultLog::readRecord(std::size_t k) const {
    if (mode_ == Mode::Closed || !file_.is_open()) {
        throw IOException("ResultLog::readRecord: el archivo esta cerrado");
    }
    if (k >= header_.nRecords) {
        std::ostringstream oss;
        oss << "Indice de registro fuera de rango: k=" << k
            << ", nRecords=" << header_.nRecords;
        throw InvalidParameterException(oss.str());
    }

    // Acceso aleatorio directo en O(1) saltando encabezado + k registros previos.
    const std::streamoff offset = static_cast<std::streamoff>(headerSize() + k * recordSize());
    file_.clear();
    file_.seekg(offset, std::ios::beg);
    if (!file_.good()) {
        throw IOException("Error en seekg() leyendo el registro " + std::to_string(k));
    }

    LogRecord record;
    record.gbestPos = Vec<double>(header_.dim);

    file_.read(reinterpret_cast<char*>(&record.iter), sizeof(std::uint32_t));
    file_.read(reinterpret_cast<char*>(&record.gbestFitness), sizeof(double));
    file_.read(reinterpret_cast<char*>(record.gbestPos.data()),
               static_cast<std::streamsize>(header_.dim * sizeof(double)));

    if (!file_.good()) {
        throw FileFormatException("Registro truncado o corrupto en indice " + std::to_string(k));
    }

    return record;
}

std::vector<LogRecord> ResultLog::readAllRecords() const {
    std::vector<LogRecord> records;
    records.reserve(header_.nRecords);
    for (std::size_t k = 0; k < header_.nRecords; ++k) {
        records.push_back(readRecord(k));
    }
    return records;
}

void ResultLog::close() {
    if (mode_ == Mode::Closed) {
        return;
    }

    if (mode_ == Mode::Write && file_.is_open()) {
        // Actualizamos el encabezado en el offset 0 con el total final de registros escritos.
        file_.clear();
        file_.seekp(0, std::ios::beg);
        file_.write(reinterpret_cast<const char*>(&header_), sizeof(ResultLogHeader));
        file_.flush();
        if (!file_.good()) {
            file_.close();
            mode_ = Mode::Closed;
            throw IOException("Error al actualizar encabezado final en '" + path_ + "'");
        }
    }

    if (file_.is_open()) {
        file_.close();
    }
    mode_ = Mode::Closed;
}

} // namespace pso
