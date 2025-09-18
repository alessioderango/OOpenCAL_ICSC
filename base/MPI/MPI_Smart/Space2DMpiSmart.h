#ifndef SPACE2DMPISMART_H
#define SPACE2DMPISMART_H

#include <iostream>
#include <mpi.h>
#include "../Space2DMpi.cpp"


using namespace std;

/*!
Class for managing the set of "inner" cells (i.e., not border cells)
*/

class InnerCoord : public SetCoords
{
    int startX, startY, endX, endY;
    int x,y;
  public:

    InnerCoord(int borderSizeX, int borderSizeY, int localDimX, int localDimY, int offsetX, int offsetY){
        
        startX = offsetX+2*borderSizeX;
        startY = offsetY+2*borderSizeY;

        endX= startX+localDimX-borderSizeX;
        endY= startY+localDimY-borderSizeY;
        reset();
    }

    void reset(){
        x=startX-1;
        y=startY;
    }

    bool hasNextCoord(){
        return !(x==endX-1 && y==endY-1);
    }

    Coord2D nextCoord(){
        if (x==endX-1){
            x=startX;
            y++;
        } else {
            x++;
        }
        Coord2D ris(x,y);
        return ris;
    }
};


class OuterCoord : public SetCoords
{
    int startX0, endX0, startY0, endY0, startX1, endX1, startY1, endY1, startX2, endX2, startY2, endY2, startX3, endX3, startY3, endY3;
    int x,y;
    int phase;//!< 0 up, 1 left, 2 right, 3 down
    bool unidimX,unidimY;
  public:

    OuterCoord(int borderSizeX, int borderSizeY, int localDimX, int localDimY, int offsetX, int offsetY){

        unidimX = borderSizeX==0;
        unidimY = borderSizeY==0;
        //up
        startX0 = offsetX + borderSizeX;
        startY0 = offsetY + borderSizeY;
        endX0 = startX0 + localDimX;
        endY0 = startY0 + borderSizeY;

        //left
        startX1 = offsetX + borderSizeX;
        startY1 = offsetY + 2* borderSizeY;
        endX1 = offsetX + 2*borderSizeX;
        endY1 = offsetY + localDimY;

        //right
        startX2 = offsetX + localDimX ;
        startY2 = offsetY + 2*borderSizeY;
        endX2 = offsetX + borderSizeX + localDimX;
        endY2 = offsetY + localDimY;

        //down
        startX3 = offsetX + borderSizeX;
        startY3 = offsetY + localDimY;
        endX3 = startX3 + localDimX;
        endY3 = startY3 + borderSizeY;
        reset();
    }

    void reset(){
        x=startX0-1;
        y=startY0;
        phase=0;
    }

    bool hasNextCoord(){
        return !(x==endX3-1 && y==endY3-1);
    }

    Coord2D nextCoord(){
        
        if (unidimY){
            if (phase==0)
                phase = 1;
            
        }
        if (unidimX){
            if (phase==1)
                phase = 3;
            
        }

        switch (phase)
        {
            case 0:
                if (x==endX0-1){
                    if (y==endY0-1){
                        phase=1;
                        x=startX1;
                        y=startY1;
                    } else{
                        x=startX0;
                        y++;
                    }
                } else {
                    x++;
                }
                break;
            case 1:
                if (x==endX1-1){
                    if (y==endY1-1){
                        phase=2;
                        x=startX2;
                        y=startY2;
                    } else{
                        x=startX1;
                        y++;
                    }
                } else {
                    x++;
                }
                break;
            case 2:
                if (x==endX2-1){
                    if (y==endY2-1){
                        phase=3;
                        if (!unidimY){
                            x=startX3;
                            y=startY3;
                        } else {
                            x=endX3-1;
                            y=endY3-1;
                        }
                    } else{
                        x=startX2;
                        y++;
                    }
                } else {
                    x++;
                }
                break;
            case 3:
                if (x==endX3-1){
                        x=startX3;
                        y++;
                }
                else {
                    x++;
                }
                break;
        }

        Coord2D ris(x,y);
        return ris;
    }
};


/*!
MPI technology and "smart" behaviour: non-blocking halo exchange, cell transition functions are called between the sending and the receiving halo phases
*/

template <class T>
class Space2DMpiSmart : public Space2DMpi<T>
{

protected:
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

public:

  Space2DMpiSmart(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, char* outputFileName);
  Space2DMpiSmart(Config * config, char* contextExecution);
  
  SetCoords* getInnerSet(){
     
      return new InnerCoord(this->borderSizeX, this->borderSizeY, this->localDimX, this->localDimY, this->offsetX, this->offsetY);
  }

  SetCoords* getOuterSet(){
      return new OuterCoord(this->borderSizeX, this->borderSizeY, this->localDimX, this->localDimY, this->offsetX, this->offsetY);
  }

  void startStep(int step){
#ifndef NOOUTPUT
  		if(this->visualize())
      	this->stampa(step);
#endif
  }
  
  void sendBorder();
  void receiveBorder();
};

#endif
