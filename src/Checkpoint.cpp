/**
 * @file Checkpoint.cpp
 * @brief Implementacion binaria de guardado y restauracion de Checkpoint ("PSOC").
 *
 * QUE hace: Serializa en binario la configuracion, gbest y cada particula (incluyendo
 *           el estado interno serializado de std::mt19937_64 para reanudacion exacta).
 * POR QUE existe: Garantiza que reanudar con --resume archivo.ckpt continue exactamente
 *                 en el punto donde se guardo el enjambre.
 * REQUISITO: Archivos binarios (Checkpoint) + Validacion de magic number.
 * RESPONSABLE: Integrante D.
 */

#include "pso/io/Checkpoint.hpp"
#include "pso/errors/Exceptions.hpp"

#include <cstdint>
#include <cstring>
#include <fstream>
#include <vector>

namespace pso {

namespace {

constexpr char kCheckpointMagic[4] = {'P', 'S', 'O', 'C'};
constexpr std::uint32_t kCheckpointVersion = 1;

struct CheckpointHeader {
    char magic[4] = {'P', 'S', 'O', 'C'};
    std::uint32_t version = kCheckpointVersion;
    std::uint64_t nextIteration = 0;
    std::uint64_t totalEvaluations = 0;
    std::uint64_t numParticles = 0;
    std::uint64_t dimensions = 0;
};

template <typename T>
void writePod(std::ofstream& out, const T& value, const std::string& path) {
    out.write(reinterpret_cast<const char*>(&value), sizeof(T));
    if (!out.good()) {
        throw IOException("Error al escribir datos binarios en checkpoint '" + path + "'");
    }
}

template <typename T>
void readPod(std::ifstream& in, T& value, const std::string& path) {
    in.read(reinterpret_cast<char*>(&value), sizeof(T));
    if (!in.good()) {
        throw FileFormatException("Checkpoint truncado o corrupto al leer '" + path + "'");
    }
}

void writeString(std::ofstream& out, const std::string& text, const std::string& path) {
    const auto len = static_cast<std::uint32_t>(text.size());
    writePod(out, len, path);
    if (len > 0) {
        out.write(text.data(), static_cast<std::streamsize>(len));
        if (!out.good()) {
            throw IOException("Error al escribir cadena en checkpoint '" + path + "'");
        }
    }
}

std::string readString(std::ifstream& in, const std::string& path) {
    std::uint32_t len = 0;
    readPod(in, len, path);
    // Limite defensivo razonable (16 MB) para detectar corrupcion antes de reservar memoria.
    if (len > 16u * 1024u * 1024u) {
        throw FileFormatException("Longitud de cadena corrupta en checkpoint '" + path + "'");
    }
    std::string text(len, '\0');
    if (len > 0) {
        in.read(&text[0], static_cast<std::streamsize>(len));
        if (!in.good()) {
            throw FileFormatException("Cadena truncada en checkpoint '" + path + "'");
        }
    }
    return text;
}

void writeVec(std::ofstream& out, const Vec<double>& vec, const std::string& path) {
    if (!vec.empty()) {
        out.write(reinterpret_cast<const char*>(vec.data()),
                  static_cast<std::streamsize>(vec.size() * sizeof(double)));
        if (!out.good()) {
            throw IOException("Error al escribir vector en checkpoint '" + path + "'");
        }
    }
}

Vec<double> readVec(std::ifstream& in, std::size_t dim, const std::string& path) {
    Vec<double> vec(dim);
    if (dim > 0) {
        in.read(reinterpret_cast<char*>(vec.data()),
                static_cast<std::streamsize>(dim * sizeof(double)));
        if (!in.good()) {
            throw FileFormatException("Vector truncado en checkpoint '" + path + "'");
        }
    }
    return vec;
}

} // namespace

void Checkpoint::save(const std::string& path,
                      const PSOConfig& config,
                      const Swarm& swarm,
                      std::size_t nextIteration) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        throw IOException("No se pudo crear el archivo de checkpoint '" + path + "'");
    }

    CheckpointHeader header;
    std::memcpy(header.magic, kCheckpointMagic, 4);
    header.version = kCheckpointVersion;
    header.nextIteration = static_cast<std::uint64_t>(nextIteration);
    header.totalEvaluations = static_cast<std::uint64_t>(swarm.totalEvaluations());
    header.numParticles = static_cast<std::uint64_t>(swarm.size());
    header.dimensions = static_cast<std::uint64_t>(config.dimensions);

    writePod(out, header, path);

    // Configuracion
    writeString(out, config.functionName, path);
    writeString(out, config.topology, path);
    writeString(out, config.logFile, path);
    writePod(out, static_cast<std::uint64_t>(config.maxIterations), path);
    writePod(out, config.w, path);
    writePod(out, config.c1, path);
    writePod(out, config.c2, path);
    writePod(out, config.vMaxFraction, path);
    writePod(out, static_cast<std::uint64_t>(config.numThreads), path);
    writePod(out, config.seed, path);
    writePod(out, static_cast<std::uint64_t>(config.logInterval), path);

    // Mejor global del enjambre
    writePod(out, swarm.gbestFitness(), path);
    writeVec(out, swarm.gbestPosition(), path);

    // Estado completo de cada particula
    for (std::size_t i = 0; i < swarm.size(); ++i) {
        const Particle& p = swarm.particle(i);
        writePod(out, static_cast<std::uint64_t>(p.id()), path);
        writePod(out, p.fitness(), path);
        writePod(out, p.pbestFitness(), path);
        writeVec(out, p.position(), path);
        writeVec(out, p.velocity(), path);
        writeVec(out, p.pbestPosition(), path);
        writeString(out, p.rngState(), path);
    }

    out.flush();
    if (!out.good()) {
        throw IOException("Error al finalizar escritura de checkpoint '" + path + "'");
    }
}

