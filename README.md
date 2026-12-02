# pso-cpp: Optimizacion por Enjambre de Particulas (PSO) en C++17

Biblioteca modular y aplicacion de consola en **C++17** (sin dependencias externas) que implementa el algoritmo **Particle Swarm Optimization (PSO)** en variantes **secuencial** y **paralela** sobre un `ThreadPool` propio, con reproducibilidad determinista independiente del numero de hilos.

## Modelo matematico

Cada particula $i$ actualiza su velocidad $v_i$ y posicion $x_i$ en cada iteracion usando:

$$v_i = w \cdot v_i + c_1 \cdot r_1 \odot (\text{pbest}_i - x_i) + c_2 \cdot r_2 \odot (\text{gbest}_i - x_i)$$
$$x_i = x_i + v_i$$

Funciones objetivo incluidas:
- **Rastrigin** (base): $f(x) = 10n + \sum_{i=1}^{n} [x_i^2 - 10\cos(2\pi x_i)]$, dominio $[-5.12, 5.12]^n$, minimo global $f(0) = 0$.
- **Sphere**: $f(x) = \sum_{i=1}^{n} x_i^2$, dominio $[-5.12, 5.12]^n$, minimo global $f(0) = 0$.
- **Rosenbrock**: $f(x) = \sum_{i=1}^{n-1} [100(x_{i+1} - x_i^2)^2 + (1 - x_i)^2]$, dominio $[-5.0, 10.0]^n$, minimo global $f(1,\dots,1) = 0$.
- **Ackley**: dominio $[-32.768, 32.768]^n$, minimo global $f(0) = 0$.

---

## Requisitos

- Compilador compatible con **C++17** (`g++ >= 8`, `clang++ >= 7`, o MSVC 2019+).
- **CMake >= 3.16** y generador (`Make`, `MinGW Makefiles` o `Ninja`).
- Biblioteca de hilos del sistema (`pthread` en Linux/macOS, hilos nativos en Windows).
- Opcional para graficar el benchmark: **Python 3** con `matplotlib` (`pip install matplotlib`).
- Opcional para analisis dinamico de memoria: **AddressSanitizer/UBSan** o **Valgrind** (en Linux/WSL).

---

## Compilacion

### 1. Compilacion normal (Release por defecto, `-Wall -Wextra -Wpedantic`)

**Linux / macOS:**
```bash
cmake -B build
cmake --build build -j
```

**Windows (PowerShell con MinGW-W64):**
```powershell
cmake -B build -G "MinGW Makefiles"
cmake --build build
```

### 2. Pruebas unitarias (CTest, sin dependencias externas)

```bash
ctest --test-dir build --output-on-failure -V
```

### 3. Compilacion con AddressSanitizer + UndefinedBehaviorSanitizer (`asan`)

En Linux, macOS o WSL (donde el compilador incluye `libasan` y `libubsan`):
```bash
cmake --build build --target asan
```
O configurando una carpeta dedicada:
```bash
cmake -B build-asan -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=ON
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```
> **Nota para Windows MinGW:** algunas distribuciones de MinGW-W64 (como la incluida con CodeBlocks) no empaquetan `libasan`/`libubsan`. En Windows puede usarse WSL, Clang con `compiler-rt` o MSVC con `/fsanitize=address`.

### 4. Benchmark de rendimiento

```bash
cmake --build build --target pso_bench
./build/pso_bench
python3 bench/plot.py --input benchmark.csv --output speedup.png
```

---

## Ejemplos de ejecucion (`pso_app`)

### Ejecucion directa por CLI con log binario
```bash
./build/pso_app --function rastrigin --particles 500 --dim 10 --iters 1000 \
  --w 0.729 --c1 1.49445 --c2 1.49445 --threads 4 --seed 42 \
  --topology global --log data/run.bin
```

### Usando archivo de configuracion `.cfg` (con sobreescritura por CLI)
```bash
./build/pso_app --config data/config_ejemplo.cfg --threads 4
```

### Lectura aleatoria de un registro especifico del log binario
```bash
./build/pso_app --read-log data/run.bin --record 500
```

### Guardar y reanudar una corrida con Checkpoint
```bash
./build/pso_app --function rastrigin --particles 200 --dim 10 --iters 500 --checkpoint data/run.ckpt
./build/pso_app --resume data/run.ckpt
```

---

## Formato de los archivos binarios

### 1. `ResultLog` (magic `"PSO1"`)

Permite acceso aleatorio en $O(1)$ al registro $k$ mediante `seekg(headerSize + k * recordSize)`.

| Seccion | Campo | Tipo | Tamanio | Descripcion |
| :--- | :--- | :--- | :--- | :--- |
| Encabezado (20 B) | `magic` | `char[4]` | 4 B | Identificador fijo `"PSO1"` |
| Encabezado | `version` | `uint32_t` | 4 B | Version del formato (`1`) |
| Encabezado | `dim` | `uint32_t` | 4 B | Dimension `D` de la posicion |
| Encabezado | `nParticles` | `uint32_t` | 4 B | Numero de particulas |
| Encabezado | `nRecords` | `uint32_t` | 4 B | Total de iteraciones escritas |
| Registro $k$ (`12 + 8*D` B) | `iter` | `uint32_t` | 4 B | Indice de iteracion |
| Registro $k$ | `gbestFitness` | `double` | 8 B | Mejor fitness global |
| Registro $k$ | `gbestPos` | `double[D]` | `8 * D` B | Vector de mejor posicion |

