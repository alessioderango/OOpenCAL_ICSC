#ifndef Space2DMultiCUDASmart_H
#define Space2DMultiCUDASmart_H

#include <iostream>
#include <stdlib.h>
#include <cuda.h>
#include <cuda_runtime.h>
#include "../Space2D.h"
#include "../Engine2D.h"
#include "../Element.h"
#include <mpi.h>
#define EXCHBORDTAG 200


namespace multicudasmart2D
{

struct transInfo
{
  int startInnerX;
  int startInnerY;
  int endInnerX;
  int endInnerY;
};


//#define PRECOPY
#define i(x, y) ((y)*(localDimTotX) + (x))//|< macro for converting 2D coordinates in the index of the space array
//#define di(x, y) ((y)*(((Space2DMultiCUDASmart<T,M>*)d_spaceEngineCUDA)->dimX) + (x))//|< macro for converting 2D coordinates in the index of the space array
#define getToroidal(index, size) (   (index)<0?((size)+(index)):( (index)>((size)-1)?((index)-(size)):(index) )   )

void* spaceEngineCUDA;
__device__ void* d_spaceEngineCUDA;

template <class T, class M>
__global__ void setSpaceModel(M* d_model)
{
    d_model->space = (T*)d_spaceEngineCUDA;
}


template <class T, class M, class S>
__global__ void swapDevice()
{	
  int y = blockIdx.y * blockDim.y + threadIdx.y;
  int x = blockIdx.x * blockDim.x + threadIdx.x;
//   printf("jj x = %d, Y = %d, dimX = %d, dimY = %d \n", x, y, ((S*)d_spaceEngineCUDA)->localDimTotX, ((S*)d_spaceEngineCUDA)->localDimTotY);

//   if (x < 0 or x >= ((S*)d_spaceEngineCUDA)->dimX or y < 0 or y >= ((S*)d_spaceEngineCUDA)->dimY)
//         return;


    if ( x == 0 && y == 0)
    {
        ((S*)d_spaceEngineCUDA)->stepCorrente++;
        // printf("swap step = %d \n", ((S*)d_spaceEngineCUDA)->stepCorrente);
    }
#ifdef DEEPUPDATE
     if (x < ((S*)d_spaceEngineCUDA)->borderSizeX or x >= ((S*)d_spaceEngineCUDA)->localDimTotX - ((S*)d_spaceEngineCUDA)->borderSizeX or
        y < ((S*)d_spaceEngineCUDA)->borderSizeY or y >= ((S*)d_spaceEngineCUDA)->localDimTotY - ((S*)d_spaceEngineCUDA)->borderSizeY)
        return;
    ((S*)d_spaceEngineCUDA)->regionCurr[di(x, y)] = ((S*)d_spaceEngineCUDA)->regionNext[di(x, y)];
    // cout << "DEEP UPDATE" << endl;
#else
    if ( x == 0 && y == 0)
    {
        T* temp = ((S*)d_spaceEngineCUDA)->regionNext;
        ((S*)d_spaceEngineCUDA)->regionNext = ((S*)d_spaceEngineCUDA)->regionCurr;
        ((S*)d_spaceEngineCUDA)->regionCurr = temp;
        // printf("Fatto swap\n");
    }
#endif
}


template <class S, class T>
__global__ void allocSpaceEngineDevice(int rank, int dimX, int dimY, int localDimTotX, int localDimTotY, int borderSizeX, int borderSizeY, bool unidimX, bool unidimY, int nsteps, T* _regionCurr, T* _regionNext, int offsetX, int offsetY, struct transInfo tI)
{

    printf("rank %d, localDimTotX %d, localDimTotY %d, borderSizeX %d, borderSizeY %d, unidimX %d, unidimY %d, nsteps %d \n", rank, localDimTotX, localDimTotY, borderSizeX, borderSizeY, unidimX, unidimY, nsteps);

    d_spaceEngineCUDA = new S(rank, dimX, dimY, localDimTotX, localDimTotY, borderSizeX, borderSizeY, unidimX, unidimY, nsteps, offsetX, offsetY, tI);
    ((S*)d_spaceEngineCUDA)->regionCurr = _regionCurr;
    ((S*)d_spaceEngineCUDA)->regionNext = _regionNext;
    printf("allocSpaceEngineDevice d_spaceEngineCUDA %p \n", d_spaceEngineCUDA);
    printf("allocato d_spaceEngineCUDA\n");

}

template <class T, class S, class M>
__global__ void transitionFunctionCUDABorder(M* d_model)
{
	// x (threadID)

	// xMat+=borderSX
	// yMat+=borderSY*2

	// r=x/borderSizeX
	// c=x%borderSizeX

	// if(r >= localDimY-2*borderSizeY)
	// {
	// 	xMat+= localDimX-borderSX
	// 	r -= localDimY-2*borderSizeY
	// }

	// xMat+=c
	// yMat+=r

    int x = blockIdx.x * blockDim.x + threadIdx.x;

    //BORDER VERTICAL (X)
    if (!((S*)d_spaceEngineCUDA)->unidimX && x < (2*(((S*)d_spaceEngineCUDA)->localDimY-2*((S*)d_spaceEngineCUDA)->borderSizeY)*((S*)d_spaceEngineCUDA)->borderSizeX ))
    {
	    int xMat = ((S*)d_spaceEngineCUDA)->borderSizeX;
	    int yMat = ((S*)d_spaceEngineCUDA)->borderSizeY*2;

	    int r = x/(((S*)d_spaceEngineCUDA)->borderSizeX);
	    int c = x%(((S*)d_spaceEngineCUDA)->borderSizeX);

	    if(r >= ((S*)d_spaceEngineCUDA)->localDimY - 2*((S*)d_spaceEngineCUDA)->borderSizeY)
	    {
	    	xMat += ((S*)d_spaceEngineCUDA)->localDimX-((S*)d_spaceEngineCUDA)->borderSizeX;
	    	r    -= ((S*)d_spaceEngineCUDA)->localDimY - 2*((S*)d_spaceEngineCUDA)->borderSizeY;
	    }

	    xMat+=c;
	    yMat+=r;
      // printf("X -- xMat %d yMat %d \n", xMat, yMat);
        d_model->transitionFunction(xMat+((S*)d_spaceEngineCUDA)->offsetX,yMat+((S*)d_spaceEngineCUDA)->offsetY);
    }

  //BORDER HORIZONTAL (Y)
    if (((S*)d_spaceEngineCUDA)->unidimY || x >= (2*((S*)d_spaceEngineCUDA)->localDimX*((S*)d_spaceEngineCUDA)->borderSizeY ))
        return;   

	int xMat = ((S*)d_spaceEngineCUDA)->borderSizeX;
	int yMat = ((S*)d_spaceEngineCUDA)->borderSizeY;

	int r = x/(2*((S*)d_spaceEngineCUDA)->localDimX);
	int c = x%(2*((S*)d_spaceEngineCUDA)->localDimX);

	if(c >= ((S*)d_spaceEngineCUDA)->localDimX)
	{
		yMat+=((S*)d_spaceEngineCUDA)->localDimY-((S*)d_spaceEngineCUDA)->borderSizeY;
		c -= ((S*)d_spaceEngineCUDA)->localDimX;
	}

	xMat+=c;
	yMat+=r;
  //printf("Y -- x=%d -- xMat %d yMat %d, localDimX %d, localDimY %d  \n", x, xMat, yMat, ((S*)d_spaceEngineCUDA)->localDimX, ((S*)d_spaceEngineCUDA)->localDimY);
  d_model->transitionFunction(xMat+((S*)d_spaceEngineCUDA)->offsetX,yMat+((S*)d_spaceEngineCUDA)->offsetY);
}

template <class T, class S, class M>
__global__ void transitionFunctionCUDABorderY(M* d_model)
{
	// x (threadID)

	// xMat+=borderSX
	// yMat+=borderSY

	// r=x/(2*localDimX)
	// c=x%(2*localDimX)


	// if(c >= localDimX)
	// {
	// 	yMat+= localDimY-borderSY
	// 	c -= localDimX
	// }

	// xMat+=c
	// yMat+=r
    int x = blockIdx.x * blockDim.x + threadIdx.x;

    if (x >= (2*((S*)d_spaceEngineCUDA)->localDimX*((S*)d_spaceEngineCUDA)->borderSizeY ))
        return;   

	int xMat = ((S*)d_spaceEngineCUDA)->borderSizeX;
	int yMat = ((S*)d_spaceEngineCUDA)->borderSizeY;

	int r = x/(2*((S*)d_spaceEngineCUDA)->localDimX);
	int c = x%(2*((S*)d_spaceEngineCUDA)->localDimX);

	if(c >= ((S*)d_spaceEngineCUDA)->localDimX)
	{
		yMat+=((S*)d_spaceEngineCUDA)->localDimY-((S*)d_spaceEngineCUDA)->borderSizeY;
		c -= ((S*)d_spaceEngineCUDA)->localDimX;
	}

	xMat+=c;
	yMat+=r;

    d_model->transitionFunction(xMat+((S*)d_spaceEngineCUDA)->offsetX,yMat+((S*)d_spaceEngineCUDA)->offsetY);
}

template <class T, class S, class M>
__global__ void transitionFunctionCUDAInside(M* d_model)
{
    int y = blockIdx.y * blockDim.y + threadIdx.y;
    int x = blockIdx.x * blockDim.x + threadIdx.x;

    // ((S*)d_spaceEngineCUDA)->d_xCurrent = x;
    // ((S*)d_spaceEngineCUDA)->d_yCurrent = y;
    // if(x == 0 && y == 0)
    // {
    //     printf("startInnerX %d - endInnerX %d \n", ((S*)d_spaceEngineCUDA)->tI.startInnerX, ((S*)d_spaceEngineCUDA)->tI.endInnerX);
    //     printf("startInnerY %d - endInnerY %d \n", ((S*)d_spaceEngineCUDA)->tI.startInnerY, ((S*)d_spaceEngineCUDA)->tI.endInnerY);

    // }

    if (x < ((S*)d_spaceEngineCUDA)->tI.startInnerX || x >= ((S*)d_spaceEngineCUDA)->tI.endInnerX ||
        y < ((S*)d_spaceEngineCUDA)->tI.startInnerY || y >= ((S*)d_spaceEngineCUDA)->tI.endInnerY)
        return;   

// #ifdef PRECOPY
//     int i = (y)*(((Space2DMultiCUDASmart<T>*)d_spaceEngineCUDA)->dimX) + (x);
//     ((S*)d_spaceEngineCUDA)->regionNext[i] = ((S*)d_spaceEngineCUDA)->regionCurr[i];
// #endif
    // printf("lancio rank %d -- %d - %d \n",((S*)d_spaceEngineCUDA)->myrank, x, y);
    d_model->transitionFunction(x+((S*)d_spaceEngineCUDA)->offsetX,y+((S*)d_spaceEngineCUDA)->offsetY);
}

template <class T, class S, class M>
__global__ void transitionFunctionCUDA(M* d_model)
{
    int y = blockIdx.y * blockDim.y + threadIdx.y;
    int x = blockIdx.x * blockDim.x + threadIdx.x;

    // ((S*)d_spaceEngineCUDA)->d_xCurrent = x;
    // ((S*)d_spaceEngineCUDA)->d_yCurrent = y;

    if (x < ((S*)d_spaceEngineCUDA)->borderSizeX or x >= ((S*)d_spaceEngineCUDA)->localDimTotX - ((S*)d_spaceEngineCUDA)->borderSizeX or
        y < ((S*)d_spaceEngineCUDA)->borderSizeY or y >= ((S*)d_spaceEngineCUDA)->localDimTotY - ((S*)d_spaceEngineCUDA)->borderSizeY)
        return;   

// #ifdef PRECOPY
//     int i = (y)*(((Space2DMultiCUDA<T>*)d_spaceEngineCUDA)->dimX) + (x);
//     ((S*)d_spaceEngineCUDA)->regionNext[i] = ((S*)d_spaceEngineCUDA)->regionCurr[i];
// #endif
    // printf("lancio rank %d -- %d - %d \n",((S*)d_spaceEngineCUDA)->myrank, x, y);
    d_model->transitionFunction(x+((S*)d_spaceEngineCUDA)->offsetX,y+((S*)d_spaceEngineCUDA)->offsetY);
}


/*!
class for a two-dimensional CA space when the CUDA technology is adopted
*/
template <class T>
class Space2DMultiCUDASmart : public Space2D<T, Space2DMultiCUDASmart<T> >
{
public:

class ReducerImpl: public Reducer<Space2DMultiCUDASmart<T>>{
          
