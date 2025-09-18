#ifndef SPACE2DMPI_H
#define SPACE2DMPI_H

#include <iostream>
#include <mpi.h>
#include <stdlib.h>
#include "../Reducer.h"
#include "../Space2D.h"
#include "../Element.h"


//#include "../HDF5/HDF5.h"

#define PRECOPY
#define i(x, y) ((y)*(this->localDimTotX) + (x))//|< macro for converting 2D coordinates in the index of the space array
#define getToroidal(index, size) (   (index)<0?((size)+(index)):( (index)>((size)-1)?((index)-(size)):(index) )   )
#define EXCHBORDTAG 200
/*!
class for a two-dimensional CA space when the MPI technology is adopted
*/
template <class T>
class Space2DMpi : public Space2D<T, Space2DMpi<T>>
{
  public:
  class ReducerImpl: public Reducer<Space2DMpi<T>>{
          
      public:
      int rank, size;
      Space2DMpi<T>* space;
      bool resetAtEachStep;
      template<class V, class F>
      void create(char* name, V val,Space2DMpi<T>* space, bool resetAtEachStep){
          this->name=name;
          this->info=(void*)new RedInfo<V>(val,new F());
          this->space=space;
          this->resetAtEachStep=resetAtEachStep;
          MPI_Comm_rank(MPI_COMM_WORLD, &rank);
          MPI_Comm_size(MPI_COMM_WORLD, &size);
      }

      template<class V>
      V getValue(){
          return ((RedInfo<V>*)this->info)->globalValue;
      }

      template<class V>
      void update(int x, int y,V val){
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
      void update(V val, bool cond){
          if (cond)
            ((RedInfo<V>*)this->info)->redCriteria->update(((RedInfo<V>*)this->info)->localValue,val);
      }

      template<class V>
      void reduce(){
          V sendValue=((RedInfo<V>*)this->info)->localValue;
          ((RedInfo<V>*)this->info)->globalValue=sendValue;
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
                  ((RedInfo<V>*)this->info)->redCriteria->update(((RedInfo<V>*)this->info)->globalValue,val);
                  
              }
              
          }
          //((RedInfo<V>*)this->info)->readValue=((RedInfo<V>*)this->info)->writeValue;
          // if (((RedInfo<V>*)this->info)->resetReducer) 
          //     ((RedInfo<V>*)this->info)->resetReducer(((RedInfo<V>*)this->info)->writeValue);
          if (resetAtEachStep)      
              ((RedInfo<V>*)this->info)->localValue=((RedInfo<V>*)this->info)->neutralValue;  
      
      }

      char* getName(){
          return this->name;
      }

  };


protected:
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
  //const char *dir[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};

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

  char* outputFileName;

  int stepCorrente;
  
  T *regionCurr; //!< read matrix

  T *regionNext; //!< write matrix

  // ReducerMPI<Space2DMpi<T>>* reducer=NULL;

  /*! \brief Builds \link nodeNeigh nodeNeigh \endlink
  */
  virtual void getNodeNeighbours();

  /*! \brief Exchanges border (halo) information with the neighbour nodes
  */
  virtual void updateBorders();
  
  //da togliere!!!
 void stampa(int step);
 
 //HDF5<T>* hdf5;

  int getRankFromCoords(int x, int y, int npX, int npY);

public:
  void init(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, char* outputFileName);

  Space2DMpi(){}
  Space2DMpi(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, char* outputFileName);
  Space2DMpi(Config * config, char* contextExecution);
  T &getCell(int x, int y);
  void setCell(int x, int y, const T &value);
  void initCell(int x, int y, const T &value);
  
  void swap();
  void copyCurrToNext();


  template <class V, class F>
  void createReducer(char* name, V val, bool resetAtEachStep){
    this->reducers->add(name,new Space2DMpi<T>::ReducerImpl());
    ((Space2DMpi<T>::ReducerImpl*)this->reducers->get(name))->template create<V,F>(name, val,this, resetAtEachStep);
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
 
  int getStepCorrente();
  void setStepCorrente(int step);

  //cacciare!!
  int getMyrank(){
    return myrank;
  }

  void setXYCurrent(int x, int y){
      xCurrent = x;
      yCurrent = y;
  }
 
  RangeCoord getRange();
  RangeCoord getDimension();
  ~Space2DMpi();
};

#endif
