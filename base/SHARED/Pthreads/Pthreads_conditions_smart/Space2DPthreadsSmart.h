#ifndef SPACE2DPTHREADSSMART_H
#define SPACE2DPTHREADSSMART_H

#include <iostream>
#include "../../../Space2D.h"
#include "../../../Element.h"

#define i(x, y) ((y)*(this->dimX) + (x))//|< macro for converting 2D coordinates in the index of the space array
#define getToroidal(index, size) (   (index)<0?((size)+(index)):( (index)>((size)-1)?((index)-(size)):(index) )   )

class ThreadSpaceInfo
{
private:
    int directionNumber = 4;

    static void setCoordTo(RangeCoord &coord, int value){
        coord.minX = value;
        coord.maxX = value;
        coord.minY = value;
        coord.maxY = value;
    }

public:
    enum Borders
    {
        N,
        E,
        S,
        W,
    };

    RangeCoord totTS;
        
    RangeCoord innerTS;
    
    RangeCoord *borders;

    ThreadSpaceInfo(){
        setCoordTo(totTS, 0);
        setCoordTo(innerTS, 0);

        borders = new RangeCoord[directionNumber];
        for(int dir = 0; dir < directionNumber; ++dir)
            setCoordTo(borders[dir], 0);
    }
};

template <class T>
class Space2DPthreadsSmart : public Space2D<T, Space2DPthreadsSmart<T>>
{
private:
    unsigned nThreads;
    unsigned nThreadsX; //!< number of processes along x
    unsigned nThreadsY; //!< number of processes along y

    unsigned dimX; //!< x dimension of the CA space
    unsigned dimY; //!< y dimension of the CA space
    unsigned borderSizeX;
    unsigned borderSizeY;
    ThreadSpaceInfo *threadsSpaceInfo;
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

    class ReducerImpl: public Reducer<Space2DPthreadsSmart<T>>{
          
        public:
        
        bool resetAtEachStep;
        template<class V>
        void create(char* name, V val, void (*redCriteria)(V&,V),Space2DPthreadsSmart<T>* space, bool resetAtEachStep){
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

    
    Space2DPthreadsSmart(unsigned dimX, unsigned dimY, unsigned borderSizeX, unsigned borderSizeY, unsigned nThreadsX, unsigned nThreadsY, unsigned nsteps, char* outputFileName);
    Space2DPthreadsSmart(Config * config, char* contextExecution);
    Space2DPthreadsSmart(const Space2DPthreadsSmart<T>& space);
    ~Space2DPthreadsSmart();

    void init(unsigned dimX, unsigned dimY, unsigned borderSizeX, unsigned borderSizeY, unsigned nThreadsX, unsigned nThreadsY, unsigned nsteps, char* outputFileName);

    Space2DPthreadsSmart* copia(){
        return new Space2DPthreadsSmart(*this);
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
    
    /**  @brief
            return an istance of RangeCoord whith the dimension of the matrix "next" and "current"
    */
    RangeCoord getDimension();
    ThreadSpaceInfo getThreadSpaceInfo(int thId);

    /*  @brief
            print the actual situation of the automa on the file "outputFileName" specified in the costructor
    */
    void stampa(int step);
};

#endif
