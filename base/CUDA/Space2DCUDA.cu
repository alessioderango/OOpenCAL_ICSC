#include "Space2DCUDA.h"
#include <string.h>
using namespace std;
using namespace cuda2D;

template <class T>
Space2DCUDA<T>::Space2DCUDA(int dimX, int dimY, int nsteps, char* outputFileName)
{
  init(dimX, dimY, nsteps, outputFileName);
}

template <class T>
Space2DCUDA<T>::Space2DCUDA(Config * config, char* contextExecution)
{
    this->contextExecution = contextExecution;
    ConfigCategory* execContext = config->getConfigCategory("DISTRIBUTED");
    ConfigCategory* generalContext = config->getConfigCategory("GENERAL");

    init((intptr_t)generalContext->getConfigParameter("number_of_columns")->getValue(),
                     (intptr_t)generalContext->getConfigParameter("number_of_rows")->getValue(),
                     (intptr_t)generalContext->getConfigParameter("number_steps")->getValue(),
                     (char*)generalContext->getConfigParameter("output_file_name")->getValue()
                      );
}

template <class T>
void Space2DCUDA<T>::init(int dimX, int dimY, int nsteps, char* outputFileName)
{

    this->outputFileName = outputFileName;
    this->dimX = dimX;
    this->dimY = dimY;
    this->nsteps = nsteps;
   
    regionCurr = new T[dimX * dimY];
    regionNext = new T[dimX * dimY];

    int blockSize = 16; 
    block_size.x = sqrt(blockSize);
    block_size.y = sqrt(blockSize);
    block_size.z = 1;

    grid_size.x = ceil(dimX/(float)block_size.x);
    grid_size.y = ceil(dimY/(float)block_size.y);
    grid_size.z = 1;
    cout << "block_size: " << block_size.x << ", " << block_size.y << endl;
    cout << "grid_size : " << grid_size.x << ", " << grid_size.y << endl;

    block_size_red.x = blockSize;
    block_size_red.y = 1;
    block_size_red.z = 1;

    grid_size_red.x = ceil(dimX*dimY/(float)block_size_red.x);
    grid_size_red.y = 1;
    grid_size_red.z = 1;

    cout << "block_size_red: " << block_size_red.x << ", " << block_size_red.y << endl;
    cout << "grid_size_red : " << grid_size_red.x << ", " << grid_size_red.y << endl;
    // cudaMalloc((void**)&d_spaceEngineCUDA, sizeof(int)); 
    // cudaMemcpy(dimX, dimX, sizeof(int), cudaMemcpyHostToDevice);

//    cudaMemcpyToSymbol(this->dimX  , &(this->dimX), sizeof(int));
//    cudaMemcpyToSymbol(this->dimY  , &(this->dimY), sizeof(int));
//    cudaMemcpyToSymbol(this->d_nsteps, &(this->nsteps), sizeof(int)); 

}


template <class T>
__device__ Space2DCUDA<T>::Space2DCUDA(int dimX, int dimY, int nsteps)
{
    this->dimX = dimX;
    this->dimY = dimY;
    this->nsteps = nsteps;
   
    // regionCurr = new T[dimX * dimY];
    // regionNext = new T[dimX * dimY];
}

template <class T>
__host__ __device__ T &Space2DCUDA<T>::getCellTest(int x, int y)
{
    // x=getToroidal(x, dimX);//(x+dimX)%dimX;
    // y=getToroidal(y, dimY);//(y+dimY)%dimY;

// #ifdef PRECOPY
//     if(x == d_xCurrent && y == d_yCurrent)
//     {
//         return (T&) regionNext[i(x, y)];
//     }
// #endif
    return (T&) regionCurr[i(getToroidal(x, dimX), getToroidal(y, dimY))];
}

template <class T>
__host__ __device__ T &Space2DCUDA<T>::getCell(int x, int y)
{
    // x=getToroidal(x, dimX);//(x+dimX)%dimX;
    // y=getToroidal(y, dimY);//(y+dimY)%dimY;

// #ifdef PRECOPY
//     if(x == d_xCurrent && y == d_yCurrent)
//     {
//         return (T&) regionNext[i(x, y)];
//     }
// #endif
    return (T&) regionCurr[i(getToroidal(x, dimX), getToroidal(y, dimY))];
}

template <class T>
__device__ void Space2DCUDA<T>::setCell(int x, int y, const T &value)
{	
  //  T tmp = (T) regionNext[di(x, y)];
   (regionNext[i(x, y)])=value;
}

template <class T>
__host__ void Space2DCUDA<T>::initCell(int x, int y, const T &value)
{
    regionCurr[i(x, y)] = value;
    regionNext[i(x, y)] = value;
}

