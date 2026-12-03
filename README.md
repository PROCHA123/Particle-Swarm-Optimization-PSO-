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
- Biblioteca de hilos del sistema (`pthread` en Linux/macOS, `winpthread` en MinGW/Windows).
- Opcional para graficar el benchmark: **Python 3** con `matplotlib` (`pip install matplotlib`).
- Opcional para analisis dinamico de memoria: **AddressSanitizer/UBSan** o **Valgrind** (en Linux / WSL).

---

## Compilacion y Pruebas

### 1. Compilacion normal (Release por defecto, `-Wall -Wextra -Wpedantic`)

**Windows (PowerShell con MinGW-W64 de CodeBlocks):**
> Importante: en este equipo el `g++` global del `PATH` es GCC 6.3.0 (sin C++17 completo). Agrega primero `C:\Program Files\CodeBlocks\MinGW\bin` al `PATH` de tu sesion:
```powershell
$env:PATH = "C:\Program Files\CodeBlocks\MinGW\bin;" + $env:PATH
cmake -B build -G "MinGW Makefiles"
cmake --build build
```

**Linux / macOS / WSL:**
```bash
cmake -B build
cmake --build build -j
```

### 2. Ejecutar las pruebas unitarias (sin dependencias externas)

**Con CTest (Windows PowerShell, manteniendo `MinGW\bin` en `PATH` para `ctest`):**
```powershell
ctest --test-dir build --output-on-failure -V
```

**Ejecutando `pso_tests` directamente (todas las suites o una especifica):**
```powershell
# Windows (gracias al enlazado estatico funciona directo):
.\build\pso_tests.exe
.\build\pso_tests.exe vec
.\build\pso_tests.exe exceptions
.\build\pso_tests.exe functions
.\build\pso_tests.exe pso
.\build\pso_tests.exe io
```
```bash
# Linux / macOS / WSL:
./build/pso_tests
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
ctest --test-dir build-asan --output-on-failure -V
```
> **Nota para Windows MinGW:** la distribucion MinGW-W64 de CodeBlocks no incluye `libasan` ni `libubsan` (`ld` falla con `cannot find -lasan`). Para correr ASan en Windows usa WSL (Ubuntu), Clang con `compiler-rt` o MSVC con `/fsanitize=address`.

### 4. Benchmark de rendimiento

**Windows (PowerShell):**
```powershell
cmake --build build --target pso_bench
.\build\pso_bench.exe
python bench/plot.py --input benchmark.csv --output speedup.png
```

**Linux / macOS / WSL:**
```bash
cmake --build build --target pso_bench
./build/pso_bench
python3 bench/plot.py --input benchmark.csv --output speedup.png
```

---

## Ejemplos de ejecucion (`pso_app`)

*(En Linux/macOS/WSL reemplaza `.\build\pso_app.exe` por `./build/pso_app`).*

### Ejecucion directa por CLI con log binario
```powershell
.\build\pso_app.exe --function rastrigin --particles 500 --dim 10 --iters 1000 --w 0.729 --c1 1.49445 --c2 1.49445 --threads 4 --seed 42 --topology global --log data/run.bin
```

### Usando archivo de configuracion `.cfg` (con sobreescritura por CLI)
```powershell
.\build\pso_app.exe --config data/config_ejemplo.cfg --threads 4
```

### Lectura aleatoria de un registro especifico del log binario
*(Requiere haber generado `data/run.bin` con el comando `--log` anterior).*
```powershell
.\build\pso_app.exe --read-log data/run.bin --record 500
```