        public:
        
        bool resetAtEachStep;
        template<class V>
        void create(char* name, V val, void (*redCriteria)(V&,V),Space2DMultiCUDASmart<T>* space, bool resetAtEachStep){
            this->name=name;
            this->info=(void*)new RedInfo<V>(val,redCriteria);
            this->space=space;
            this->resetAtEachStep=resetAtEachStep;
            
        }

        template<class V>
        V getValue(){
            
        }

        template<class V>
        void update(int x, int y,V val){
            
            
        }

        template<class V>
        void update(V val){
            
        }

        template<class V>
        void reduce(){
            
        
        }

        char* getName(){
            return this->name;
        }

    };

  enum Direction
  {
    N,
    NE,
    E,
    SE,
    S,
    SW,
    W,
    NW
  };

  MPI_Datatype HorizontalBordDataType, VerticalBordDataType, DiagonalBordDataType;
  
  int nodeNeighs[8]; //!< contains rank numbers of neighbour nodes
  MPI_Request sendBord[8];

  int myrank, nprocs;
  int dimX; //!< x dimension of the CA space
  int dimY; //!< y dimension of the CA space
  int borderSizeX; //!< x border (halo) size  
  int borderSizeY; //!< y border (halo) size
  int localDimX; //!< x dimension for local partition (without borders)
  int localDimY; //!< y dimension for local partition (without borders)
  int nsteps; //!< number of steps
  int localDimTotX; //!< x dimension for local partition (with borders)
  int localDimTotY; //!< y dimension for local partition (with borders)
  int nNodeX; //!< number of processes along x
  int nNodeY; //!< number of processes along y
  int offsetX; //!< offset between global and local x coordinate (i.e., localX = globalX -offsetX)
  int offsetY; //!< offset between global and local y coordinate (i.e., localY = globalY -offsetY)
  bool unidimX; //!< true if nNodeX is 1
  bool unidimY; //!< true if nNodeY is 1
  int xCurrent; //!< current transiction function cell: x coordinate
  int yCurrent; //!< current transiction function cell: y coordinate
  cudaStream_t streamBorder;
  cudaStream_t streamInside;
  struct transInfo tI;
  MPI_Request requests[8];

