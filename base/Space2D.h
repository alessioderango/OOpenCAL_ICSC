#ifndef SPACE2D_H
#define SPACE2D_H
#include <iostream>
#include "Config.h"
#include "Reducer.h"
#include "util.hpp"
// #include "CUDA/util.cu"
#include <unordered_map>
using namespace std;



/*!
Class for a two-dimensional range of coordinates
*/

class RangeCoord
{
  public:
    int minX, minY, maxX, maxY;
    RangeCoord &operator=(const RangeCoord &range)
    {
        this->minX = range.minX;
        this->minY = range.minY;
        this->maxX = range.maxX;
        this->maxY = range.maxY;
        return *this;
    }
    friend ostream& operator<<(ostream& os, const RangeCoord& range){
        os << "(" << range.minX << "," << range.minY << ")-(" << range.maxX << "," << range.maxY << ")" << endl;
        return os;
    } 
};

struct Coord2D{
  int x,y;
  Coord2D(int x, int y){
    this->x=x;
    this->y=y;
  }
};

/*!
Class for managing a set of coordinates
*/
class SetCoords
{
  public:
  virtual bool hasNextCoord()=0;
  virtual Coord2D nextCoord()=0;
  virtual void reset()=0;
};

// #define __host__ 
// #define __device__  inline

#ifdef __CUDACC__
  #define OPENCALF __host__ __device__ 
#else	
  #define OPENCALF inline
#endif

/*!
Base class for a two-dimensional CA space
*/
template <class T, class S>
class Space2D
{
  public:
    char* contextExecution;
    //using NestedAA = typename S::ReducerImpl;
    ReduceMap<S>* reducers=new ReduceMap<S>();
    //Reducer<S>* reducer=NULL;
    /*! \brief Retrieves a cell
    
      \param x the X coordinate
      \param y the Y coordinate
      \return the cell (x,y)
    */
    

    OPENCALF T &getCell(int x, int y)
    {
          return ((S*)this)->S::getCell(x,y);
    }
    
    /*! \brief Changes the value of a cell
    
      \param x the X coordinate
      \param y the Y coordinate
      \param value the new value for the cell (x,y)
    */
    OPENCALF void setCell(int x, int y, const T &value)
    {
      		((S*)this)->S::setCell(x,y, value);
    }
    
    /*! \brief Sets the initial value of a cell
    
      this function must be called only in the space initialization, i.e., in the implemention of \link Model2D<T>::init init \endlink
      \param x the X coordinate
      \param y the Y coordinate
      \param value the new value for the cell (x,y)
    */
    void initCell(int x, int y, const T &value)
    {
        		((S*)this)->S::initCell(x,y, value);
    }
    
    /*! \brief Swaps the read and write matrices
    
      this function is called at the end of each step of the control loop
    */
    void swap()
    {
        ((S*)this)->S::swap();
    }

    /*! \brief Copy the write to the current matrix
    
      this function is called just before the engine starts to compute the transiction function of the cells
    */
    virtual void copyCurrToNext() = 0;
    // {
    //     ((S*)this)->S::copyCurrToNext();
    // }

    /*! \brief Contains operations that must be performed at the beginning of each step
    
      this function is called at the beginning of each step by the control loop. It can be used, for example, to exchange borders or to write the space status on a file
      \param step the step number
    */
    void startStep(int step)
    {
        ((S*)this)->S::startStep(step);
    }

    /*! \brief Returns the cells upon which the transition function has to be called by the control loop
    
      this function is useful for optimizing the call of the transition function upon the space cells. On the basis of the specific computing paradigm and parallelization strategy,
      often only a subset of the space cells are involved in executing the transition function. For this reason, the heirs of this class must implement such a function in order
      to return the proper cell range to be used by the control loop in calling the transition function. For instance, when a distributed memory approach is adopted and the 
      space is partitioned in a set of regions, the getRange() implementation should return the "local" region range of coordinates. 

      \return a RangeCoord object 
    */
    OPENCALF RangeCoord getRange()
    {
        return ((S*)this)->S::getRange();
    }

    /*! \brief Returns the cell-dimensions of the space
    
      
      \return the cell-dimensions of the space 
    */
    OPENCALF RangeCoord getDimension()
    {
        return ((S*)this)->S::getDimension();
    }
    
    OPENCALF int getStepCorrente(){

        return ((S*)this)->S::getStepCorrente();

    }
    OPENCALF void setStepCorrente(int step){
        ((S*)this)->S::setStepCorrente(step);
    }

    OPENCALF void setXYCurrent(int x, int y)
    {
        ((S*)this)->S::setXYCurrent(x,y);
    }

    virtual bool visualize(){return true;};

    
    template <class V, class F>
    void createReducer( char* name, V val, bool resetAtEachStep){
      ((S*)this)->template createReducer<V,F>(name,val,resetAtEachStep);
    }

    template <class V, class F>
    void createReducer( char* name, V val){
      ((S*)this)->template createReducer<V,F>(name,val,true);
    }
};

#endif
