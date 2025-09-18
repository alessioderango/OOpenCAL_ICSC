#ifndef Space2DMultiCUDA_H
#define Space2DMultiCUDA_H

#include <iostream>
#include <stdlib.h>
#include <cuda.h>
#include <cuda_runtime.h>
#include "../Space2D.h"
#include "../Engine2D.h"
#include "../Element.h"
#include <mpi.h>
#define EXCHBORDTAG 200

namespace multicuda2D
{
//#define PRECOPY
#define i(x, y) ((y)*(localDimTotX) + (x))//|< macro for converting 2D coordinates in the index of the space array
//#define di(x, y) ((y)*(((Space2DMultiCUDA<T,M>*)d_spaceEngineCUDA)->dimX) + (x))//|< macro for converting 2D coordinates in the index of the space array
#define getToroidal(index, size) (   (index)<0?((size)+(index)):( (index)>((size)-1)?((index)-(size)):(index) )   )

void* spaceEngineCUDA;
__device__ void* d_spaceEngineCUDA;
__device__ void* d_reducers;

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

template <class V, class S,class R, class I>
__global__ void setGlobalValue(V val, char* name, bool resetAtEachStep){
    ((I*)(((R*)(((ReduceMap<S>*)d_reducers)->get(name)))->info))->globalValue=val;
    ((I*)(((R*)(((ReduceMap<S>*)d_reducers)->get(name)))->info))->localValue=((I*)(((R*)(((ReduceMap<S>*)d_reducers)->get(name)))->info))->neutralValue;    
}

template <class S, class T>
__global__ void allocSpaceEngineDevice(int rank, int dimX, int dimY, int localDimTotX, int localDimTotY, int borderSizeX, int borderSizeY, bool unidimX, bool unidimY, int nsteps, T* _regionCurr, T* _regionNext, int offsetX, int offsetY)
{

    printf("rank %d, localDimTotX %d, localDimTotY %d, borderSizeX %d, borderSizeY %d, unidimX %d, unidimY %d, nsteps %d \n", rank, localDimTotX, localDimTotY, borderSizeX, borderSizeY, unidimX, unidimY, nsteps);

    d_spaceEngineCUDA = new S(rank, dimX, dimY, localDimTotX, localDimTotY, borderSizeX, borderSizeY, unidimX, unidimY, nsteps, offsetX, offsetY);
    ((S*)d_spaceEngineCUDA)->regionCurr = _regionCurr;
    ((S*)d_spaceEngineCUDA)->regionNext = _regionNext;

    ((S*)d_spaceEngineCUDA)->reducers=(ReduceMap<S>*)d_reducers;
    ((S*)d_spaceEngineCUDA)->reducers->setSpace((S*)d_spaceEngineCUDA);
    printf("allocSpaceEngineDevice d_spaceEngineCUDA %p \n", d_spaceEngineCUDA);
    printf("allocato d_spaceEngineCUDA\n");

}


template <class S, class T, class V, class R, class F, class I>
__global__ void allocReducer(char* name, V val, bool resetAtEachStep, V* resXBlock){
    // printf("allocReducer name=%s\n",name);
    if (d_reducers==NULL){
        d_reducers=new ReduceMap<S>();
    }
    R* r= new R();
    ((ReduceMap<S>*)d_reducers)->add(name, r);
    // printf("allocReducer name dopo add =%s\n",name);
    // printf("reducer %p \n",(R*)((ReduceMap<S>*)d_reducers)->get(name));
    // printf("reducer name %s \n",((R*)(((ReduceMap<S>*)d_reducers)->get(name)))->template getName<V,F>(name, val, resetAtEachStep));
    ((R*)(((ReduceMap<S>*)d_reducers)->get(name)))->template create<V,F>(name, val, resetAtEachStep);
    ((I*)(((R*)(((ReduceMap<S>*)d_reducers)->get(name)))->info))->resXBlock=resXBlock;
    // d_globalValue[0]=&((I*)(((R*)(((ReduceMap<S>*)d_reducers)->get(name)))->info))->globalValue;
    
    printf("DOPO create del reducer lato device\n");
    
    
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


template <class T, class S, class M>
__global__ void reducerUpdateCUDA(M* d_model)
{
    
    int i = blockIdx.x * blockDim.x + threadIdx.x;
   
    int y = i/((S*)d_spaceEngineCUDA)->localDimTotX;    
    int x = i-y*((S*)d_spaceEngineCUDA)->localDimTotX;
    
    T* cell;

    if (x >= ((S*)d_spaceEngineCUDA)->borderSizeX && x < ((S*)d_spaceEngineCUDA)->localDimTotX - ((S*)d_spaceEngineCUDA)->borderSizeX &&
        y >= ((S*)d_spaceEngineCUDA)->borderSizeY && y < ((S*)d_spaceEngineCUDA)->localDimTotY - ((S*)d_spaceEngineCUDA)->borderSizeY){
        cell=&((S*)d_spaceEngineCUDA)->getCell(x+((S*)d_spaceEngineCUDA)->offsetX,y+((S*)d_spaceEngineCUDA)->offsetY);
    } else{
        cell=&((S*)d_spaceEngineCUDA)->getCell(((S*)d_spaceEngineCUDA)->offsetX,((S*)d_spaceEngineCUDA)->offsetY);
    }
   
    d_model->reducerUpdate(x,y,*cell);
    
}

/*!
class for a two-dimensional CA space when the CUDA technology is adopted
*/
template <class T>
class Space2DMultiCUDA : public Space2D<T, Space2DMultiCUDA<T> >
{
public:

    template <class V>
    class RedInfoCUDA:public RedInfo<V>{
        public:
            V* resXBlock;
            V* d_resXBlock;
            
            // OPENCALF RedInfoCUDA(V neutralValue, redFuncType<V>* redCriteria, V* resXBlock,V* d_resXBlock, V**d_globalValue):RedInfo<V>(neutralValue,redCriteria){
            //     this->resXBlock=resXBlock;
            //     this->d_resXBlock=d_resXBlock;
            //     this->d_globalValue=d_globalValue;
            // }
            OPENCALF RedInfoCUDA(V neutralValue, redFuncType<V>* redCriteria):RedInfo<V>(neutralValue,redCriteria){
                this->resXBlock=NULL;
                this->d_resXBlock=NULL;
                
            }
    };
    class ReducerImpl: public Reducer<Space2DMultiCUDA<T>>{
          
        public:
        Space2DMultiCUDA<T>* space;
        bool resetAtEachStep;
        int rank, size;
        
        template<class V, class F>
        OPENCALF void create(char* name, V val,Space2DMultiCUDA<T>* space, bool resetAtEachStep){
            this->name=name;
            F* f = new F();
            this->info=(void*)new RedInfoCUDA<V>(val,f);
            this->space=space;
            this->resetAtEachStep=resetAtEachStep;
            MPI_Comm_rank(MPI_COMM_WORLD, &rank);
            MPI_Comm_size(MPI_COMM_WORLD, &size);
            
        }

        template<class V, class F>
        OPENCALF void create(char* name, V val, bool resetAtEachStep){
            this->name=name;
            F* f = new F();
            RedInfo<V>* r =new RedInfo<V>(val, new F());
            // RedInfo<V>* r=(RedInfo<V>*)malloc(sizeof(RedInfo<V>));
            // r->init(val,f);
            printf("redInfo in create %p\n",r);
            printf("f in create %p\n",f);
            this->info=(void*)r;
            this->resetAtEachStep=resetAtEachStep;
            
        }

        OPENCALF void setSpace(Space2DMultiCUDA<T>* space){
            this->space=space;
        }

        template<class V>
        OPENCALF V getValue(){
            return ((RedInfo<V>*)(this->info))->globalValue;
        }

        template<class V>
        OPENCALF void update(int x, int y,V val){
              int minX = space->offsetX+space->borderSizeX;
              int minY = space->offsetY+space->borderSizeY;
              int supX = minX+space->localDimX;
              int supY = minY+space->localDimY;
            
              if (x>=minX && x<supX && y>=minY && y<supY){
                ((RedInfo<V>*)this->info)->redCriteria->update(((RedInfo<V>*)this->info)->localValue,val);
                ((RedInfo<V>*)this->info)->redCriteria->update(((RedInfo<V>*)this->info)->globalValue,val);
              }
            
            
        }

        template<class V>
        __device__ void update(V val, bool cond){
            extern __shared__ int sharedData[];
            // if (threadIdx.x==0)
            //     printf("Block=%d threadIdx.x=%d inizio\n",blockIdx.x,threadIdx.x);
            int i = blockIdx.x * blockDim.x + threadIdx.x;
            int y = i/((Space2DMultiCUDA*)d_spaceEngineCUDA)->localDimTotX;    
            int x = i-y*((Space2DMultiCUDA*)d_spaceEngineCUDA)->localDimTotX;
            cond=cond && (x >= ((Space2DMultiCUDA*)d_spaceEngineCUDA)->borderSizeX && x < ((Space2DMultiCUDA*)d_spaceEngineCUDA)->localDimTotX - ((Space2DMultiCUDA*)d_spaceEngineCUDA)->borderSizeX &&
            y >= ((Space2DMultiCUDA*)d_spaceEngineCUDA)->borderSizeY && y < ((Space2DMultiCUDA*)d_spaceEngineCUDA)->localDimTotY - ((Space2DMultiCUDA*)d_spaceEngineCUDA)->borderSizeY);

            // if ( (x >= 0 && x < ((Space2DMultiCUDA*)d_spaceEngineCUDA)->dimX && y >= 0 && y < ((Space2DMultiCUDA*)d_spaceEngineCUDA)->dimY))
            //     printf("Block=%d threadIdx.x=%d cond=%d prima di copia\n",blockIdx.x,threadIdx.x,cond);
            sharedData[threadIdx.x]=cond?val:((RedInfo<V>*)this->info)->neutralValue;
            __syncthreads();
            // ((RedInfo<V>*)this->info)->redCriteria->update(((RedInfo<V>*)this->info)->localValue,val);
            for (int s = blockDim.x / 2; s > 0; s /= 2) {
                
                if (threadIdx.x < s) {
                    ((RedInfo<V>*)this->info)->redCriteria->update(sharedData[threadIdx.x],sharedData[threadIdx.x + s]);
                    
                }
                __syncthreads();
            }
            // if (threadIdx.x==0)
            //     printf("Block=%d threadIdx.x=%d res=%d\n",blockIdx.x,threadIdx.x,sharedData[0]);
            ((RedInfoCUDA<V>*)this->info)->resXBlock[blockIdx.x]=sharedData[0];
            __syncthreads();    
        }
        
        template<class V>
        __host__ void reduce(){
            // printf("prima reduce \n");
            V sendValue=((RedInfo<V>*)this->info)->neutralValue;
            // copy back results of the reducer by blocks
            cudaMemcpy(((RedInfoCUDA<V>*)this->info)->resXBlock,((RedInfoCUDA<V>*)this->info)->d_resXBlock, space->grid_size_red.x*sizeof(V), cudaMemcpyDeviceToHost);
            
            
            for(int i=0;i<space->grid_size_red.x;i++){
                // printf("%s blocco %d = %d\n",this->name,i,((RedInfoCUDA<V>*)this->info)->resXBlock[i]);
                ((RedInfo<V>*)this->info)->redCriteria->update(sendValue, ((RedInfoCUDA<V>*)this->info)->resXBlock[i]);
            }
            
            // cudaMemcpy(((RedInfoCUDA<V>*)this->info)->d_globalValue,&((RedInfoCUDA<V>*)this->info)->globalValue,sizeof(V),cudaMemcpyHostToDevice);
            char* name = this->getName();
            char* devString;
            cudaMalloc((void**)&devString, strlen(name) + 1); // +1 per il terminatore nullo
            cudaMemcpy(devString, name, strlen(name) + 1, cudaMemcpyHostToDevice);
            

            
            // printf("dopo reduce \n");
            if (this->space->getStepCorrente()==-1)
                sendValue=((RedInfoCUDA<V>*)this->info)->globalValue;
            
            V redValue=sendValue;
            

            
            // printf("reduction, node %d value=%d\n",rank,sendValue);
            for (int i = 0; i < size; i++){
                int sizeT=sizeof(V);
                V val;
                
                if (i!=rank){
                    MPI_Request req;
                    MPI_Status stat;
                    //printf("invio: %d da rank %d a rank %d\n",(int)((RedInfo<V>*)this->info)->localValue,rank,i);
                    MPI_Isend((char*)&(sendValue),sizeT,MPI_BYTE,i,69,MPI_COMM_WORLD,&req);
                    MPI_Recv((char*)&val,sizeT,MPI_BYTE,i,69,MPI_COMM_WORLD,&stat);
                    //printf("ricevuto: %d da rank %d\n",(int)val,rank);
                    MPI_Wait(&req,&stat);
                    ((RedInfo<V>*)this->info)->redCriteria->update(redValue,val);
                    
                }
                
            }
            // printf("reduction, node %d redvalue=%d\n",rank,redValue);
            if (resetAtEachStep)
                ((RedInfoCUDA<V>*)this->info)->globalValue=((RedInfo<V>*)this->info)->neutralValue;
            if (this->space->getStepCorrente()==-1)
                ((RedInfoCUDA<V>*)this->info)->globalValue=redValue;
            else
                ((RedInfo<V>*)this->info)->redCriteria->update(((RedInfoCUDA<V>*)this->info)->globalValue,redValue);
            
            ((RedInfo<V>*)this->info)->localValue=((RedInfo<V>*)this->info)->neutralValue;  
            setGlobalValue<V,Space2DMultiCUDA,Space2DMultiCUDA::ReducerImpl,RedInfoCUDA<V>><<<1,1>>>(((RedInfoCUDA<V>*)this->info)->globalValue, devString,resetAtEachStep);
        
        }

        
        OPENCALF char* getName(){
            // F* f = new F();
            // RedInfo<V>* p=new RedInfo<V>(val,f);
            // // new F();
            // printf("figlio, value=%d bool=%d name=%s p=%p\n",val,b,name,p);
            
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


  // int d_dimX; //!< x dimension of the CA space
  // int d_dimY; //!< y dimension of the CA space
  // int d_nsteps; //!< number of steps
  int d_xCurrent; //!< current transiction function cell: x coordinate
  int d_yCurrent; //!< current transiction function cell: y coordinate
  
  Space2D<T, Space2DMultiCUDA<T>>* space;//!<  the CA space
  // Model2D<T, Space2DMultiCUDA<T>>* model;//!<  the application model

  char* outputFileName;

  int stepCorrente;
  
  T *regionCurr; //!< read matrix
  T *regionNext; //!< write matrix

  T* d_regionCurr;
  T* d_regionNext;

  dim3 block_size;
  dim3 grid_size;
  dim3 block_size_red;
  dim3 grid_size_red;

  //__device__ Space2DMultiCUDA<T,M> * dev_singleton;  

  /*! \brief Builds \link nodeNeigh nodeNeigh \endlink
  */
  virtual void getNodeNeighbours();

  /*! \brief Exchanges border (halo) information with the neighbour nodes
  */
  virtual void updateBorders();

//   void updateBorders();

  void stampa(int step);

  int getRankFromCoords(int x, int y, int npX, int npY);

  Space2DMultiCUDA(){}
  Space2DMultiCUDA(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, int numDevices, char* outputFileName);
  Space2DMultiCUDA(Config * config, char* contextExecution);
  void init(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, int numDevices,char* outputFileName);
  __device__ Space2DMultiCUDA(int rank, int dimX, int dimY, int localDimTotX, int localDimTotY, int borderSizeX, int borderSizeY, bool unidimX, bool unidimY, int nsteps, int offsetX, int offsetY);
//   __device__ Space2DMultiCUDA(int dimX, int dimY, int nsteps);
  __host__ __device__ T &getCell(int x, int y);
  __host__ __device__ T &getCellTest(int x, int y);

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

        allocSpaceEngineDevice<Space2DMultiCUDA<T>, T><<<1,1>>>(myrank, dimX, dimY, localDimTotX, localDimTotY, borderSizeX, borderSizeY, unidimX, unidimY, this->nsteps, d_regionCurr, d_regionNext, offsetX, offsetY);
        cudaError_t c =  cudaGetLastError();
        if ( cudaSuccess != c )
        {       
                cout << "rank " << myrank << " allocSpaceEngineDevice cudaGetLastError " << c << endl;
                printf( "Errorssss!\n" );
                exit(0);
        }
        setSpaceModel<Space2DMultiCUDA<T>,M><<<1,1>>>((M*)d_model);
  }

  template <class M>
  void transitionFunction(M* d_model){

        transitionFunctionCUDA<T, Space2DMultiCUDA<T>, M><<<grid_size,block_size>>>(d_model);
        reducerUpdateCUDA<T, Space2DMultiCUDA<T>, M><<<grid_size_red,block_size_red>>>(d_model);
        

        swapDevice<T, M, Space2DMultiCUDA<T>><<<1, 1>>>();
        cudaDeviceSynchronize();

        T* tmp = d_regionNext;
        d_regionNext = d_regionCurr;
        d_regionCurr = tmp;

        tmp = regionNext;
        regionNext = regionCurr;
        regionCurr = tmp;
  }

  void startStep(int step){


    updateBorders();

    if(step == nsteps-1)
      stampa(step);
#ifndef NOOUTPUT
    if(this->visualize())
    	stampa(step);
#endif

  }
 
  __host__ __device__ int getStepCorrente();
  __host__ __device__ void setStepCorrente(int step);

  __device__ void setXYCurrent(int x, int y){
      d_xCurrent = x;
      d_yCurrent = y;
  }

  void setSpace(Space2D<T,Space2DMultiCUDA<T> > *space)
  {
      this->space = space;
      spaceEngineCUDA = space;
      
  }

  template <class V, class F>
    void createReducer(char* name, V val, bool resetAtEachStep){
        //Host
        
        this->reducers->add(name,new Space2DMultiCUDA<T>::ReducerImpl());
        
        ((Space2DMultiCUDA<T>::ReducerImpl*)this->reducers->get(name))->template create<V,F>(name, val,this, resetAtEachStep);
        Space2DMultiCUDA<T>::RedInfoCUDA<V>* info = ((Space2DMultiCUDA<T>::RedInfoCUDA<V>*)(((Space2DMultiCUDA<T>::ReducerImpl*)this->reducers->get(name))->info));
        printf( "start createReducer! grid_size=%d, info=%p\n", this->grid_size_red.x, info );
        info->resXBlock=new V[this->grid_size_red.x];
        printf( "start2 createReducer! grid_size=%d\n", this->grid_size_red.x );
        cudaMalloc(&(info->d_resXBlock), (this->grid_size_red.x)*sizeof(V));
        
        //Device
        char* devString;
        cudaMalloc((void**)&devString, strlen(name) + 1); // +1 per il terminatore nullo
        cudaMemcpy(devString, name, strlen(name) + 1, cudaMemcpyHostToDevice);
        
        allocReducer<Space2DMultiCUDA<T>,T, V,Space2DMultiCUDA<T>::ReducerImpl, F, Space2DMultiCUDA<T>::RedInfoCUDA<V>><<<1,1>>>(devString,val,resetAtEachStep,info->d_resXBlock);
        cudaDeviceSynchronize();
        
        cudaError_t c =  cudaGetLastError();
        if ( cudaSuccess != c )
        {       
            cout << "allocReducer cudaGetLastError " << c << endl;
            printf( "Errorssss!\n" );
        }
        printf( "Done createReducer!\n" );
        
        
    }


  // void setModel(Model2D<T,Space2DMultiCUDA<T>> *model)
  // {
  //     this->model = model;
  // }

  void setNsteps(int nsteps){
      this->nsteps = nsteps;
  }
  
  void copyCurrToNext(){}

  __host__ __device__ RangeCoord getRange();
  __host__ __device__ RangeCoord getDimension();
  ~Space2DMultiCUDA();
};
}


#endif