  // int d_dimX; //!< x dimension of the CA space
  // int d_dimY; //!< y dimension of the CA space
  // int d_nsteps; //!< number of steps
  int d_xCurrent; //!< current transiction function cell: x coordinate
  int d_yCurrent; //!< current transiction function cell: y coordinate
  
  Space2D<T, Space2DMultiCUDASmart<T>>* space;//!<  the CA space
  // Model2D<T, Space2DMultiCUDASmart<T>>* model;//!<  the application model

  char* outputFileName;

  int stepCorrente;
  
  T *regionCurr; //!< read matrix
  T *regionNext; //!< write matrix

  T* d_regionCurr;
  T* d_regionNext;

  dim3 block_size;
  dim3 grid_size;

  dim3 block_size_border;
  dim3 grid_size_border;

  //__device__ Space2DMultiCUDASmart<T,M> * dev_singleton;  

  /*! \brief Builds \link nodeNeigh nodeNeigh \endlink
  */
  virtual void getNodeNeighbours();

  /*! \brief Exchanges border (halo) information with the neighbour nodes
  */
  // virtual void updateBorders();

//   void updateBorders();

  void stampa(int step);

  int getRankFromCoords(int x, int y, int npX, int npY);

  Space2DMultiCUDASmart(){}
  Space2DMultiCUDASmart(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, int numDevices, char* outputFileName);
  Space2DMultiCUDASmart(Config * config, char* contextExecution);
  void init(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, int numDevices, char* outputFileName);

