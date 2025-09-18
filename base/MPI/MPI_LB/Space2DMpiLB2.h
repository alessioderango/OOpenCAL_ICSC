#ifndef SPACE2DMPILB2_H
#define SPACE2DMPILB2_H

#include "./Space2DMpiLB.cpp"
using namespace std;

template <class T>
class Space2DMpiLB2 : public Space2DMpiLB<T>
{
         
using Space2DMpi<T>::myrank;
using Space2DMpi<T>::nprocs;       
using Space2DMpi<T>::nNodeX;           
using Space2DMpi<T>::nNodeY;     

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

    public:

    Space2DMpiLB2(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, char* outputFileName )
    : Space2DMpiLB<T>(dimX, dimY, borderSizeX, borderSizeY, nNodeX, nNodeY, nsteps, outputFileName)
    {
    }

    Space2DMpiLB2(Config * config, char* contextExecution) : Space2DMpiLB<T>(config, contextExecution)
    {
    }

    void exchangeLoad2D()
    {
                if(myrank == 0){
                    float* kappa = new float[nprocs]; 
                    LBInfo *neightTime_avarage = new LBInfo[nNodeX];
                    long time;
                    int count, index;
                    for (int j = 0; j < nNodeX; j++)
                    {
                        time = 0;
                        for (int i = 0; i < nNodeY; i++)
                        {
                            time += neighTime[i*nNodeX+j].getTime();
                        }
                        LBInfo lbInfo(time / nNodeY, neighTime[j].getLocalDimX(), neighTime[j].getLocalDimY());
                        neightTime_avarage[j] = lbInfo;
                    }
                    //updateK(false)       
                    buildK(kappa, neightTime_avarage, nNodeX, 'X');
                    int***seqsOneDim = computeFlowsOnXDimension(neightTime_avarage, nNodeX, kappa, numSeq);
                    int ***ris = new int **[nprocs];
                    for (int n = 0; n < nprocs; n++)
                    {
                        ris[n] = new int *[numSeq];            
                        for (int i = 0; i < numSeq; i++)
                        {
                            ris[n][i] = new int[8];     
                            for (int k = 0; k < 8; k++)
                            {
                                ris[n][i][k] = seqsOneDim[n%nNodeX][i][k];
                               // cout << "Node " << myrank << " ris["<<n<<"]["<<i<<"]["<< k << "] = " << ris[n][i][k] << endl;
                            }
                        }
                    }     
                    delete [] kappa;
                    delete [] neightTime_avarage;
                    this->sendSeqs(ris);
                }else{
                    this->receiveSeqs();
                }  
                // cout << "myrank " << myrank << "ricevuto sequenze su X"<< endl;
                for (int i = 0; i < numSeq; i++)
                {
                    loadFlow[E] = seqFlows[i][E];
                    loadFlow[W] = seqFlows[i][W];
                    this->sendLoadX();
                    this->receiveLoadX();   
                }      

                this->updateBorders();
                for(int i = 0; i < numSeq; i++)
                {
                    delete [] seqFlows[i];
                }
                delete [] seqFlows;

                MPI_Barrier(MPI_COMM_WORLD);

                if(myrank == 0){
                    float* kappa = new float[nprocs]; 
                    LBInfo *neightTime_avarage = new LBInfo[nNodeY];
                    long time;
                    int count, index;
                    for (int i = 0; i < nNodeY; i++)
                    {
                        time = 0;
                        for (int j = 0; j < nNodeX; j++)
                        {
                            time += neighTime[i*nNodeX+j].getTime();
                        }
                        LBInfo lbInfo(time / nNodeX, neighTime[i*nNodeX].getLocalDimX(), neighTime[i*nNodeX].getLocalDimY());
                        neightTime_avarage[i] = lbInfo;
                    }
                    //updateK(false)       
                    buildK(kappa, neightTime_avarage, nNodeY, 'Y');
                    int***seqsOneDim = computeFlowsOnYDimension(neightTime_avarage, nNodeY, kappa, numSeq);
                    int ***ris = new int **[nprocs];
                    for (int n = 0; n < nprocs; n++)
                    {
                        ris[n] = new int *[numSeq];            
                        for (int i = 0; i < numSeq; i++)
                        {
                            ris[n][i] = new int[8];     
                            for (int k = 0; k < 8; k++)
                            {
                                ris[n][i][k] = seqsOneDim[n/nNodeX][i][k];
                            //    cout << "Node " << myrank << " ris["<<n<<"]["<<i<<"]["<< k << "] = " << ris[n][i][k] << endl;
                            }
                        }
                    }     
                    delete [] kappa;
                    delete [] neightTime_avarage;
                    this->sendSeqs(ris);
                }else{
                    this->receiveSeqs();
                }  
                // MPI_Barrier(MPI_COMM_WORLD);
                // cout << "myrank " << myrank << " ricevuto sequenze su Y"<< endl;
                // this->updateBorders();
                // cout << "myrank " << myrank << " scambiati bordi su Y"<< endl;
                // MPI_Barrier(MPI_COMM_WORLD);

                for (int i = 0; i < numSeq; i++)
                {
                    loadFlow[S] = seqFlows[i][S];
                    loadFlow[N] = seqFlows[i][N];
                    this->sendLoadY();
                    this->receiveLoadY();   
                }    
                this->updateBorders();

                for(int i = 0; i < numSeq; i++)
                {
                    delete [] seqFlows[i];
                }
                delete [] seqFlows;  

    }
};


#endif
