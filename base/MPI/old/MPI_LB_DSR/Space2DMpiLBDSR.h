#ifndef Space2DMpiLBDSR_H
#define Space2DMpiLBDSR_H

#include <iostream>
#include <mpi.h>
#include "../Space2DMpi.cpp"
#include "LBDSRInfo.h"
#include<vector>


using namespace std;



/**
 * @brief UnidimensionalFlow classes
 * 
 * Semplify the flow exchange operation.
 * This class rapresent an horizontal flow (west, ovest) for a node x.
 * 
 */
class UnidimensionalFlowHorizontal{

public:
  int node, w, e;

  UnidimensionalFlowHorizontal(): node(0), w(0), e(0) {}
};



/*!
MPI technology and Load Balancing
*/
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
  
template <class T>
class Space2DMpiLBDSR : public Space2DMpi<T>
{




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
    void computeFlows(LBDSRInfo* neighTime);
    //int *** calcSeqFlows(int ** loadFlows,LBDSRInfo* nodesInformations, int& numSeq);
    //int ** calcFlows(LBDSRInfo* neighTime);
    int bufferSizeE;
    char* bufferE;
    int bufferSizeW;
    char* bufferW;

    // static const float PERC_DIM_MIN=0.5f;
    bool continueLoadBalanceX;

    int sign;
    int* deltaFlow;
public:

    long lastTime;
    double lastTimeLB;
    int loadFlow[8];
    int** seqFlows;
    int numSeq;
    
    int nodeLBManager;
    Space2DMpiLBDSR(int dimX1, int dimY1, int borderSizeX1, int borderSizeY1, int nNodeX1, int nNodeY1, int nsteps1, char* outputFileName );
    
    
    void startStep(int step){
//         if(step == this->nsteps)
            //this->stampa(step);
    }

    void sendTimeLB(double time);
    void receiveTimeLB(double time,int&, int);

    void sendTime(long time);
    void receiveTime();
    void exchangeBorder(bool loadBalance);
    void sendBorder(bool loadBalance);
    void receiveBorder(bool loadBalance);

    // For Nx1 load balance
    void computeFlowsOnXDimension(LBDSRInfo* neighTime);
    
    // genera i flussi (vincolati alle dimensioni e reali)
    void generateFlowsOfXDimension(LBDSRInfo* neighTime, vector<UnidimensionalFlowHorizontal> &realFlows, vector<UnidimensionalFlowHorizontal> &constrainedFlows);
    // ci dice se sforiamo con i flussi generati (Controllo sollo ciò che do ad est in quanto so che per costruzione il west=-east, quindi da east posso dedurre se si riceve o si da e che per costruzione se è funzionante per east lo è anche per west)
    bool flowOfXIsOutOfDimension(LBDSRInfo* neighTime, const vector<UnidimensionalFlowHorizontal> &flows);
    // invia i load flows
    void sendLoadFLows(vector<UnidimensionalFlowHorizontal> &flows);

    void sendBorderOnXDimension(bool loadBalance);
    void receiveBorderOnXDimension(bool loadBalance);


    // For 1xN load balance
    void computeFlowsOnYDimension(LBDSRInfo* neighTime);
    void sendBorderOnYDimension(bool loadBalance);
    void receiveBorderOnYDimension(bool loadBalance);
};

#endif