  __device__ Space2DMultiCUDASmart(int rank, int dimX, int dimY, int localDimTotX, int localDimTotY, int borderSizeX, int borderSizeY, bool unidimX, bool unidimY, int nsteps, int offsetX, int offsetY, struct transInfo tI);
//   __device__ Space2DMultiCUDASmart(int dimX, int dimY, int nsteps);
  __host__ __device__ T &getCell(int x, int y);
  __host__ __device__ T &getCellTest(int x, int y);
  __host__ void copyDevToHostBorders();
  __host__ void sendBorders();
  __host__ void receiveBorders();
  __host__ void waitBorders();
  __host__ void copyHostToDevBorders();
  virtual void updateBorders();


  __device__ void setCell(int x, int y, const T &value);
  void initCell(int x, int y, const T &value);
  
  void swap(){};

  template <class M>
  void init(M* d_model){

//        cudaSetDevice(1);


        cudaMalloc((void**)&d_regionCurr, localDimTotX*localDimTotY*sizeof(T));
        int cudaDevice;
        cudaGetDevice(&cudaDevice);
        printf("rank %d, cudaDevice = %d\n", myrank, cudaDevice);
        cudaMalloc((void**)&d_regionNext, localDimTotX*localDimTotY*sizeof(T));
        cudaMemcpy(d_regionCurr, regionCurr, localDimTotX*localDimTotY*sizeof(T), cudaMemcpyHostToDevice);
        cudaMemcpy(d_regionNext, regionNext, localDimTotX*localDimTotY*sizeof(T), cudaMemcpyHostToDevice);

        allocSpaceEngineDevice<Space2DMultiCUDASmart<T>, T><<<1,1>>>(myrank, dimX, dimY, localDimTotX, localDimTotY, borderSizeX, borderSizeY, unidimX, unidimY, this->nsteps, d_regionCurr, d_regionNext, offsetX, offsetY, tI);
        cudaError_t c =  cudaGetLastError();
        if ( cudaSuccess != c )
        {       
                cout << "rank " << myrank << " allocSpaceEngineDevice cudaGetLastError " << c << endl;
                printf( "Errorssss!\n" );
                exit(0);
        }
        setSpaceModel<Space2DMultiCUDASmart<T>,M><<<1,1>>>((M*)d_model);
  }

//   template <class M>
//   void transitionFunction(M* d_model){


//         //Lancio kernel transitionFunctionCUDAInside  - stream 0
//         //Lancio kernel transitionFunctionCUDABorder  - stream 1

//         //MPI_Irecv

//         //CpyAsyndDevToHost                           - stream 1
        
//         //CudaSync                                    - stream 1

//         //MPI_ISend 

//         //MPI_Wait 
        
//         //CpyAsyndHostToDev                           - stream 1

//         //SWAP Device                                 - stream 0

//         //SWAP Host

//         //CudaSync                                    - stream all

//         MPI_Status status[8];
//         int sizeT = sizeof(T);
//         //Lancio kernel transitionFunctionCUDAInside  - stream 0
//         transitionFunctionCUDAInside<T, Space2DMultiCUDASmart<T>, M><<<grid_size, block_size, 0, streamInside>>>(d_model);
//         //Lancio kernel transitionFunctionCUDABorder  - stream 1
//         transitionFunctionCUDABorder<T, Space2DMultiCUDASmart<T>, M><<<grid_size_border, block_size_border, 0, streamBorder>>>(d_model);

//         //MPI_Irecv
//         MPI_Request requests[8];
//         if (!unidimY){
//             unsigned char* bytePointerN = (unsigned char*)&regionNext[i(borderSizeX, 0)];
//             //MPI_Recv(bytePointerR1, 1, HorizontalBordDataType, nodeNeighs[N], S+EXCHBORDTAG, MPI_COMM_WORLD, &status[N]);
//             MPI_Irecv(bytePointerN, 1, HorizontalBordDataType, nodeNeighs[N], S+EXCHBORDTAG, MPI_COMM_WORLD, &requests[N]);

//             unsigned char* bytePointerS = (unsigned char*)&regionNext[i(borderSizeX, localDimTotY - borderSizeY)];
//             //MPI_Recv(bytePointerR8, 1, HorizontalBordDataType, nodeNeighs[S], N+EXCHBORDTAG, MPI_COMM_WORLD, &status[S]);
//             MPI_Irecv(bytePointerS, 1, HorizontalBordDataType, nodeNeighs[S], N+EXCHBORDTAG, MPI_COMM_WORLD, &requests[S]);
//         }

//         if (!unidimX){
//             unsigned char* bytePointerE = (unsigned char*)&regionNext[i(localDimTotX - borderSizeX, borderSizeY)];
//             //MPI_Recv(bytePointerR3, 1, VerticalBordDataType, nodeNeighs[E], W+EXCHBORDTAG, MPI_COMM_WORLD, &status[E]);
//             MPI_Irecv(bytePointerE, 1, VerticalBordDataType, nodeNeighs[E], W+EXCHBORDTAG, MPI_COMM_WORLD, &requests[E]);

//             unsigned char* bytePointerW = (unsigned char*)&regionNext[i(0, borderSizeY)];
//             //MPI_Recv(bytePointerR6, 1, VerticalBordDataType, nodeNeighs[W], E+EXCHBORDTAG, MPI_COMM_WORLD, &status[W]);
//             MPI_Irecv(bytePointerW, 1, VerticalBordDataType, nodeNeighs[W], E+EXCHBORDTAG, MPI_COMM_WORLD, &requests[W]);
//         }

//         if (!unidimX && !unidimY){
//             //MPI_Type_vector(this->borderSizeY, this->borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &DiagonalBordDataType);
//             unsigned char* bytePointerNE = (unsigned char*)&regionNext[i(localDimTotX - borderSizeX, 0)];
//             //MPI_Recv(bytePointerR2, 1, DiagonalBordDataType, nodeNeighs[NE], SW+EXCHBORDTAG, MPI_COMM_WORLD, &status[NE]);
//             MPI_Irecv(bytePointerNE, 1, DiagonalBordDataType, nodeNeighs[NE], SW+EXCHBORDTAG, MPI_COMM_WORLD, &requests[NE]);

//             unsigned char* bytePointerSE = (unsigned char*)&regionNext[i(localDimTotX - borderSizeX, localDimTotY - borderSizeY)];
//             //MPI_Recv(bytePointerR4, 1, DiagonalBordDataType, nodeNeighs[SE], NW+EXCHBORDTAG, MPI_COMM_WORLD, &status[SE]);
//             MPI_Irecv(bytePointerSE, 1, DiagonalBordDataType, nodeNeighs[SE], NW+EXCHBORDTAG, MPI_COMM_WORLD, &requests[SE]);

//             unsigned char* bytePointerSW = (unsigned char*)&regionNext[i(0, localDimTotY - borderSizeY)];
//             //MPI_Recv(bytePointerR5, 1, DiagonalBordDataType, nodeNeighs[SW], NE+EXCHBORDTAG, MPI_COMM_WORLD, &status[SW]);
//             MPI_Irecv(bytePointerSW, 1, DiagonalBordDataType, nodeNeighs[SW], NE+EXCHBORDTAG, MPI_COMM_WORLD, &requests[SW]);

//             unsigned char* bytePointerNW = (unsigned char*)&regionNext[i(0, 0)];
//             //MPI_Recv(bytePointerR7, 1, DiagonalBordDataType, nodeNeighs[NW], SE+EXCHBORDTAG, MPI_COMM_WORLD, &status[NW]);
//             MPI_Irecv(bytePointerNW, 1, DiagonalBordDataType, nodeNeighs[NW], SE+EXCHBORDTAG, MPI_COMM_WORLD, &requests[NW]);
//         }       

//         //CpyAsyndDevToHost                           - stream 1
//         unsigned char* bytePointerN  = NULL;
//         unsigned char* bytePointerS  = NULL;
//         unsigned char* bytePointerE  = NULL;
//         unsigned char* bytePointerW  = NULL;
//         unsigned char* bytePointerNE = NULL;
//         unsigned char* bytePointerSE = NULL;
//         unsigned char* bytePointerSW = NULL;
//         unsigned char* bytePointerNW = NULL;

//         if (!unidimY){
//             bytePointerN   =(unsigned char*)&regionNext[i(borderSizeX, borderSizeY)];
//             unsigned char* d_bytePointerN =(unsigned char*)&d_regionNext[i(borderSizeX, borderSizeY)];
//             // DEVICE TO HOST MEMORY TRANSFER
// 	        cudaMemcpy2DAsync(bytePointerN, localDimTotX*sizeT, d_bytePointerN, 
//         	  localDimTotX*sizeT, localDimX*sizeT, borderSizeY, cudaMemcpyDeviceToHost, streamBorder);
           
//             bytePointerS = (unsigned char*)&regionNext[i(borderSizeX, localDimTotY - 2 * borderSizeY)];  
//             unsigned char* d_bytePointerS =(unsigned char*)&d_regionNext[i(borderSizeX, localDimTotY - 2 * borderSizeY)];

//             // DEVICE TO HOST MEMORY TRANSFER
// 	        cudaMemcpy2DAsync(bytePointerS, localDimTotX*sizeT, d_bytePointerS, 
//         	  localDimTotX*sizeT, localDimX*sizeT, borderSizeY, cudaMemcpyDeviceToHost, streamBorder);
//         }

//         if (!unidimX){
//             bytePointerE   =(unsigned char*)&regionNext[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
//             unsigned char* d_bytePointerE =(unsigned char*)&d_regionNext[i(localDimTotX - 2 * borderSizeX, borderSizeY)];

//             // DEVICE TO HOST MEMORY TRANSFER
// 	        cudaMemcpy2DAsync(bytePointerE, localDimTotX*sizeT, d_bytePointerE, 
//         	   localDimTotX*sizeT, borderSizeX*sizeT, localDimY, cudaMemcpyDeviceToHost, streamBorder);

//             bytePointerW   =(unsigned char*)&regionNext[i(borderSizeX, borderSizeY)];
//             unsigned char* d_bytePointerW =(unsigned char*)&d_regionNext[i(borderSizeX, borderSizeY)];

//             // DEVICE TO HOST MEMORY TRANSFER
// 	        cudaMemcpy2DAsync(bytePointerW, localDimTotX*sizeT, d_bytePointerW, 
//         	   localDimTotX*sizeT, borderSizeX*sizeT, localDimY, cudaMemcpyDeviceToHost, streamBorder);
//         }

//         if (!unidimX && !unidimY){

//             bytePointerNE =(unsigned char*)&regionNext[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
//             unsigned char* d_bytePointerNE =(unsigned char*)&d_regionNext[i(localDimTotX - 2 * borderSizeX, borderSizeY)];

//             // DEVICE TO HOST MEMORY TRANSFER
// 	        cudaMemcpy2DAsync(bytePointerNE, localDimTotX*sizeT, d_bytePointerNE, 
//         	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyDeviceToHost, streamBorder);

//             bytePointerSE   =(unsigned char*)&regionNext[i(localDimTotX - 2 * borderSizeX, localDimTotY - 2 * borderSizeY)];
//             unsigned char* d_bytePointerSE =(unsigned char*)&d_regionNext[i(localDimTotX - 2 * borderSizeX, localDimTotY - 2 * borderSizeY)];

//             // DEVICE TO HOST MEMORY TRANSFER
// 	        cudaMemcpy2DAsync(bytePointerSE, localDimTotX*sizeT, d_bytePointerSE, 
//         	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyDeviceToHost, streamBorder);

//             bytePointerSW   =(unsigned char*)&regionNext[i(borderSizeX, localDimTotY - 2 * borderSizeY)];
//             unsigned char* d_bytePointerSW =(unsigned char*)&d_regionNext[i(borderSizeX, localDimTotY - 2 * borderSizeY)];

//             // DEVICE TO HOST MEMORY TRANSFER
// 	        cudaMemcpy2DAsync(bytePointerSW, localDimTotX*sizeT, d_bytePointerSW, 
//         	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyDeviceToHost, streamBorder);

//             bytePointerNW =(unsigned char*)&regionNext[i(borderSizeX, borderSizeY)];
//             unsigned char* d_bytePointerNW =(unsigned char*)&d_regionNext[i(borderSizeX, borderSizeY)];

//             // DEVICE TO HOST MEMORY TRANSFER
// 	        cudaMemcpy2DAsync(bytePointerNW, localDimTotX*sizeT, d_bytePointerNW, 
//         	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyDeviceToHost, streamBorder);
//         }

//         //CudaSync                                    - stream 1
//         cudaStreamSynchronize(streamBorder);

//         //MPI_ISend
//         if (!unidimY){

//             MPI_Isend(bytePointerN, 1, HorizontalBordDataType, nodeNeighs[N], N+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[N]);
//             MPI_Request_free(&sendBord[N]);

//             MPI_Isend(bytePointerS, 1, HorizontalBordDataType, nodeNeighs[S], S+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[S]);
//             MPI_Request_free(&sendBord[S]);
//         }

//         if (!unidimX){

//             MPI_Isend(bytePointerE, 1, VerticalBordDataType, nodeNeighs[E], E+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[E]);
//             MPI_Request_free(&sendBord[E]);

//             MPI_Isend(bytePointerW, 1, VerticalBordDataType, nodeNeighs[W], W+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[W]);
//             MPI_Request_free(&sendBord[W]);

//         }

//         if (!unidimX && !unidimY){

//             MPI_Isend(bytePointerNE, 1, DiagonalBordDataType, nodeNeighs[NE], NE+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[NE]);
//             MPI_Request_free(&sendBord[NE]);

//             MPI_Isend(bytePointerSE, 1, DiagonalBordDataType, nodeNeighs[SE], SE+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[SE]);
//             MPI_Request_free(&sendBord[SE]);

//             MPI_Isend(bytePointerSW, 1, DiagonalBordDataType, nodeNeighs[SW], SW+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[SW]);
//             MPI_Request_free(&sendBord[SW]);

//             MPI_Isend(bytePointerNW, 1, DiagonalBordDataType, nodeNeighs[NW], NW+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[NW]);
//             MPI_Request_free(&sendBord[NW]);

//         }

//         //MPI_Wait
//         if (!unidimY && unidimX){
//             MPI_Request req[2];
//             req[0] = requests[N];
//             req[1] = requests[S];
//             MPI_Waitall(2, req, MPI_STATUSES_IGNORE);
//         }

//         if (!unidimX && unidimY){
//             MPI_Request req[2];
//             req[0] = requests[E];
//             req[1] = requests[W];
//             MPI_Waitall(2, req, MPI_STATUSES_IGNORE);
//         }

//         if (!unidimX && !unidimY){
//             MPI_Waitall(8, requests, status);
//         }

//         //CpyAsyndHostToDev                           - stream 2 oppure stream 1
//         if(!unidimY)
//         {
//             unsigned char* bytePointerN   = (unsigned char*)&regionNext[i(borderSizeX, 0)];
//             unsigned char* d_bytePointerN = (unsigned char*)&d_regionNext[i(borderSizeX, 0)];

//             unsigned char* bytePointerS   = (unsigned char*)&regionNext[i(borderSizeX, localDimTotY - borderSizeY)];
//             unsigned char* d_bytePointerS = (unsigned char*)&d_regionNext[i(borderSizeX, localDimTotY - borderSizeY)];

// 	        cudaMemcpy2DAsync(d_bytePointerN, localDimTotX*sizeT, bytePointerN, 
//         	   localDimTotX*sizeT, localDimX*sizeT, this->borderSizeY, cudaMemcpyHostToDevice, streamBorder);

// 	        cudaMemcpy2DAsync(d_bytePointerS, localDimTotX*sizeT, bytePointerS, 
//         	   localDimTotX*sizeT, localDimX*sizeT, this->borderSizeY, cudaMemcpyHostToDevice, streamBorder);
//         }

//         if(!unidimX)
//         {
//             unsigned char* bytePointerE   = (unsigned char*)&regionNext[i(localDimTotX - borderSizeX, borderSizeY)];
//             unsigned char* d_bytePointerE = (unsigned char*)&d_regionNext[i(localDimTotX - borderSizeX, borderSizeY)];        
//             unsigned char* bytePointerW   = (unsigned char*)&regionNext[i(0, borderSizeY)];
//             unsigned char* d_bytePointerW = (unsigned char*)&d_regionNext[i(0, borderSizeY)];

// 	        cudaMemcpy2DAsync(d_bytePointerE, localDimTotX*sizeT, bytePointerE, 
//         	   localDimTotX*sizeT, this->borderSizeX*sizeT, localDimY, cudaMemcpyHostToDevice, streamBorder);

// 	        cudaMemcpy2DAsync(d_bytePointerW, localDimTotX*sizeT, bytePointerW, 
//         	   localDimTotX*sizeT, this->borderSizeX*sizeT, localDimY, cudaMemcpyHostToDevice, streamBorder);
//         }

//         if (!unidimX && !unidimY)
//         {

//             unsigned char* bytePointerNE = (unsigned char*)&regionNext[i(localDimTotX - borderSizeX, 0)];
//             unsigned char* d_bytePointerNE = (unsigned char*)&d_regionNext[i(localDimTotX - borderSizeX, 0)];

//             unsigned char* bytePointerSE = (unsigned char*)&regionNext[i(localDimTotX - borderSizeX, localDimTotY - borderSizeY)];
//             unsigned char* d_bytePointerSE = (unsigned char*)&d_regionNext[i(localDimTotX - borderSizeX, localDimTotY - borderSizeY)];

//             unsigned char* bytePointerSW = (unsigned char*)&regionNext[i(0, localDimTotY - borderSizeY)];
//             unsigned char* d_bytePointerSW = (unsigned char*)&d_regionNext[i(0, localDimTotY - borderSizeY)];

//             unsigned char* bytePointerNW = (unsigned char*)&regionNext[i(0, 0)];
//             unsigned char* d_bytePointerNW = (unsigned char*)&d_regionNext[i(0, 0)];

// 	        cudaMemcpy2DAsync(d_bytePointerNE, localDimTotX*sizeT, bytePointerNE, 
//         	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyHostToDevice, streamBorder);

// 	        cudaMemcpy2DAsync(d_bytePointerSE, localDimTotX*sizeT, bytePointerSE, 
//         	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyHostToDevice, streamBorder);

// 	        cudaMemcpy2DAsync(d_bytePointerSW, localDimTotX*sizeT, bytePointerSW, 
//         	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyHostToDevice, streamBorder);

// 	        cudaMemcpy2DAsync(d_bytePointerNW, localDimTotX*sizeT, bytePointerNW, 
//         	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyHostToDevice, streamBorder);
//         }

//         cudaDeviceSynchronize();

//         //SWAP Device                                 - stream 0
//         swapDevice<T, M, Space2DMultiCUDASmart<T>><<<1, 1, 0, streamInside>>>();

//         //SWAP Host
//         T* tmp = d_regionNext;
//         d_regionNext = d_regionCurr;
//         d_regionCurr = tmp;

//         //CudaSync                                    - stream all
//         cudaDeviceSynchronize();


// 		// updateBorders();

// 		// if(!unidimX)
// 		// 	transitionFunctionCUDABorderX<T, Space2DMultiCUDASmart<T>, M><<<grid_size_border, block_size_border, streamBorder>>>(d_model);

// 		// if(!unidimY)
// 		// 	transitionFunctionCUDABorderY<T, Space2DMultiCUDASmart<T>, M><<<grid_size_border, block_size_border, streamBorder>>>(d_model);

//         // transitionFunctionCUDAInside<T, Space2DMultiCUDASmart<T>, M><<<grid_size,block_size, streamInside>>>(d_model);

//         // cudaDeviceSynchronize();

//         // swapDevice<T, M, Space2DMultiCUDASmart<T>><<<1, 1>>>();

//         // T* tmp = d_regionNext;
//         // d_regionNext = d_regionCurr;
//         // d_regionCurr = tmp;
//   }