template <class T>
__host__ void Space2DCUDA<T>::stampa(int step)
{
    cudaDeviceSynchronize();
    // Move data from device to host
    // cudaMemcpy(spaceEngineCUDA, d_spaceEngineCUDA, sizeof(Space2DCUDA<T>), cudaMemcpyDeviceToHost);
    // cudaMemcpy(regionCurr, ((Space2DCUDA<T>*)(d_spaceEngineCUDA))->regionCurr, dimX*dimY*sizeof(T), cudaMemcpyDeviceToHost);

    // cudaMemcpy(&(((Space2DCUDA<T>*)d_spaceEngineCUDA)->regionCurr), &(regionCurr), sizeof(T*), cudaMemcpyDeviceToHost); 
    // cudaMemcpy(&(((Space2DCUDA<T>*)d_spaceEngineCUDA)->regionNext), &(regionNext), sizeof(T*), cudaMemcpyDeviceToHost); 

    cudaMemcpy(regionCurr, d_regionCurr,  dimX*dimY*sizeof(T), cudaMemcpyDeviceToHost);
    //cudaMemcpy(regionNext, d_regionNext,  dimX*dimY*sizeof(T), cudaMemcpyDeviceToHost);
    
    FILE* f,*fInd;
    char path[128];

    char resultOutputFileName[256];
    strcpy(resultOutputFileName, "./Output/");
    strcat(resultOutputFileName, this->outputFileName);
    
    strcpy(path, resultOutputFileName);
    strcat(path, "0");

    // char stepS[4];
    // sprintf(stepS, "%d", step);
    // strcat(path, stepS);

    char pathIndex[128]; 
    strcpy(pathIndex,path);
    strcat(path, ".txt");
    strcat(pathIndex, "_index.txt");
    if (step == 0)
    {
        remove(path);
        remove(pathIndex);
    }
    
    f = fopen(path, "a");
    fInd = fopen(pathIndex, "a");
    fprintf(f, "----%d-------------------------------\n", step);
    fprintf(fInd,"%d %ld\n", step, ftell(f));
    fprintf(f, "%d-%d \n", dimX, dimY);
    
    for (int y = 0; y < dimY; y++) 
 	{
      for (int x = 0; x < dimX; x++)
      {	
         
         char* str = (regionCurr[i(x, y)]).T::stringEncoding();
         //printf("x=%d y=%d\n", x,y);
         fprintf(f, "%s ", str);
         delete[] str;
      }
      fprintf(f, "\n");
    }

  fprintf(f, "-----------------------------------\n");
  fclose(f);
  fclose(fInd);
  

}

template <class T>
__host__ __device__ RangeCoord Space2DCUDA<T>::getRange(){
  RangeCoord range;
  range.minX = 0;
  range.minY = 0;
  range.maxX = dimX;
  range.maxY = dimY;
return range;
}

template <class T>
__host__ __device__ RangeCoord Space2DCUDA<T>::getDimension(){
  RangeCoord range;
  range.minX = 0;
  range.minY = 0;
  range.maxX = dimX;
  range.maxY = dimY;
return range;
}

template <class T>
Space2DCUDA<T>::~Space2DCUDA()
{

  delete [] regionCurr;
  delete [] regionNext;

  // cudaFree(d_regionCurr);
  // cudaFree(regionNext);
//   cudaFree(d_spaceEngineCUDA);
//   cudaFree(&((Space2DCUDA<T>*)(d_spaceEngineCUDA))->regionCurr);
//   cudaFree(&((Space2DCUDA<T>*)(d_spaceEngineCUDA))->regionNext);
}

template <class T>
__host__ __device__ int Space2DCUDA<T>::getStepCorrente(){
return stepCorrente;
}

template <class T>
__host__ __device__ void Space2DCUDA<T>::setStepCorrente(int step){
stepCorrente = step;
}


// template <class T, class M>
// void Space2DCUDA<T>::transitionFunction(M* d_model)
// {
//         // util::Timer cl_timer_transitionFunctionCUDA;
//         // transitionFunctionCUDA<T, Space2DCUDA<T>, M><<<grid_size,block_size>>>(d_model);
//         // cudaDeviceSynchronize();
//         // double cl_time = static_cast<double>(cl_timer_transitionFunctionCUDA.getTimeNanoseconds());
//         // cl_time_transitionFunctionCUDA += cl_time;

//         // c =  cudaGetLastError();
//         // if ( cudaSuccess != c )
//         // {       
//         //         cout << "transitionFunctionCUDA cudaGetLastError " << c << endl;
//         //         printf( "Errorssss!\n" );
//         // }

//         // swapDevice<T, M, Space2DCUDA<T>><<<1, 1>>>();

//         // T* tmp = d_regionNext;
//         // d_regionNext = d_regionCurr;
//         // d_regionCurr = tmp;

//         // // c =  cudaGetLastError();
//         // // if ( cudaSuccess != c )
//         // // {       
//         // //         cout << "swapDevice cudaGetLastError " << c << endl;
//         // //         printf( "Errorssss!\n" );
//         // // }
     
// }

// template <class T, class M>
// void Space2DCUDA<T>::init(M* d_model)
// {

//     cudaMalloc((void**)&d_regionCurr, dimX*dimY*sizeof(T));
//     cudaMalloc((void**)&d_regionNext, dimX*dimY*sizeof(T));
//     cudaMemcpy(d_regionCurr, regionCurr, dimX*dimY*sizeof(T), cudaMemcpyHostToDevice);
//     cudaMemcpy(d_regionNext, regionNext, dimX*dimY*sizeof(T), cudaMemcpyHostToDevice);

//     allocSpaceEngineDevice<Space2DCUDA<T>, T><<<1,1>>>(dimX, dimY, this->nsteps, d_regionCurr, d_regionNext);
//     cudaError_t c =  cudaGetLastError();
//     if ( cudaSuccess != c )
//     {       
//             cout << "allocSpaceEngineDevice cudaGetLastError " << c << endl;
//             printf( "Errorssss!\n" );
//             exit(0);
//     }
//     setSpaceModel<Space2DCUDA<T>,M><<<1,1>>>((M*)d_model);

// }