CheckpointData Checkpoint::load(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        throw IOException("No se pudo abrir el archivo de checkpoint '" + path + "'");
    }

    CheckpointHeader header;
    readPod(in, header, path);

    if (std::memcmp(header.magic, kCheckpointMagic, 4) != 0) {
        throw FileFormatException("Magic number invalido en checkpoint '" + path + "' (se esperaba 'PSOC')");
    }
    if (header.version != kCheckpointVersion) {
        throw FileFormatException("Version de checkpoint no soportada en '" + path + "'");
    }
    if (header.numParticles == 0 || header.dimensions == 0) {
        throw FileFormatException("Dimension o numero de particulas invalido en checkpoint '" + path + "'");
    }

    PSOConfig config;
    config.numParticles = static_cast<std::size_t>(header.numParticles);
    config.dimensions = static_cast<std::size_t>(header.dimensions);

    config.functionName = readString(in, path);
    config.topology = readString(in, path);
    config.logFile = readString(in, path);

    std::uint64_t maxIters = 0;
    std::uint64_t numThreads = 1;
    std::uint64_t logInterval = 100;
    readPod(in, maxIters, path);
    readPod(in, config.w, path);
    readPod(in, config.c1, path);
    readPod(in, config.c2, path);
    readPod(in, config.vMaxFraction, path);
    readPod(in, numThreads, path);
    readPod(in, config.seed, path);
    readPod(in, logInterval, path);

    config.maxIterations = static_cast<std::size_t>(maxIters);
    config.numThreads = static_cast<std::size_t>(numThreads);
    config.logInterval = static_cast<std::size_t>(logInterval);
    config.validate();

    double gbestFitness = 0.0;
    readPod(in, gbestFitness, path);
    Vec<double> gbestPosition = readVec(in, config.dimensions, path);

    std::vector<Particle> particles;
    particles.reserve(config.numParticles);
    for (std::size_t i = 0; i < config.numParticles; ++i) {
        std::uint64_t id = 0;
        double fitness = 0.0;
        double pbestFitness = 0.0;
        readPod(in, id, path);
        readPod(in, fitness, path);
        readPod(in, pbestFitness, path);

        Vec<double> pos = readVec(in, config.dimensions, path);
        Vec<double> vel = readVec(in, config.dimensions, path);
        Vec<double> pbest = readVec(in, config.dimensions, path);
        std::string rngState = readString(in, path);

        particles.emplace_back(static_cast<std::size_t>(id),
                               std::move(pos),
                               std::move(vel),
                               std::move(pbest),
                               fitness,
                               pbestFitness,
                               rngState);
    }

    Swarm swarm(std::move(particles),
                std::move(gbestPosition),
                gbestFitness,
                static_cast<std::size_t>(header.totalEvaluations));

    return CheckpointData{
        std::move(config),
        std::move(swarm),
        static_cast<std::size_t>(header.nextIteration)
    };
}

} // namespace pso
