#include <iostream>
#include <fmt/core.h>
#include <memory>

#include <mpi.h>

#include <windows.h>

#define MATRIX_DIM 25

std::string machine_name()
{
    std::string name = "";

    char hostname[128];
    DWORD size = sizeof(hostname);
    GetComputerNameA(hostname, &size);

    name = hostname;

    return name;
}

void print_vector(const std::string &msg, double *v, int size)
{
    fmt::println("{} : [", msg);

    for (int i = 0; i < size; i++)
    {
        fmt::print("{} ", v[i]);
    }
    fmt::print("]\n");
}

void multipplicar_matriz_vector(double *A, double *x, double *b, int rows, int cols)
{
    for (int i = 0; i < rows; i++)
    {
        b[i] = 0;
        for (int j = 0; j < cols; j++)
        {
            int index = i * cols + j;
            b[i] += A[index] * x[j];
        }
    }
}

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int nprocs;
    int rank;

    // -ranks: identificador unico de cada proceso
    MPI_Comm_size(MPI_COMM_WORLD, &nprocs);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    // numero de filas para cada RANK
    int row_per_rank;

    // numero de filas de la matriz con el PADDING
    int rows_alloc = MATRIX_DIM;

    // Nnumero de filas para relleno de la matriz
    int padding = 0;
    if (MATRIX_DIM % nprocs != 0)
    {
        int delta = std::ceil(MATRIX_DIM * 1.0 / nprocs); // 7
        rows_alloc = delta * nprocs;                      // 28
        padding = rows_alloc - MATRIX_DIM;                // 3
    }
    row_per_rank = rows_alloc / nprocs; // 7 o 8

    std::unique_ptr<double[]> A;                                          // los otro no neceitas todas las matrices -> rank 0
    std::unique_ptr<double[]> b;                                          // rank 0
    std::unique_ptr<double[]> x = std::make_unique<double[]>(MATRIX_DIM); // este es un vector de copia de ceros

    std::unique_ptr<double[]> A_local; // tendra todos los ranks 7*25 siendo su dimension
    std::unique_ptr<double[]> b_local; // en trodos los ranks esta este vector ya que realiza todos los calculos dimension 7

    // A_local * x
    // 7x25

    if (rank == 0)
    {
        fmt::println("Dimension: {},row_alloc={}, rows per rank: {}, padding={}", MATRIX_DIM, rows_alloc, row_per_rank, padding);

        // inicializar A y B estos estan en rank 0
        A = std::make_unique<double[]>(rows_alloc * MATRIX_DIM); // por que se debe poner el relleno

        b = std::make_unique<double[]>(rows_alloc); // debe tener 28 con los 3 de relleno
        for (int i = 0; i < MATRIX_DIM; i++)
        {
            for (int j = 0; j < MATRIX_DIM; j++)
            {
                // no se puede mandar cuarto de fila lo que se hace es enviar 7 filas completas, cunado llegue a b_local va a ser de dimension (7*25) (25*[]) = 7 filas completas
                // como se pasa del index_j a la posicion de memoria sera fila* 25 *j
                int index = i * MATRIX_DIM + j;
                A[index] = i; // la matriz A tiene los elementos iguales a su numero de fila
            }
        }
    }
    // vector x
    for (int i = 0; i < MATRIX_DIM; i++)
    {
        x[i] = 1; // el vector x tiene todos sus elementos iguales a 1 siendso 1 +1+ ..=25 2+2+..=50
    }

    // se va solicitar memorial para los vecores locales en cada rank
    A_local = std::make_unique<double[]>(row_per_rank * MATRIX_DIM); // cada rank tiene 7 filas completas
    b_local = std::make_unique<double[]>(row_per_rank);              // cada rank tiene 7 elementos del vector b

    // if (rank==1)
    // {
    //     print_vector("rank 1 antes vector x", x.get(),  MATRIX_DIM);
    // }

    // enviar el vector x a todos los ranks Bcast
    MPI_Bcast(x.get(), MATRIX_DIM, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    // get va a puntar al primer elemento del array ( es decir los datos) es de lectura y escritura
    // MATRIX_DIM numero de elementos 25
    // MPI_DOUBLE tipo de dato
    // quien envia los datos es el rank 0, rank origgen

    // el MPI_COMM_WORLD es el comunicador global
    // if (rank ==1)
    // {
    //     print_vector("rank 1 despues vector x", x.get(), MATRIX_DIM);
    //  }
    // auto msg = fmt::format("Rank {} antes", rank);
    // print_vector(msg, A_local.get(), 2 * MATRIX_DIM);

    // enviar los bloques de la matriz A ==> 7*25
    MPI_Scatter(A.get(), row_per_rank * MATRIX_DIM, MPI_DOUBLE,       // envio
                A_local.get(), row_per_rank * MATRIX_DIM, MPI_DOUBLE, // recepcion
                0,                                                    // rank que envia
                MPI_COMM_WORLD                                        // grupo de comunicacion
    );
    // msg = fmt::format("Rank {} despues Scatter", rank);
    // print_vector(msg, A_local.get(), 2 * MATRIX_DIM);

    // multiplicar la parte local de la matriz A por el vector x A_local * x = b (7elementos)
    // multipplicar_matriz_vector(A_local, x, b_local, row_per_rank, MATRIX_DIM);
    multipplicar_matriz_vector(A_local.get(), x.get(), b_local.get(), row_per_rank, MATRIX_DIM);
    // for (int i = 0; i < row_per_rank; i++)
    // {
    //     b_local[i] = rank * 10;
    // }
    // enviar el resulato parcial al rank 0
    MPI_Gather(b_local.get(), row_per_rank, MPI_DOUBLE, // envio
               b.get(), row_per_rank, MPI_DOUBLE,       // recepcion
               0,                                       // rank que recibe
               MPI_COMM_WORLD                           // grupo de comunicacion
    );

    if (rank == 0)
    {
        print_vector("resultado: ", b.get(), MATRIX_DIM);
    }

    MPI_Finalize();

    return 0;
}
