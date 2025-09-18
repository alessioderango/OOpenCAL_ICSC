#ifndef SPACE2DCUDA_H
#define SPACE2DCUDA_H

#include <iostream>
#include <stdlib.h>
#include <cuda.h>
#include <cuda_runtime.h>
#include "../Space2D.h"
#include "../Engine2D.h"
#include "../Element.h"
// #include "util.cu"

namespace cuda2D
{

//#define PRECOPY
#define i(x, y) ((y)*(dimX) + (x))//|< macro for converting 2D coordinates in the index of the space array
//#define di(x, y) ((y)*(((Space2DCUDA<T,M>*)d_spaceEngineCUDA)->dimX) + (x))//|< macro for converting 2D coordinates in the index of the space array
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

  if (x < 0 or x >= ((S*)d_spaceEngineCUDA)->dimX or y < 0 or y >= ((S*)d_spaceEngineCUDA)->dimY)
        return;
    if ( x == 0 && y == 0)
    {
        ((S*)d_spaceEngineCUDA)->stepCorrente++;
        // printf("swap step = %d \n", ((S*)d_spaceEngineCUDA)->stepCorrente);
    }
#ifdef DEEPUPDATE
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
    if (resetAtEachStep)
        ((I*)(((R*)(((ReduceMap<S>*)d_reducers)->get(name)))->info))->localValue=((I*)(((R*)(((ReduceMap<S>*)d_reducers)->get(name)))->info))->neutralValue;    
}

template <class S, class T>
__global__ void allocSpaceEngineDevice(int dimX, int dimY, int nsteps, T* _regionCurr, T* _regionNext)
{

    d_spaceEngineCUDA = new S(dimX, dimY, nsteps);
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

    

    if (x < 0 or x >= ((S*)d_spaceEngineCUDA)->dimX or y < 0 or y >= ((S*)d_spaceEngineCUDA)->dimY)
        return;   

// #ifdef PRECOPY
//     int i = (y)*(((Space2DCUDA<T>*)d_spaceEngineCUDA)->dimX) + (x);
//     ((S*)d_spaceEngineCUDA)->regionNext[i] = ((S*)d_spaceEngineCUDA)->regionCurr[i];
// #endif

    d_model->transitionFunction(x,y);
}

template <class T, class S, class M>
__global__ void reducerUpdateCUDA(M* d_model)
{
    
    int i = blockIdx.x * blockDim.x + threadIdx.x;
   
    int y = i/((S*)d_spaceEngineCUDA)->dimX;    
    int x = i-y*((S*)d_spaceEngineCUDA)->dimX;

    T* cell;
    if (x >= 0 && x < ((S*)d_spaceEngineCUDA)->dimX && y >= 0 && y < ((S*)d_spaceEngineCUDA)->dimY){
        
        cell=&((S*)d_spaceEngineCUDA)->getCell(x,y);
        
    } else{
        cell=&((S*)d_spaceEngineCUDA)->getCell(0,0);
    }
   
    d_model->reducerUpdate(x,y,*cell);
    
}

