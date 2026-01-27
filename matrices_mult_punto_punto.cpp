#include <iostream>
#include <fmt/core.h>
#include <memory>
#include <mpi.h>
#define MATRIX_DIM 25
void multiplicar_matriz_vector(double *A, double *x, double *b, int rows, int cols)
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

void print_vector(const std::string &msg, double *v, int size)
{
    fmt::println("{} : [", msg);

    for (int i = 0; i < size; i++)
    {
        fmt::print("{} ", v[i]);
    }
    fmt::print("]\n");
}

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int nprocs;
    int rank;

    // -ranks: identificador unico de cada proceso
    MPI_Comm_size(MPI_COMM_WORLD, &nprocs);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    int padding = 0;
    int row_alloc=MATRIX_DIM;
    int row_per_rank;

    if (MATRIX_DIM % nprocs != 0)
    {
        int delta= std::ceil(MATRIX_DIM*1.0/nprocs);
        row_alloc= delta*nprocs;
        padding= row_alloc - MATRIX_DIM;
    
    }
    row_per_rank= row_alloc / nprocs;
    // matriz A
    std::unique_ptr<double[]> A;
    // vector x
    std::unique_ptr<double[]> x;
    // vector b
    std::unique_ptr<double[]> b;

    // partes locales
    std::unique_ptr<double[]> A_local;
    std::unique_ptr<double[]> b_local;

    if (rank==0)
    {
        fmt::println("MATRIX_DIM={} nprocs={} row_alloc={} padding={} row_per_rank={}", MATRIX_DIM, nprocs, row_alloc, padding, row_per_rank);
        A = std::make_unique<double[]>(row_alloc * MATRIX_DIM); // matriz A con padding
        b = std::make_unique<double[]>(row_alloc);              // vector b con padding
        for (int i = 0; i < MATRIX_DIM; i++)
        {
            for (int j = 0; j < MATRIX_DIM; j++)
            {
                int index = i * MATRIX_DIM + j;
                A[index] = i; // la matriz A tiene los elementos iguales a su numero de fila
            }
        }   
    }
    // vector x
    x =  std::make_unique<double[]>(MATRIX_DIM);
    for (int i = 0; i < MATRIX_DIM; i++)
    {
        x[i] = 1; // el vector x tiene todos sus elementos iguales a 1 siendso 1 +1+ ..=25 2+2+..=50
    }
    // se va solicitar memorial para los vecores locales en cada rank
    A_local = std::make_unique<double[]>(row_per_rank * MATRIX_DIM); // cada
    b_local = std::make_unique<double[]>(row_per_rank);              // cada rank tiene 7 elementos del vector b
    // enviar el vector x a todos los ranks Bcast para despues usar comunicacion punto a punto
    MPI_Bcast(x.get(), MATRIX_DIM, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    // enviar los bloques de la matriz A ==> 7*25 usando MPI_Recv en cada rank
    if (rank==0)
    {
        for (int r=0; r<nprocs; r++)
        {
            if (r==0)
            {
                // copiar directamente a A_local
                std::memcpy(A_local.get(), A.get(), row_per_rank * MATRIX_DIM* sizeof(double));
            }
            else
            {
                MPI_Send( A.get() + r* row_per_rank * MATRIX_DIM, // buffer
                          row_per_rank * MATRIX_DIM,               // numero de elementos
                          MPI_DOUBLE,                              // tipo de dato
                          r,                                       // rank destino
                          0,                                       // tag
                          MPI_COMM_WORLD                           // comunicador
                );
            }
        }
    }
    else
    {
        MPI_Recv( A_local.get(),                          // buffer
                  row_per_rank * MATRIX_DIM,             // numero de elementos
                  MPI_DOUBLE,                            // tipo de dato
                  0,                                     // rank origen
                  0,                                     // tag
                  MPI_COMM_WORLD,                        // comunicador
                  MPI_STATUS_IGNORE                      // estado
        );
    }
    // multiplicar la parte local de la matriz A por el vector x A_local * x = b (7elementos)
    multiplicar_matriz_vector(A_local.get(), x.get(), b_local.get(), row_per_rank, MATRIX_DIM);
    // enviar el resulato parcial al rank 0 usando MPI_Send
    if (rank==0)
    {
        for (int r=0; r<nprocs; r++)
        {
            if (r==0)
            {
                // copiar directamente de b_local
                std::memcpy(b.get(), b_local.get(), row_per_rank * sizeof(double));
            }
            else
            {
                MPI_Recv( b.get() + r* row_per_rank,      // buffer
                          row_per_rank,                     // numero de elementos
                          MPI_DOUBLE,                       // tipo de dato
                          r,                                // rank origen
                          0,                                // tag
                          MPI_COMM_WORLD,                   // comunicador
                          MPI_STATUS_IGNORE                 // estado
                );
            }
        }
        // imprimir el resultado final sin padding
        print_vector("Resultado final b", b.get(), MATRIX_DIM);
    }
    else
    {
        MPI_Send( b_local.get(),               // buffer
                  row_per_rank,                // numero de elementos
                  MPI_DOUBLE,                  // tipo de dato
                  0,                           // rank destino
                  0,                           // tag
                  MPI_COMM_WORLD                // comunicador
        );
    }
    
    
    MPI_Finalize();
    return 0;
}