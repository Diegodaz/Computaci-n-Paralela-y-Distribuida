#include <iostream>
#include <chrono>
#include <vector>
#include <cstring>
#include <iomanip>
#include <cstdlib>
#include <ctime>
#include <algorithm>

using namespace std;
using namespace std::chrono;

void testNestedLoops(int MAX) {
    cout << "\n=== PRUEBA 1: Bucles Anidados (y = A*x) ===" << endl;
    cout << "Tamano de matriz: " << MAX << "x" << MAX << endl;

    double** A = new double*[MAX];
    for(int i = 0; i < MAX; i++) {
        A[i] = new double[MAX];
    }
    double* x = new double[MAX];
    double* y = new double[MAX];

    for(int i = 0; i < MAX; i++) {
        x[i] = (double)(rand() % 100) / 10.0;
        for(int j = 0; j < MAX; j++) {
            A[i][j] = (double)(rand() % 100) / 10.0;
        }
    }

    memset(y, 0, MAX * sizeof(double));
    auto start = high_resolution_clock::now();
    for(int i = 0; i < MAX; i++) {
        for(int j = 0; j < MAX; j++) {
            y[i] += A[i][j] * x[j];
        }
    }
    auto end = high_resolution_clock::now();
    auto duration1 = duration_cast<microseconds>(end - start);
    cout << "Version 1 (i-j, acceso por filas): " << duration1.count() << " us" << endl;

    memset(y, 0, MAX * sizeof(double));
    start = high_resolution_clock::now();
    for(int j = 0; j < MAX; j++) {
        for(int i = 0; i < MAX; i++) {
            y[i] += A[i][j] * x[j];
        }
    }
    end = high_resolution_clock::now();
    auto duration2 = duration_cast<microseconds>(end - start);
    cout << "Version 2 (j-i, acceso por columnas): " << duration2.count() << " us" << endl;

    double speedup = (double)duration1.count() / duration2.count();
    cout << "Speedup (V1/V2): " << fixed << setprecision(2) << speedup << "x" << endl;

    for(int i = 0; i < MAX; i++) {
        delete[] A[i];
    }
    delete[] A;
    delete[] x;
    delete[] y;
}

