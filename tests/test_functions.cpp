/**
 * @file test_functions.cpp
 * @brief Pruebas unitarias para ObjectiveFunction, sus derivadas y FunctionFactory.
 *
 * QUE hace: Verifica los minimos globales exactos de Rastrigin(0)=0, Sphere(0)=0,
 *           Rosenbrock(1,...,1)=0 y Ackley(0)~=0, sus dominios, polimorfismo y
 *           lanzamiento de excepciones ante funciones desconocidas o vectores invalidos.
 * POR QUE existe: Asegura que el paisaje matematico que optimiza PSO sea exacto.
 * REQUISITO: Pruebas de funciones (Fase 2).
 * RESPONSABLE: Integrante B.
 */

#include "TestMacros.hpp"
#include "pso/core/Vec.hpp"
#include "pso/errors/Exceptions.hpp"
#include "pso/functions/FunctionFactory.hpp"
#include "pso/functions/ObjectiveFunction.hpp"

#include <cmath>
#include <iostream>
#include <memory>

namespace pso::tests {

namespace {

void testGlobalMinimaAndValues() {
    const Vec<double> zero5(5, 0.0);
    const Vec<double> ones5(5, 1.0);

    {
        std::unique_ptr<ObjectiveFunction> fn = FunctionFactory::create("rastrigin");
        PSO_ASSERT(fn->name() == "rastrigin");
        PSO_ASSERT(std::abs(fn->evaluate(zero5) - 0.0) < 1e-12);
        // En x = (1, 1, ..., 1): sum(1 - 10*cos(2pi)) + 10n = sum(1 - 10) + 10n = n
        PSO_ASSERT(std::abs(fn->evaluate(ones5) - 5.0) < 1e-12);
        const auto b = fn->bounds();
        PSO_ASSERT(b.first < b.second);
    }

    {
        std::unique_ptr<ObjectiveFunction> fn = FunctionFactory::create("Sphere");
        PSO_ASSERT(fn->name() == "sphere");
        PSO_ASSERT(std::abs(fn->evaluate(zero5) - 0.0) < 1e-12);
        const Vec<double> v{3.0, 4.0};
        PSO_ASSERT(std::abs(fn->evaluate(v) - 25.0) < 1e-12);
    }

    {
        std::unique_ptr<ObjectiveFunction> fn = FunctionFactory::create("ROSENBROCK");
        PSO_ASSERT(fn->name() == "rosenbrock");
        PSO_ASSERT(std::abs(fn->evaluate(ones5) - 0.0) < 1e-12);
        const Vec<double> origin2{0.0, 0.0};
        PSO_ASSERT(std::abs(fn->evaluate(origin2) - 1.0) < 1e-12);
    }

    {
        std::unique_ptr<ObjectiveFunction> fn = FunctionFactory::create("ackley");
        PSO_ASSERT(fn->name() == "ackley");
        // En x = 0, -20*exp(0) - exp(1) + 20 + e puede dejar error de punto flotante ~1e-15
        PSO_ASSERT(std::abs(fn->evaluate(zero5)) < 1e-12);
    }
}

void testFactoryAndFunctionExceptions() {
    PSO_ASSERT_THROWS(FunctionFactory::create("funcion_inexistente"), UnknownFunctionException);
    PSO_ASSERT_THROWS(FunctionFactory::create(""), UnknownFunctionException);

    const auto rastrigin = FunctionFactory::create("rastrigin");
    const Vec<double> empty;
    PSO_ASSERT_THROWS(rastrigin->evaluate(empty), InvalidParameterException);

    const auto rosenbrock = FunctionFactory::create("rosenbrock");
    const Vec<double> dim1{1.0};
    PSO_ASSERT_THROWS(rosenbrock->evaluate(dim1), InvalidParameterException);
}

} // namespace

void runFunctionsTests() {
    testGlobalMinimaAndValues();
    testFactoryAndFunctionExceptions();
    std::cout << "[OK] test_functions: todas las pruebas pasaron.\n";
}

} // namespace pso::tests