> **Padding y portabilidad:** Los registros se serializan campo por campo para evitar los 4 bytes de relleno (*padding*) que el compilador insertaria entre `uint32_t` y `double` dentro de una `struct`. Se asume el mismo *endianness* (little-endian en `x86_64`) y formato IEEE-754 entre escritor y lector.

### 2. `Checkpoint` (magic `"PSOC"`)

Guarda encabezado `"PSOC"`, version (`1`), `nextIteration`, `totalEvaluations`, toda la estructura `PSOConfig`, `gbestFitness`, `gbestPosition` y, por cada particula, `id`, `fitness`, `pbestFitness`, `position`, `velocity`, `pbestPosition` y el estado completo serializado de su `std::mt19937_64` para reanudacion bit a bit.

---

## Estructura del proyecto

```text
.
├── CMakeLists.txt
├── README.md
├── .gitignore
├── include/pso/
│   ├── core/        Vec.hpp  Particle.hpp  Swarm.hpp  PSOConfig.hpp  Optimizer.hpp  Result.hpp
│   ├── functions/   ObjectiveFunction.hpp  Rastrigin.hpp  Sphere.hpp  Rosenbrock.hpp  Ackley.hpp  FunctionFactory.hpp
│   ├── topology/    Topology.hpp
│   ├── concurrency/ ThreadSafeQueue.hpp  ThreadPool.hpp
│   ├── io/          ResultLog.hpp  Checkpoint.hpp  ConfigParser.hpp
│   ├── util/        RingBuffer.hpp  Random.hpp  Timer.hpp
│   └── errors/      Exceptions.hpp
├── src/             Implementaciones (.cpp) y main.cpp
├── bench/           benchmark.cpp  plot.py
├── tests/           TestMacros.hpp  test_main.cpp  test_vec.cpp  test_functions.cpp  test_io.cpp  test_exceptions.cpp  test_pso.cpp
└── data/            config_ejemplo.cfg
```

---

## Tabla de resultados del benchmark (placeholder)

Carga por defecto: `rastrigin`, `20000` particulas, `200` dimensiones, `20` iteraciones (`3` repeticiones tras `1` corrida de calentamiento descartada):

| Modo | Hilos | Mediana (s) | StdDev (s) | Speedup ($T_{\text{seq}}/T_{\text{par}}$) | Eficiencia |
| :--- | :---: | :---: | :---: | :---: | :---: |
| Sequential | 1 | *TBD* | *TBD* | `1.00x` | `100.0%` |
| Parallel | 1 | *TBD* | *TBD* | *TBD* | *TBD* |
| Parallel | 2 | *TBD* | *TBD* | *TBD* | *TBD* |
| Parallel | 4 | *TBD* | *TBD* | *TBD* | *TBD* |
| Parallel | 8 | *TBD* | *TBD* | *TBD* | *TBD* |

*(Ejecuta `./build/pso_bench` en tu maquina objetivo para llenar `benchmark.csv` y actualizar esta tabla).*

---

## Reparto de modulos (equipo de 4 integrantes)

- **Integrante A (Core y Build)**: `CMakeLists.txt`, `Exceptions`, `Vec<T>` (RAII + Regla de Cinco), `Particle`, `Swarm`, `Result`, `SequentialPSO`.
- **Integrante B (Funciones y Topologias)**: `ObjectiveFunction`, `Rastrigin`, `Sphere`, `Rosenbrock`, `Ackley`, `FunctionFactory`, `Topology` (`GlobalTopology`, `RingTopology`).
- **Integrante C (Concurrencia y Rendimiento)**: `ThreadSafeQueue<T>`, `ThreadPool`, `ParallelPSO` (barreras, `std::mutex`, `std::atomic`), `Random`, `bench/benchmark.cpp`.
- **Integrante D (E/S, Utilidades y CLI)**: `Timer` (`timeIt`), `RingBuffer<T>`, `ResultLog`, `Checkpoint`, `ConfigParser`, `src/main.cpp`, `data/config_ejemplo.cfg`, `bench/plot.py`.

---

## Verificacion de memoria con Valgrind (Linux / WSL)

1. Compila en modo `Debug` (o `RelWithDebInfo`) para conservar simbolos y numeros de linea:
   ```bash
   cmake -B build-dbg -DCMAKE_BUILD_TYPE=Debug
   cmake --build build-dbg
   ```
2. Ejecuta las pruebas y la CLI bajo `valgrind`:
   ```bash
   valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 \
     ./build-dbg/pso_tests

   valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 \
     ./build-dbg/pso_app --function rastrigin --particles 100 --dim 10 --iters 100 --threads 4
   ```
3. Verifica que el reporte final muestre: `All heap blocks were freed -- no leaks are possible` y `ERROR SUMMARY: 0 errors`.
