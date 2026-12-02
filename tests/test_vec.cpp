/**
 * @file test_vec.cpp
 * @brief Pruebas unitarias para la plantilla Vec<T>: RAII, Regla de Cinco, operadores y excepciones.
 *
 * QUE hace: Verifica construccion, copia profunda, movimiento, operadores matematicos,
 *           impresion con <<, acceso fuera de rango y discrepancia de dimensiones.
 * POR QUE existe: Garantiza que Vec<T> no tenga fugas, copias superficiales ni errores
 *                 de aritmetica antes de construir Particle, Swarm y PSO sobre el.
 * REQUISITO: Pruebas unitarias de Vec (Fase 1).
 * RESPONSABLE: Integrante A.
 */

#include "TestMacros.hpp"
#include "pso/core/Vec.hpp"
#include "pso/errors/Exceptions.hpp"

#include <cmath>
#include <sstream>
#include <utility>

namespace pso::tests {

namespace {

void testConstructorsAndAccess() {
    Vec<double> empty;
    PSO_ASSERT(empty.empty());
    PSO_ASSERT(empty.size() == 0);
    PSO_ASSERT(empty.data() == nullptr);

    Vec<double> zeros(4);
    PSO_ASSERT(zeros.size() == 4);
    for (std::size_t i = 0; i < zeros.size(); ++i) {
        PSO_ASSERT(zeros[i] == 0.0);
    }

    Vec<double> filled(3, 2.5);
    PSO_ASSERT(filled.size() == 3);
    PSO_ASSERT(filled[0] == 2.5 && filled[1] == 2.5 && filled[2] == 2.5);

    Vec<double> listInit{1.0, -2.0, 3.5};
    PSO_ASSERT(listInit.size() == 3);
    PSO_ASSERT(listInit[0] == 1.0);
    PSO_ASSERT(listInit[1] == -2.0);
    PSO_ASSERT(listInit[2] == 3.5);

    // Verifica operator[] const
    const Vec<double>& cref = listInit;
    PSO_ASSERT(cref[1] == -2.0);
}

void testDeepCopyAndCopyAssignment() {
    Vec<double> original{10.0, 20.0, 30.0};
    Vec<double> copied(original);

    // Deben tener buffers distintos (copia profunda, no superficial)
    PSO_ASSERT(copied == original);
    PSO_ASSERT(copied.data() != original.data());

    copied[0] = 999.0;
    PSO_ASSERT(original[0] == 10.0);
    PSO_ASSERT(copied[0] == 999.0);

    // Asignacion por copia
    Vec<double> assigned{1.0};
    assigned = original;
    PSO_ASSERT(assigned == original);
    PSO_ASSERT(assigned.data() != original.data());
    assigned[2] = -5.0;
    PSO_ASSERT(original[2] == 30.0);

    // Autoasignacion segura
    Vec<double>& alias = assigned;
    assigned = alias;
    PSO_ASSERT(assigned[2] == -5.0);
}

void testMoveSemantics() {
    Vec<double> source{1.0, 2.0, 3.0};
    const double* rawPtr = source.data();

    // Constructor de movimiento: transfiere el puntero sin copiar ni reubicar
    Vec<double> moved(std::move(source));
    PSO_ASSERT(moved.size() == 3);
    PSO_ASSERT(moved.data() == rawPtr);
    PSO_ASSERT(source.size() == 0);
    PSO_ASSERT(source.data() == nullptr);

    // Asignacion por movimiento
    Vec<double> target{9.0, 8.0};
    target = std::move(moved);
    PSO_ASSERT(target.size() == 3);
    PSO_ASSERT(target.data() == rawPtr);
    PSO_ASSERT(target[0] == 1.0 && target[1] == 2.0 && target[2] == 3.0);
    PSO_ASSERT(moved.size() == 0);
    PSO_ASSERT(moved.data() == nullptr);

    // Auto-movimiento seguro
    Vec<double>& alias = target;
    target = std::move(alias);
    PSO_ASSERT(target.size() == 3);
    PSO_ASSERT(target[1] == 2.0);
}

void testArithmeticOperatorsAndStream() {
    Vec<double> a{1.0, 2.0, 3.0};
    Vec<double> b{4.0, -1.0, 0.5};

    Vec<double> sum = a + b;
    PSO_ASSERT((sum == Vec<double>{5.0, 1.0, 3.5}));

    Vec<double> diff = a - b;
    PSO_ASSERT((diff == Vec<double>{-3.0, 3.0, 2.5}));

    Vec<double> scaledRight = a * 2.0;
    Vec<double> scaledLeft = 2.0 * a;
    Vec<double> scaledInt = 2 * a; // Prueba conversion implicita int -> double via hidden friend
    PSO_ASSERT((scaledRight == Vec<double>{2.0, 4.0, 6.0}));
    PSO_ASSERT(scaledLeft == scaledRight);
    PSO_ASSERT(scaledInt == scaledRight);

    Vec<double> hadamard = a * b;
    PSO_ASSERT((hadamard == Vec<double>{4.0, -2.0, 1.5}));

    Vec<double> acc{10.0, 10.0, 10.0};
    acc += a;
    PSO_ASSERT((acc == Vec<double>{11.0, 12.0, 13.0}));
    PSO_ASSERT(acc != a);

    // Formula tipo PSO: v_new = w*v + c1*r1*(pbest - x) + c2*r2*(gbest - x)
    Vec<double> x{1.0, 1.0};
    Vec<double> v{0.5, -0.5};
    Vec<double> pbest{0.0, 0.0};
    Vec<double> gbest{0.0, 0.0};
    Vec<double> vNext = 0.5 * v + 1.5 * 0.5 * (pbest - x) + 1.5 * 0.5 * (gbest - x);
    PSO_ASSERT(std::abs(vNext[0] - (-1.25)) < 1e-12);
    PSO_ASSERT(std::abs(vNext[1] - (-1.75)) < 1e-12);

    std::ostringstream oss;
    oss << a;
    PSO_ASSERT(oss.str() == "[1, 2, 3]");
}

void testVecExceptions() {
    Vec<double> v{1.0, 2.0};
    const Vec<double>& cv = v;

    PSO_ASSERT_THROWS(v[2], InvalidParameterException);
    PSO_ASSERT_THROWS(cv[5], InvalidParameterException);
    PSO_ASSERT_THROWS(v[2], PSOException);

    Vec<double> other{1.0, 2.0, 3.0};
    PSO_ASSERT_THROWS(v + other, DimensionMismatchException);
    PSO_ASSERT_THROWS(v - other, DimensionMismatchException);
    PSO_ASSERT_THROWS(v += other, DimensionMismatchException);
}

} // namespace

void runVecTests() {
    testConstructorsAndAccess();
    testDeepCopyAndCopyAssignment();
    testMoveSemantics();
    testArithmeticOperatorsAndStream();
    testVecExceptions();
    std::cout << "[OK] test_vec: todas las pruebas pasaron.\n";
}

} // namespace pso::tests