void classicMatrixMultiply(double** A, double** B, double** C, int n) {
    for(int i = 0; i < n; i++) {
        for(int j = 0; j < n; j++) {
            C[i][j] = 0;
            for(int k = 0; k < n; k++) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

void blockedMatrixMultiply(double** A, double** B, double** C, int n, int blockSize) {
    for(int i = 0; i < n; i++) {
        for(int j = 0; j < n; j++) {
            C[i][j] = 0;
        }
    }

    for(int ii = 0; ii < n; ii += blockSize) {
        for(int jj = 0; jj < n; jj += blockSize) {
            for(int kk = 0; kk < n; kk += blockSize) {
                for(int i = ii; i < min(ii + blockSize, n); i++) {
                    for(int j = jj; j < min(jj + blockSize, n); j++) {
                        double sum = C[i][j];
                        for(int k = kk; k < min(kk + blockSize, n); k++) {
                            sum += A[i][k] * B[k][j];
                        }
                        C[i][j] = sum;
                    }
                }
            }
        }
    }
}

void compareMatrixMultiplication(int n) {
    cout << "\n=== PRUEBA 2: Multiplicacion de Matrices ===" << endl;
    cout << "Tamano de matrices: " << n << "x" << n << endl;

    double** A = new double*[n];
    double** B = new double*[n];
    double** C1 = new double*[n];
    double** C2 = new double*[n];
    for(int i = 0; i < n; i++) {
        A[i] = new double[n];
        B[i] = new double[n];
        C1[i] = new double[n];
        C2[i] = new double[n];
    }

    for(int i = 0; i < n; i++) {
        for(int j = 0; j < n; j++) {
            A[i][j] = (double)(rand() % 10) / 10.0;
            B[i][j] = (double)(rand() % 10) / 10.0;
        }
    }

    auto start = high_resolution_clock::now();
    classicMatrixMultiply(A, B, C1, n);
    auto end = high_resolution_clock::now();
    auto classicTime = duration_cast<milliseconds>(end - start);
    cout << "\nMultiplicacion Clasica (3 bucles):" << endl;
    cout << "  Tiempo: " << classicTime.count() << " ms" << endl;

    int blockSizes[] = {16, 32, 64, 128};
    cout << "\nMultiplicacion por Bloques (6 bucles):" << endl;
    for(int bs : blockSizes) {
        if(bs > n) break;
        start = high_resolution_clock::now();
        blockedMatrixMultiply(A, B, C2, n, bs);
        end = high_resolution_clock::now();
        auto blockedTime = duration_cast<milliseconds>(end - start);

        cout << "  Bloque " << bs << "x" << bs << ":" << endl;
        cout << "    Tiempo: " << blockedTime.count() << " ms" << endl;
        double speedup = (double)classicTime.count() / blockedTime.count();
        cout << "    Speedup: " << fixed << setprecision(2) << speedup << "x" << endl;
    }

    bool correct = true;
    double epsilon = 1e-9;
    for(int i = 0; i < min(5, n) && correct; i++) {
        for(int j = 0; j < min(5, n) && correct; j++) {
            if(abs(C1[i][j] - C2[i][j]) > epsilon) {
                correct = false;
            }
        }
    }
    cout << "\nVerificacion: " << (correct ? "OK" : "ERROR") << endl;

    for(int i = 0; i < n; i++) {
        delete[] A[i];
        delete[] B[i];
        delete[] C1[i];
        delete[] C2[i];
    }
    delete[] A;
    delete[] B;
    delete[] C1;
    delete[] C2;
}

void analyzeDataMovement() {
    cout << "\n=== ANALISIS DE MOVIMIENTO DE DATOS ===" << endl;
    cout << "Row-major: accesos secuenciales, menos fallos de cache" << endl;
    cout << "Column-major: accesos con salto, mas fallos de cache" << endl;
    cout << "Multiplicacion clasica: O(n^3), pero poco amigable con cache" << endl;
    cout << "Multiplicacion por bloques: O(n^3) pero con mejor localidad en cache" << endl;
}

void printValgrindInstructions() {
    cout << "\n=== INSTRUCCIONES PARA PROFILING CON VALGRIND ===" << endl;
    cout << "Compilar con: g++ -g -O2 cache_analysis.cpp -o cache_analysis" << endl;
    cout << "Ejecutar: valgrind --tool=cachegrind --cachegrind-out-file=cache.out ./cache_analysis" << endl;
    cout << "Ver resultados: cg_annotate cache.out" << endl;
    cout << "Visualizar: kcachegrind cache.out" << endl;
}

int main() {
    cout << "=====================================================" << endl;
    cout << "   ANALISIS DE COMPORTAMIENTO DE MEMORIA CACHE" << endl;
    cout << "=====================================================" << endl;

    srand(static_cast<unsigned int>(time(nullptr)));

    int sizes1[] = {100, 500, 1000, 2000};
    for(int size : sizes1) {
        testNestedLoops(size);
    }

    int sizes2[] = {128, 256, 512};
    for(int size : sizes2) {
        compareMatrixMultiplication(size);
    }
    analyzeDataMovement();
    printValgrindInstructions();
    cout << "\n=====================================================" << endl;
    cout << "   CONCLUSIONES" << endl;
    cout << "=====================================================" << endl;
    cout << "1. El orden de los bucles impacta el rendimiento" << endl;
    cout << "2. La multiplicacion por bloques aprovecha mejor la cache" << endl;
    cout << "3. El tamano de bloque depende de la cache del procesador" << endl;
    cout << "4. Ambos algoritmos son O(n^3), pero el desempeño real cambia por la cache" << endl;
    return 0;
}
