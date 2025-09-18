#include <stdio.h>
#include <cuda.h>

int main( void ) 
{
	static size_t const R = 5, C = 5, RC = R*C;
	double * h_matrix = (double*) malloc(RC*sizeof(double));
	for(int i=0; i < RC; i++)
	{
		h_matrix[i] = i;
	}
	printf("PRIMA\n");
	for (size_t i=0; i<R; ++i)
  	{
    	for (size_t j=0; j<C; ++j) printf(" %lf", h_matrix[i*C+j]);
    	printf("\n");
  	}
	printf("-------------\n");

	double * d_matrix;
	cudaMalloc((void**)&d_matrix, RC * sizeof(double));

	int selected_col = 1;
	// cudaMemcpy2D(&d_matrix[selected_col], C*sizeof(double), &h_matrix[selected_col], 
    // 	C*sizeof(double), sizeof(double), R, cudaMemcpyHostToDevice);
	cudaMemcpy2D(&d_matrix[selected_col*C], sizeof(double), &h_matrix[selected_col*C], 
    	sizeof(double), sizeof(double), R, cudaMemcpyHostToDevice);

	cudaMemcpy(h_matrix, d_matrix, RC * sizeof(double), cudaMemcpyDeviceToHost);

	for (size_t i=0; i<R; ++i)
  	{
    	for (size_t j=0; j<C; ++j) printf(" %lf", h_matrix[i*C+j]);
    	printf("\n");
  	}


}