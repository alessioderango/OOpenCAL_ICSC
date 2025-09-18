#ifndef SPACE2DMPILB3_H
#define SPACE2DMPILB3_H

#include "./Space2DMpiLB.cpp"
#include "./neighInfo.h"

#define SENDNUMNEIGHSTAG 500
#define SENDNEIGHINFOSTAG 501

#define SENDNUMNEIGHNTAG 502
#define SENDNEIGHINFONTAG 503

using namespace std;



template <class T>
class Space2DMpiLB3 : public Space2DMpiLB<T>
{
         
using Space2DMpi<T>::myrank;
using Space2DMpi<T>::nprocs;       
using Space2DMpi<T>::nNodeX;           
using Space2DMpi<T>::nNodeY;
using Space2DMpi<T>::offsetX;
using Space2DMpi<T>::offsetY;
using Space2DMpi<T>::localDimTotX;
using Space2DMpi<T>::localDimTotY;
using Space2DMpi<T>::localDimX;
using Space2DMpi<T>::localDimY;
using Space2DMpi<T>::borderSizeY;
using Space2DMpi<T>::borderSizeX;
using Space2DMpi<T>::VerticalBordDataType;
using Space2DMpi<T>::DiagonalBordDataType;
using Space2DMpi<T>::regionCurr;
using Space2DMpi<T>::sendBord;
using Space2DMpi<T>::regionNext;
using Space2DMpi<T>::dimX;
// using Space2DMpi<T>::nNodeY;     

using Space2DMpiLB<T>::bufferSizeE;
using Space2DMpiLB<T>::bufferE;
using Space2DMpiLB<T>::bufferSizeW;
using Space2DMpiLB<T>::bufferW; 
using Space2DMpiLB<T>::continueLoadBalanceX;
using Space2DMpiLB<T>::deltaFlow;
using Space2DMpiLB<T>::neighTime;
using Space2DMpiLB<T>::lastTime;
using Space2DMpiLB<T>::loadFlow;
using Space2DMpiLB<T>::seqFlows;
using Space2DMpiLB<T>::numSeq;
using Space2DMpiLB<T>::nodeLBManager;
using Space2DMpiLB<T>::sendSeqs;


    private:
        NeighInfo* nodeNeigh[8];
        int        numNeigh[8];
        MPI_Request      * statusBorderN;
        MPI_Request      * statusBorderS;


    public:
    bool loadBalance;
    Space2DMpiLB3(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, char* outputFileName );
    Space2DMpiLB3(Config * config, char* contextExecution);
    void exchangeLoad2D();
    void updateBorders();
    void getNodeNeighbours();
    void sendLoadX();
    void receiveLoadX();
    void sendLoadY();
    void receiveLoadY();
    void updateNeighbourhood();
    void sendSeqs(int ***seqs, int *numSeqsAll);
    void resetDatatypesLB3();

};


#endif