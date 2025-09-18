#include <iostream>
#include <cuda.h>
using namespace std;

class c
{
	public:
		double* data;

};

__global__ void f(c * d_c)
{
	printf("device \n");
	for(int i = 0; i < 10; i++)
	{
		printf("device %f \n", d_c->data[i]);
	}
}

__global__ void f1(double * data)
{
	printf("device \n");
	for(int i = 0; i < 10; i++)
	{
		printf("device %f \n", data[i]);
	}
}


c* device_c;

int main()
{

	// double* h_data;
	// h_data = new double[100]{1};

	int d = 10;
	c *host_c = new c();

	host_c->data = new double[d]{1,2,3,4,5,6,7,8,9,10};

	for(int i = 0; i < d; i++)
		cout << host_c->data[i] << " " << endl;


	cudaMalloc((void**)&device_c, sizeof(c));
	cudaMemcpy(device_c, host_c, sizeof(c), cudaMemcpyHostToDevice);	

	double* d_data;
	cudaMalloc((void**)&d_data, d*sizeof(double));
	cudaMemcpy(d_data, host_c->data, d*sizeof(double),cudaMemcpyHostToDevice);

	cudaMemcpy(&(device_c->data), &d_data, sizeof(double*),cudaMemcpyHostToDevice);

	//cudaMemcpy(&device_c->data,&d_data, sizeof(double*),cudaMemcpyDeviceToDevice);

	f<<<1,1>>>(device_c);
	cudaError_t c_ =  cudaGetLastError();
    if ( cudaSuccess != c_ )
    {       
            cout << "transitionFunctionCUDA cudaGetLastError " << c_ << endl;
            printf( "Errorssss!\n" );
    }	
	cudaDeviceSynchronize();

	
	// f1<<<1,1>>>(d_data);
	// cudaError_t c =  cudaGetLastError();
    // if ( cudaSuccess != c )
    // {       
    //         cout << "transitionFunctionCUDA cudaGetLastError " << c << endl;
    //         printf( "Errorssss!\n" );
    // }	
	// cudaDeviceSynchronize();

}




// #include <stdio.h>

// class CudaClass
// {
// public:
// int* data;
// CudaClass() 
// {}
// CudaClass(int x) {
//     data = new int[1]; data[0] = x;
// }
// };

// __global__ void useClass(CudaClass *cudaClass)
// {
//     printf("%d\n", cudaClass->data[0]);
// };




// int main()
// {
//     CudaClass *c;
// 	c = new CudaClass();
// 	c->data = new int[1];
// 	c->data[0] = 1;
//     // create class storage on device and copy top level class
//     CudaClass *d_c;
//     cudaMalloc((void **)&d_c, sizeof(CudaClass));
//     cudaMemcpy(d_c, c, sizeof(CudaClass), cudaMemcpyHostToDevice);
//     // make an allocated region on device for use by pointer in class
//     int *hostdata;
//     cudaMalloc((void **)&hostdata, sizeof(int));
//     cudaMemcpy(hostdata, c->data, sizeof(int), cudaMemcpyHostToDevice);
//     // copy pointer to allocated device storage to device class
//     cudaMemcpy(&(d_c->data), &hostdata, sizeof(int *), cudaMemcpyHostToDevice);
//     useClass<<<1,1>>>(d_c);
//     cudaDeviceSynchronize();
//     return 0;
// }