### Guardar y reanudar una corrida con Checkpoint
```powershell
.\build\pso_app.exe --function rastrigin --particles 200 --dim 10 --iters 500 --checkpoint data/run.ckpt
.\build\pso_app.exe --resume data/run.ckpt --iters 1000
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

## Resultados del benchmark

Medidos con `.\build\pso_bench.exe` (`rastrigin`, `20000` particulas, `200` dimensiones, `20` iteraciones, `3` repeticiones tras `1` corrida de calentamiento descartada):

| Modo | Hilos | Mediana (s) | StdDev (s) | Speedup ($T_{\text{seq}}/T_{\text{par}}$) | Eficiencia | BestFitness |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| Sequential | 1 | `4.0271` | `0.1298` | `1.00x` | `100.00%` | `2.3053e+03` |
| Parallel | 1 | `3.9886` | `0.0176` | `1.01x` | `100.97%` | `2.3053e+03` |
| Parallel | 2 | `2.2904` | `0.0225` | `1.76x` | `87.91%` | `2.3053e+03` |
| Parallel | 4 | `1.5988` | `0.0532` | `2.52x` | `62.97%` | `2.3053e+03` |
| Parallel | 8 | `1.0502` | `0.0438` | `3.83x` | `47.93%` | `2.3053e+03` |

*(Los datos completos se guardan en `benchmark.csv` al ejecutar `pso_bench`).*

---

## Reparto de modulos (equipo de 4 integrantes)

- **Integrante A (Core y Build)**: `CMakeLists.txt`, `Exceptions`, `Vec<T>` (RAII + Regla de Cinco), `Particle`, `Swarm`, `Result`, `SequentialPSO`.
- **Integrante B (Funciones y Topologias)**: `ObjectiveFunction`, `Rastrigin`, `Sphere`, `Rosenbrock`, `Ackley`, `FunctionFactory`, `Topology` (`GlobalTopology`, `RingTopology`).
- **Integrante C (Concurrencia y Rendimiento)**: `ThreadSafeQueue<T>`, `ThreadPool`, `ParallelPSO` (barreras, `std::mutex`, `std::atomic`), `Random`, `bench/benchmark.cpp`.
- **Integrante D (E/S, Utilidades y CLI)**: `Timer` (`timeIt`), `RingBuffer<T>`, `ResultLog`, `Checkpoint`, `ConfigParser`, `src/main.cpp`, `data/config_ejemplo.cfg`, `bench/plot.py`.

---

## Verificacion de memoria y concurrencia con Valgrind (Linux / WSL)

> **Importante:** Valgrind **no existe de forma nativa en Windows** (PowerShell / cmd). Si trabajas en Windows, primero instala una distribucion Linux en WSL (`wsl --install -d Ubuntu`) y ejecuta estos comandos dentro de la terminal de Ubuntu/Linux. En este repositorio no habia WSL ni Valgrind instalado, por lo que esta verificacion queda lista para ejecutarse en Linux o WSL.

1. Instala herramientas en Ubuntu/Debian (si faltan):
   ```bash
   sudo apt update && sudo apt install -y build-essential cmake valgrind
   ```
2. Compila en modo `Debug` para conservar simbolos y numeros de linea exactos:
   ```bash
   cmake -B build-dbg -DCMAKE_BUILD_TYPE=Debug
   cmake --build build-dbg -j
   ```
3. Verifica fugas de memoria (`memcheck`) en todas las suites de prueba, la CLI y el benchmark (con carga reducida):
   ```bash
   valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 \
     ./build-dbg/pso_tests

   valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 \
     ./build-dbg/pso_app --function rastrigin --particles 100 --dim 10 --iters 100 --threads 4 --log /tmp/pso_valgrind.bin --checkpoint /tmp/pso_valgrind.ckpt

   valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 \
     ./build-dbg/pso_app --resume /tmp/pso_valgrind.ckpt

   valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 \
     ./build-dbg/pso_app --read-log /tmp/pso_valgrind.bin --record 10

   valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 \
     ./build-dbg/pso_bench --particles 200 --dim 10 --iters 5 --reps 1 --output /tmp/bench_valgrind.csv
   ```
4. Opcional — verifica condiciones de carrera (*data races*) en `ParallelPSO` y `ThreadPool` con `helgrind`:
   ```bash
   valgrind --tool=helgrind --error-exitcode=1 ./build-dbg/pso_tests pso
   ```
5. Criterio de aprobacion en el reporte de Valgrind:
   - `All heap blocks were freed -- no leaks are possible`
   - `ERROR SUMMARY: 0 errors from 0 contexts`