  template <class M>
  void transitionFunction(M* d_model, int step){

        //MPI_Irecv

        //Lancio kernel transitionFunctionCUDAInside  - stream 0

        //CpyAsyndDevToHost                           - stream 1

        //CudaSync                                    - stream 1

        //MPI_ISend 

        //MPI_Wait 

        //CpyAsyndHostToDev                           - stream 1

        //Lancio kernel transitionFunctionCUDABorder  - stream 1
        
        //CudaSync                                    - stream all               

        //SWAP Device                                 - stream 0

        //SWAP Host

        //CudaSync                                    - stream all


        //-------------------------------------------------

        MPI_Status status[8];
        int sizeT = sizeof(T);
       
        //MPI_Irecv
        receiveBorders();

        //Lancio kernel transitionFunctionCUDAInside  - stream 0
        transitionFunctionCUDAInside<T, Space2DMultiCUDASmart<T>, M><<<grid_size, block_size, 0, streamInside>>>(d_model);

        //CpyAsyndDevToHost                           - stream 1
        copyDevToHostBorders();

        //CudaSync                                    - stream 1
        cudaStreamSynchronize(streamBorder);

        //MPI_ISend 
        sendBorders();
  
        //MPI_Wait 
        waitBorders();

        //CpyAsyndHostToDev                           - stream 1
        copyHostToDevBorders();

        //Lancio kernel transitionFunctionCUDABorder  - stream 1
        transitionFunctionCUDABorder<T, Space2DMultiCUDASmart<T>, M><<<grid_size_border, block_size_border, 0, streamBorder>>>(d_model);
  
        //CudaSync                                    - stream all               
        // cudaStreamSynchronize(streamInside);
        cudaStreamSynchronize(streamBorder);

        //SWAP Device                                 - stream 0
        swapDevice<T, M, Space2DMultiCUDASmart<T>><<<1, 1, 0, streamInside>>>();
        //cudaStreamSynchronize(streamInside);
        cudaStreamSynchronize(streamInside);

    if(step == nsteps-1)
      stampa(step);
#ifndef NOOUTPUT
    if(this->visualize())
    	stampa(step);
#endif

        //SWAP Host
        T* tmp = d_regionNext;
        d_regionNext = d_regionCurr;
        d_regionCurr = tmp;

 



        //CudaSync                                    - stream all
        // cudaStreamSynchronize(streamBorder);

        //----------------------------------------------------
        // copyDevToHostBorders();
        // sendBorders();
        // receiveBorders();
        // waitBorders();
        // copyHostToDevBorders();
        // cudaDeviceSynchronize();

//         receiveBorders();
//         transitionFunctionCUDAInside<T, Space2DMultiCUDASmart<T>, M><<<grid_size, block_size, 0, streamInside>>>(d_model);

//         copyDevToHostBorders();
//         cudaStreamSynchronize(streamBorder);
//         sendBorders();
//         waitBorders();


//         copyHostToDevBorders();
//         cudaStreamSynchronize(streamInside);
//         cudaStreamSynchronize(streamBorder);
//         // updateBorders();

// //     if(step == nsteps-1)
// //       stampa(step);
// // #ifndef NOOUTPUT
// //     if(this->visualize())
// //     	stampa(step);
// // #endif

//     if(step == nsteps-1)
//       stampa(step);
// #ifndef NOOUTPUT
//     if(this->visualize())
//     	stampa(step);
// #endif
//         // //Lancio kernel transitionFunctionCUDAInside  - stream 0
//         transitionFunctionCUDABorder<T, Space2DMultiCUDASmart<T>, M><<<grid_size_border, block_size_border, 0, streamBorder>>>(d_model);
//         cudaError_t c =  cudaGetLastError();
//         if ( cudaSuccess != c )
//         {       
//                 cout << "transitionFunctionCUDABorder cudaGetLastError " << c << endl;
//                 printf( "Errorssss!\n" );
//                 exit(0);
//         }
//         // transitionFunctionCUDA<T, Space2DMultiCUDASmart<T>, M><<<grid_size,block_size>>>(d_model);
//         // cudaStreamSynchronize(streamBorder);

//         swapDevice<T, M, Space2DMultiCUDASmart<T>><<<1, 1, 0, streamBorder>>>();

//         T* tmp = d_regionNext;
//         d_regionNext = d_regionCurr;
//         d_regionCurr = tmp;

//         cudaStreamSynchronize(streamBorder);
 
  }

  void startStep(int step){




  }
 
  __host__ __device__ int getStepCorrente();
  __host__ __device__ void setStepCorrente(int step);

  __device__ void setXYCurrent(int x, int y){
      d_xCurrent = x;
      d_yCurrent = y;
  }

  void setSpace(Space2D<T,Space2DMultiCUDASmart<T> > *space)
  {
      this->space = space;
      spaceEngineCUDA = space;
      
  }

  

  // void setModel(Model2D<T,Space2DMultiCUDASmart<T>> *model)
  // {
  //     this->model = model;
  // }

  void setNsteps(int nsteps){
      this->nsteps = nsteps;
  }
  
  void copyCurrToNext(){}

  __host__ __device__ RangeCoord getRange();
  __host__ __device__ RangeCoord getDimension();
  ~Space2DMultiCUDASmart();
};


}


#endif