/*!
class for a two-dimensional CA space when the CUDA technology is adopted
*/
template <class T>
class Space2DCUDA : public Space2D<T, Space2DCUDA<T> >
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
    class ReducerImpl: public Reducer<Space2DCUDA<T>>{
          
        public:
        Space2DCUDA<T>* space;
        bool resetAtEachStep;

        
        template<class V, class F>
        OPENCALF void create(char* name, V val,Space2DCUDA<T>* space, bool resetAtEachStep){
            this->name=name;
            F* f = new F();
            this->info=(void*)new RedInfoCUDA<V>(val,f);
            this->space=space;
            this->resetAtEachStep=resetAtEachStep;
            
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

        OPENCALF void setSpace(Space2DCUDA<T>* space){
            this->space=space;
        }

        template<class V>
        OPENCALF V getValue(){
            return ((RedInfo<V>*)(this->info))->globalValue;
        }

        template<class V>
        OPENCALF void update(int x, int y,V val){
            //   int minX = space->offsetX+space->borderSizeX;
            //   int minY = space->offsetY+space->borderSizeY;
            //   int supX = minX+space->localDimX;
            //   int supY = minY+space->localDimY;
            
            //   if (x>=minX && x<supX && y>=minY && y<supY)
                // Lock l;
                // l.lock();
                ((RedInfo<V>*)this->info)->redCriteria->update(((RedInfo<V>*)this->info)->localValue,val);
                ((RedInfo<V>*)this->info)->redCriteria->update(((RedInfo<V>*)this->info)->globalValue,val);
                // l.unlock();
            
        }

        template<class V>
        __device__ void update(V val, bool cond){
            extern __shared__ int sharedData[];
            // if (threadIdx.x==0)
            //     printf("Block=%d threadIdx.x=%d inizio\n",blockIdx.x,threadIdx.x);
            int i = blockIdx.x * blockDim.x + threadIdx.x;
            int y = i/((Space2DCUDA*)d_spaceEngineCUDA)->dimX;    
            int x = i-y*((Space2DCUDA*)d_spaceEngineCUDA)->dimX;
            cond=cond && (x >= 0 && x < ((Space2DCUDA*)d_spaceEngineCUDA)->dimX && y >= 0 && y < ((Space2DCUDA*)d_spaceEngineCUDA)->dimY);

            // if ( (x >= 0 && x < ((Space2DCUDA*)d_spaceEngineCUDA)->dimX && y >= 0 && y < ((Space2DCUDA*)d_spaceEngineCUDA)->dimY))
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
            
            // copy back results of the reducer by blocks
            cudaMemcpy(((RedInfoCUDA<V>*)this->info)->resXBlock,((RedInfoCUDA<V>*)this->info)->d_resXBlock, space->grid_size_red.x*sizeof(V), cudaMemcpyDeviceToHost);
            
            if (resetAtEachStep && this->space->getStepCorrente()!=-1)
                ((RedInfoCUDA<V>*)this->info)->globalValue=((RedInfo<V>*)this->info)->neutralValue;
                
            for(int i=0;i<space->grid_size_red.x;i++){
                // printf("%s blocco %d = %d\n",this->name,i,((RedInfoCUDA<V>*)this->info)->resXBlock[i]);
                ((RedInfo<V>*)this->info)->redCriteria->update(((RedInfoCUDA<V>*)this->info)->globalValue, ((RedInfoCUDA<V>*)this->info)->resXBlock[i]);
            }
            
            // cudaMemcpy(((RedInfoCUDA<V>*)this->info)->d_globalValue,&((RedInfoCUDA<V>*)this->info)->globalValue,sizeof(V),cudaMemcpyHostToDevice);
            char* name = this->getName();
            char* devString;
            cudaMalloc((void**)&devString, strlen(name) + 1); // +1 per il terminatore nullo
            cudaMemcpy(devString, name, strlen(name) + 1, cudaMemcpyHostToDevice);
            setGlobalValue<V,Space2DCUDA,Space2DCUDA::ReducerImpl,RedInfoCUDA<V>><<<1,1>>>(((RedInfoCUDA<V>*)this->info)->globalValue, devString,resetAtEachStep);

            ((RedInfo<V>*)this->info)->localValue=((RedInfo<V>*)this->info)->neutralValue;  
            // printf("dopo reduce \n");
        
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

    int dimX; //!< x dimension of the CA space
    int dimY; //!< y dimension of the CA space
    int nsteps; //!< number of steps

    // int d_dimX; //!< x dimension of the CA space
    // int d_dimY; //!< y dimension of the CA space
    // int d_nsteps; //!< number of steps
    int d_xCurrent; //!< current transiction function cell: x coordinate
    int d_yCurrent; //!< current transiction function cell: y coordinate

    Space2D<T, Space2DCUDA<T>>* space;//!<  the CA space
    // Model2D<T, Space2DCUDA<T>>* model;//!<  the application model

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

    //__device__ Space2DCUDA<T,M> * dev_singleton;  

    void stampa(int step);

    Space2DCUDA(){}
    Space2DCUDA(int dimX, int dimY, int nsteps, char* outputFileName);
    Space2DCUDA(Config * config, char* contextExecution);

    void init(int dimX, int dimY, int nsteps, char* outputFileName);

    __device__ Space2DCUDA(int dimX, int dimY, int nsteps);
    __host__ __device__ T &getCell(int x, int y);
    __host__ __device__ T &getCellTest(int x, int y);

    __device__ void setCell(int x, int y, const T &value);
    void initCell(int x, int y, const T &value);

    void swap(){};

    template <class M>
    void init(M* d_model){
        
        cudaMalloc((void**)&d_regionCurr, dimX*dimY*sizeof(T));
        cudaMalloc((void**)&d_regionNext, dimX*dimY*sizeof(T));

        // cudaMalloc((void**)&d_reducers, sizeof(ReduceMap<Space2DCUDA<T>>));

        cudaMemcpy(d_regionCurr, regionCurr, dimX*dimY*sizeof(T), cudaMemcpyHostToDevice);
        cudaMemcpy(d_regionNext, regionNext, dimX*dimY*sizeof(T), cudaMemcpyHostToDevice);
        
       
        allocSpaceEngineDevice<Space2DCUDA<T>, T><<<1,1>>>(dimX, dimY, this->nsteps, d_regionCurr, d_regionNext);
        cudaDeviceSynchronize();
        cudaError_t c =  cudaGetLastError();
        if ( cudaSuccess != c )
        {       
                cout << "allocSpaceEngineDevice cudaGetLastError " << c << endl;
                printf( "Errorssss!\n" );
                exit(0);
        }
        setSpaceModel<Space2DCUDA<T>,M><<<1,1>>>((M*)d_model);
        // printf("call endStep \n");
        // endStep<Space2DCUDA<T>,M><<<1,1>>>(d_model, -1);
        c =  cudaGetLastError();
        if ( cudaSuccess != c )
        {       
                cout << "endStep cudaGetLastError " << c << endl;
                printf( "Errorssss!\n" );
                exit(0);
        }
        cudaDeviceSynchronize();
        
    }

    template <class M>
    void transitionFunction(M* d_model){
        
        transitionFunctionCUDA<T, Space2DCUDA<T>, M><<<grid_size,block_size>>>(d_model);
               
        reducerUpdateCUDA<T, Space2DCUDA<T>, M><<<grid_size_red,block_size_red>>>(d_model);
        
        swapDevice<T, M, Space2DCUDA<T>><<<1, 1>>>();
        cudaDeviceSynchronize();
        
        T* tmp = d_regionNext;
        d_regionNext = d_regionCurr;
        d_regionCurr = tmp;
        
    }

    void startStep(int step){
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

    void setSpace(Space2D<T,Space2DCUDA<T> > *space)
    {
        this->space = space;
        spaceEngineCUDA = space;
        
    }


    template <class V, class F>
    void createReducer(char* name, V val, bool resetAtEachStep){
        //Host
        
        this->reducers->add(name,new Space2DCUDA<T>::ReducerImpl());
        
        ((Space2DCUDA<T>::ReducerImpl*)this->reducers->get(name))->template create<V,F>(name, val,this, resetAtEachStep);
        Space2DCUDA<T>::RedInfoCUDA<V>* info = ((Space2DCUDA<T>::RedInfoCUDA<V>*)(((Space2DCUDA<T>::ReducerImpl*)this->reducers->get(name))->info));
        printf( "start createReducer! grid_size=%d, info=%p\n", this->grid_size_red.x, info );
        info->resXBlock=new V[this->grid_size_red.x];
        printf( "start2 createReducer! grid_size=%d\n", this->grid_size_red.x );
        cudaMalloc(&(info->d_resXBlock), (this->grid_size_red.x)*sizeof(V));
        
        //Device
        char* devString;
        cudaMalloc((void**)&devString, strlen(name) + 1); // +1 per il terminatore nullo
        cudaMemcpy(devString, name, strlen(name) + 1, cudaMemcpyHostToDevice);
        
        allocReducer<Space2DCUDA<T>,T, V,Space2DCUDA<T>::ReducerImpl, F, Space2DCUDA<T>::RedInfoCUDA<V>><<<1,1>>>(devString,val,resetAtEachStep,info->d_resXBlock);
        cudaDeviceSynchronize();
        
        cudaError_t c =  cudaGetLastError();
        if ( cudaSuccess != c )
        {       
            cout << "allocReducer cudaGetLastError " << c << endl;
            printf( "Errorssss!\n" );
        }
        printf( "Done createReducer!\n" );
        
        
    }



    // void setModel(Model2D<T,Space2DCUDA<T>> *model)
    // {
    //     this->model = model;
    // }

    void setNsteps(int nsteps){
        this->nsteps = nsteps;
    }

    void copyCurrToNext(){}

    __host__ __device__ RangeCoord getRange();
    __host__ __device__ RangeCoord getDimension();
    ~Space2DCUDA();
};

}



#endif
