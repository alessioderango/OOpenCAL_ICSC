#ifndef SPACE2DPTHREADS_H
#define SPACE2DPTHREADS_H

#include <iostream>
#include "../../Space2D.h"
#include "../../Element.h"

#define i(x, y) ((y)*(this->dimX) + (x))//|< macro for converting 2D coordinates in the index of the space array
#define getToroidal(index, size) (   (index)<0?((size)+(index)):( (index)>((size)-1)?((index)-(size)):(index) )   )

template <class T>
class Space2DPthreads : public Space2D<T, Space2DPthreads<T>>
{
private:
    unsigned nThreads;
    unsigned nThreadsX; //!< number of processes along x
    unsigned nThreadsY; //!< number of processes along y

    unsigned dimX; //!< x dimension of the CA space
    unsigned dimY; //!< y dimension of the CA space
    RangeCoord *threadsRange;
    unsigned nSteps; //!< number of steps
    unsigned actualStep;

    char* outputFileName;

    T *matrixCurr; //!< read matrix
    T *matrixNext; //!< write matrix

    bool original;

    /**
     * @brief
     * calculate the range where a thread has to work
    */
    void calculateThreadsRange();

public:

    class ReducerImpl: public Reducer<Space2DPthreads<T>>{
          
        public:
        
        bool resetAtEachStep;
        template<class V>
        void create(char* name, V val, void (*redCriteria)(V&,V),Space2DPthreads<T>* space, bool resetAtEachStep){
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

    Space2DPthreads(unsigned dimX, unsigned dimY, unsigned nThreadsX, unsigned nThreadsY, unsigned nsteps, char* outputFileName);
    Space2DPthreads(Config * config, char* contextExecution);
    Space2DPthreads(const Space2DPthreads<T>& space);
    ~Space2DPthreads();

    void init(unsigned dimX, unsigned dimY, unsigned nThreadsX, unsigned nThreadsY, unsigned nsteps, char* outputFileName);


    Space2DPthreads* copia(){
        return new Space2DPthreads(*this);
    }
    
    /*  @brief
            return the value of the cell(x, y) of the "current" matrix
        @param x the x coordinate of the cell
        @param y the y coordinate of the cell
    */
    T &getCell(int x, int y);
    /*  @brief
            set a value in the cell(c, y) of the "next" matrix
        @param x the x coordinate of the cell
        @param y the y coordinate of the cell
        @param value the value to set in the matrix
    */
    void setCell(unsigned x, unsigned y, const T &value);
    /*  @brief
            set a value in the cell(c, y) of the "next" and the "current" matrix
            usefull at the initial setting of the CA
        @param x the x coordinate of the cell
        @param y the y coordinate of the cell
        @param value the value to set in the matrix
    */
    void initCell(unsigned x, unsigned y, const T &value);

    /*  @brief
            swap the "current" and the "next" matrix for the next iteration 
    */
    void swap();
    void copyCurrToNext(){};
    
    void startStep(int step);
    unsigned getStepCorrente();
    void setActualStep(unsigned step);

    unsigned getNThreads(){return nThreads;}
    unsigned getNThreadsX(){return nThreadsX;}
    unsigned getNThreadsY(){return nThreadsY;}

    void setXYCurrent(int x, int y);
    
    /*  @brief
            return an istance of RangeCoord whith the dimension of the matrix "next" and "current"
    */
    RangeCoord getDimension();
    RangeCoord getThreadRange(int thId);

    /*  @brief
            print the actual situation of the automa on the file "outputFileName" specified in the costructor
    */
    void stampa(int step);

    template <class V>
  void createReducer(void (*redCriteria)(V&,V), char* name, V val, bool resetAtEachStep){
    
  }
};

#endif