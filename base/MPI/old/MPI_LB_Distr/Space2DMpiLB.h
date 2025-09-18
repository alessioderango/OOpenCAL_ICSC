#ifndef SPACE2DMPILB_H
#define SPACE2DMPILB_H

#include <iostream>
#include <mpi.h>
#include "../Space2DMpi.cpp"


using namespace std;



/*!
MPI technology and Load Balancing
*/

template <class T>
class Space2DMpiLB : public Space2DMpi<T>
{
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


using Space2DMpi<T>::dir;
using Space2DMpi<T>::HorizontalBordDataType;
using Space2DMpi<T>::VerticalBordDataType;
using Space2DMpi<T>::DiagonalBordDataType;
using Space2DMpi<T>::nodeNeighs;             
using Space2DMpi<T>::sendBord;
using Space2DMpi<T>::myrank;
using Space2DMpi<T>::nprocs;
using Space2DMpi<T>::dimX;              
using Space2DMpi<T>::dimY;              
using Space2DMpi<T>::borderSizeX;        
using Space2DMpi<T>::borderSizeY;      
using Space2DMpi<T>::localDimX;         
using Space2DMpi<T>::localDimY;         
using Space2DMpi<T>::nsteps;  
using Space2DMpi<T>::localDimTotX;           
using Space2DMpi<T>::localDimTotY;      
using Space2DMpi<T>::nNodeX;           
using Space2DMpi<T>::nNodeY;           
using Space2DMpi<T>::offsetX;           
using Space2DMpi<T>::offsetY;           
using Space2DMpi<T>::unidimX;         
using Space2DMpi<T>::unidimY;         
using Space2DMpi<T>::stepCorrente;
using Space2DMpi<T>::regionCurr;
using Space2DMpi<T>::regionNext;

private:
    void computeFlows(long* neighTime);
public:

    long lastTime;
    int loadFlow[8] = {0,0,0,0,0,0,0,0};
    Space2DMpiLB(int dimX1, int dimY1, int borderSizeX1, int borderSizeY1, int nNodeX1, int nNodeY1, int nsteps1);
    
    
    void startStep(int step){
            // if(step == this->nsteps)
            this->stampa(step);
    }

    void sendTime(long time);
    void receiveTime();
    void sendBorder(bool loadBalance);
    void receiveBorder(bool loadBalance);
};

#endif
