/**
 * @file Random.cpp
 * @brief Implementacion del generador pseudoaleatorio determinista Random.
 *
 * QUE hace: Implementa la generacion uniforme, validacion de rangos y serializacion
 *           del estado interno de std::mt19937_64.
 * POR QUE existe: Centraliza el uso de <random> y permite guardar/reanudar corridas
 *                 exactas mediante Checkpoint en la Fase 4.
 * REQUISITO: Reproducibilidad y encapsulamiento.
 * RESPONSABLE: Integrante A / C.
 */

#include "pso/util/Random.hpp"
#include "pso/errors/Exceptions.hpp"

#include <sstream>

namespace pso {

Random::Random(std::uint64_t seed)
    : engine_(seed) {}

void Random::reseed(std::uint64_t seed) {
    engine_.seed(seed);
}

double Random::uniform(double minVal, double maxVal) {
    if (minVal > maxVal) {
        throw InvalidParameterException("Random::uniform: minVal no puede ser mayor que maxVal");
    }
    if (minVal == maxVal) {
        return minVal;
    }
    std::uniform_real_distribution<double> dist(minVal, maxVal);
    return dist(engine_);
}

double Random::unitUniform() {
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    return dist(engine_);
}

void Random::fillUnit(double* out, std::size_t count) {
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    for (std::size_t i = 0; i < count; ++i) {
        out[i] = dist(engine_);
    }
}

std::string Random::serializeState() const {
    std::ostringstream oss;
    oss << engine_;
    return oss.str();
}

void Random::deserializeState(const std::string& state) {
    std::istringstream iss(state);
    if (!(iss >> engine_)) {
        throw FileFormatException("Estado de RNG corrupto al restaurar Random");
    }
}

} // namespace pso
