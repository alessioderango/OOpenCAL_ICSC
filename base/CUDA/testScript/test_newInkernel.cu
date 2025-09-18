#include <iostream>
#include <cuda.h>
using namespace std;

class Padre
{
	public:
	 	__device__ virtual void stampa() = 0;

};

class Figlio: public Padre
{
	public:
	 	__device__ void stampa(){
			printf("stampa Figlio");
		}

};

__device__ Figlio * padre_device;

__global__ void stampaKernel()
{
	printf("chiamo stampa \n");
	padre_device->stampa();
}

template <class T>
__global__ void alloca_()
{
	printf("alloco \n");
	padre_device = new T();
	printf("finito allocazione \n");
}

int main()
{

	alloca_<Figlio><<<1,1>>>();
	cudaError_t c_ =  cudaGetLastError();
    if ( cudaSuccess != c_ )
    {       
            cout << "alloca_ cudaGetLastError " << c_ << endl;
            printf( "Errorssss!\n" );
    }	
	cudaDeviceSynchronize();
	printf( "run stampaKernel\n" );
	stampaKernel<<<1,1>>>();
	c_ =  cudaGetLastError();
    if ( cudaSuccess != c_ )
    {       
            cout << "stampaKernel cudaGetLastError " << c_ << endl;
            printf( "Errorssss!\n" );
    }	
	cudaDeviceSynchronize();

	

}

