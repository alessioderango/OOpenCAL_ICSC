#include "Space2DMpiLBDSR.h"

//#define debug

using namespace std;

template <class T>
Space2DMpiLBDSR<T>::Space2DMpiLBDSR(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, char *outputFileName)
    : Space2DMpi<T>(dimX, dimY, borderSizeX, borderSizeY, nNodeX, nNodeY, nsteps, outputFileName)
{
    continueLoadBalanceX = false;
    bufferSizeE = 0;
    bufferE = NULL;
    bufferSizeW = 0;
    bufferW = NULL;

    sign = -1;
    lastTime;
    lastTimeLB = -1;

    for (int i = 0; i < 8; i++)
        loadFlow[i] = 0;

    nodeLBManager = 0;

    deltaFlow = new int[nprocs];
    seqFlows = NULL;
}

template <class T>
void Space2DMpiLBDSR<T>::sendTime(long time)
{
    lastTime = time;

    // I processi diversi dal 'master' inviano i tempi
    if (myrank > 0)
    {
#ifdef debug
        cout << "step->" << stepCorrente << "Sono il processo: " << myrank << " Invio il tempo" << endl;
#endif
        LBDSRInfo info(time, localDimX, localDimY);
        unsigned char *p = (unsigned char *)&info;
        MPI_Request richiesta;
        // tutti i processi inviano le informazioni di load balance la 'master'

        MPI_Send(p, sizeof(LBDSRInfo), MPI_BYTE, nodeLBManager, 800 + myrank, MPI_COMM_WORLD);

#ifdef debug
        cout << "step->" << stepCorrente << "Sono il processo: " << myrank << " Ho inviato il tempo" << endl;
#endif
    }
}

template <class T>
void Space2DMpiLBDSR<T>::computeFlows(LBDSRInfo *neighTime)
{
    // Nx1
    if (!unidimX && unidimY)
    {
        //cout << "\n\nCompute_flow Nx1\n\n";
        computeFlowsOnXDimension(neighTime);
    }
    // 1xN
    // if(unidimX && !unidimY){
    //     //cout << "\n\nCompute_flow 1xN\n\n";
    //     computeFlowsOnYDimension(neighTime);
    // }
    // // NxM
    // if(!unidimX && !unidimY){
    //     cout << "\n\nCompute_flow NxM\n\n";
    // }
}

template <class T>
void Space2DMpiLBDSR<T>::sendTimeLB(double time)
{

    // I processi diversi dal 'master' inviano i tempi
    if (myrank > 0)
    {
#ifdef debug
        cout << "step->" << stepCorrente << "Sono il processo: " << myrank << " Invio il tempo LB" << endl;
#endif
        unsigned char *p = (unsigned char *)&time;
        MPI_Request richiesta;
        // tutti i processi inviano le informazioni di load balance la 'master'

        MPI_Send(p, sizeof(double), MPI_BYTE, nodeLBManager, 800 + myrank, MPI_COMM_WORLD);

#ifdef debug
        cout << "step->" << stepCorrente << "Sono il processo: " << myrank << " Ho inviato il tempo LB" << endl;
#endif
    }
}

template <class T>
void Space2DMpiLBDSR<T>::receiveTimeLB(double time, int &stepLB, int rank)
{
    MPI_Status richiesta;
    //cout << "Sono il processo: " << myrank << " Ricevo il tempo" << endl;

    double neighTimeLB[nprocs];
    // il master riceve i tempi dagli altri processi
    if (myrank == 0)
    {

        // il primo tempo è quello di 0 stesso
        //LBDSRInfo neighTime[nprocs];
        neighTimeLB[0] = time;

        // tempi egli altri processi
        for (int i = 1; i < nprocs; i++)
        {
            unsigned char *p = (unsigned char *)&neighTimeLB[i];
            // ricevo da tutti gli altri processi
            MPI_Recv(p, sizeof(double), MPI_BYTE, i, 800 + i, MPI_COMM_WORLD, &richiesta);
        }
        double max = neighTimeLB[0];
        double min = neighTimeLB[0];
        for (int i = 1; i < nprocs; i++)
        {
            if (max < neighTimeLB[i])
                max = neighTimeLB[i];

            if (min > neighTimeLB[i])
                min = neighTimeLB[i];
        }
        double actualLB = max - min;
        // if (rank == 0)
        //     cout  << endl;
        //     cout << "*****" << endl;
        //     cout << "lastTimeLB = " << lastTimeLB << endl;
        //     cout << "max - min = " << max - min << endl;
        //     cout << "******" << endl;
        //     cout  << endl;
        // if (rank == 0)
        //     printf("node %d - actualLB %f, lastTimeLB %f  \n", rank, actualLB, lastTimeLB);

        if (actualLB < lastTimeLB && lastTimeLB!=-1)
        {
            stepLB += 8;
        }
        else if (actualLB > lastTimeLB && lastTimeLB!=-1)
            stepLB -= 8;

        // if (rank == 0)
        //     printf("node %d - stepLB %d \n", rank, stepLB);

        if (stepLB <= 0)
        {
            stepLB = 4;
        }

        // if (rank == 0)
        //     printf("node %d - stepLB %d \n", rank, stepLB);

        lastTimeLB = max - min;
    }
    //cout << "Sono il processo: " << myrank << " Ho ricevuto il tempo ed ho fatto la computeFlows" << endl;
}

template <class T>
void Space2DMpiLBDSR<T>::receiveTime()
{
    MPI_Status richiesta;
    //cout << "Sono il processo: " << myrank << " Ricevo il tempo" << endl;

    LBDSRInfo neighTime[nprocs];
    // il master riceve i tempi dagli altri processi
    if (myrank == 0)
    {

        // il primo tempo è quello di 0 stesso
        //LBDSRInfo neighTime[nprocs];
        neighTime[0].setTime(lastTime);
        neighTime[0].setLocalDimX(localDimX);
        neighTime[0].setLocalDimY(localDimY);

        // tempi egli altri processi
        for (int i = 1; i < nprocs; i++)
        {
            unsigned char *p = (unsigned char *)&neighTime[i];
            // ricevo da tutti gli altri processi
            MPI_Recv(p, sizeof(LBDSRInfo), MPI_BYTE, i, 800 + i, MPI_COMM_WORLD, &richiesta);
        }
        // Essendo il processo 0 'master' computo i flussi passando i tempi (informaizoni per il load balance)
        //cout <<"Tempi di esecuzione (PRIMA DEL COMPUTE FLOW): " << neighTime[0].getTime() <<  " Processo: 0" << " Step: " << stepCorrente << endl;
        computeFlows(neighTime);
    }
    else
    {
        //NON essendo il processo master eseguo il compute flow, ma senza passare niente
        computeFlows(NULL);
    }

    //cout << "Sono il processo: " << myrank << " Ho ricevuto il tempo ed ho fatto la computeFlows" << endl;
}

template <class T>
void Space2DMpiLBDSR<T>::exchangeBorder(bool loadBalance)
{
    if (!loadBalance)
    {
        sendBorder(false);
        receiveBorder(false);
    }
    else
    {
        for (int i = 0; i < numSeq; i++)
        {
            loadFlow[E] = seqFlows[i][E];
            loadFlow[W] = seqFlows[i][W];
            sendBorder(true);
            receiveBorder(true);
        }
    }
}

template <class T>
void Space2DMpiLBDSR<T>::sendBorder(bool loadBalance)
{

    //cout << "step " << stepCorrente << " myrank " << myrank << " send border, loadBalance " << loadBalance << endl;

    MPI_Status status[8];
    int sizeT = sizeof(T);

    // 1XN
    //if (!unidimY)
    // if (!unidimY && unidimX){
    //     // unsigned char* bytePointerS1 =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
    //     // MPI_Isend(bytePointerS1, 1, HorizontalBordDataType, nodeNeighs[N], N, MPI_COMM_WORLD, &sendBord[N]);

    //     // unsigned char* bytePointerS5 = (unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];
    //     // MPI_Isend(bytePointerS5, 1, HorizontalBordDataType, nodeNeighs[S], S, MPI_COMM_WORLD, &sendBord[S]);
    //     sendBorderOnYDimension(loadBalance);
    // }

    // Nx1
    //if(!unidimX)
    if (!unidimX && unidimY)
    {
        sendBorderOnXDimension(loadBalance);
    }

    //cout << "step " << stepCorrente << " myrank " << myrank << " send border finito, loadBalance " << loadBalance << endl;

    // // NxM
    // if (!unidimX && !unidimY){
    //     unsigned char* bytePointerS2 =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
    //     MPI_Isend(bytePointerS2, 1, DiagonalBordDataType, nodeNeighs[NE], NE, MPI_COMM_WORLD, &sendBord[NE]);

    //     unsigned char* bytePointerS4 =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, localDimTotY - 2 * borderSizeY)];
    //     MPI_Isend(bytePointerS4, 1, DiagonalBordDataType, nodeNeighs[SE], SE, MPI_COMM_WORLD, &sendBord[SE]);

    //     unsigned char* bytePointerS6 =(unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];
    //     MPI_Isend(bytePointerS6, 1, DiagonalBordDataType, nodeNeighs[SW], SW, MPI_COMM_WORLD, &sendBord[SW]);

    //     unsigned char* bytePointerS8 =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
    //     MPI_Isend(bytePointerS8, 1, DiagonalBordDataType, nodeNeighs[NW], NW, MPI_COMM_WORLD, &sendBord[NW]);
    // }
}

template <class T>
void Space2DMpiLBDSR<T>::receiveBorder(bool loadBalance)
{
    MPI_Status status[8];
    int sizeT = sizeof(T);

    // 1XN
    //if (!unidimY)
    // if (!unidimY && unidimX){
    //     // unsigned char* bytePointerR1 = (unsigned char*)&regionCurr[i(borderSizeX, 0)];
    //     // MPI_Recv(bytePointerR1, 1, HorizontalBordDataType, nodeNeighs[N], S, MPI_COMM_WORLD, &status[N]);

    //     // unsigned char* bytePointerR8 = (unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - borderSizeY)];
    //     // MPI_Recv(bytePointerR8, 1, HorizontalBordDataType, nodeNeighs[S], N, MPI_COMM_WORLD, &status[S]);
    //     // receiveBorderOnYDimension(loadBalance);
    // }

    // Nx1
    //if(!unidimX)
    if (!unidimX && unidimY)
    {
        receiveBorderOnXDimension(loadBalance);
    }

    if (loadBalance)
    {

        for (int i = 0; i < 8; i++)
        {
            loadFlow[i] = 0;
        }
    }
}

// #include "../../Models/Life/Parameter.h"
// template class Space2DMpiLBDSR<Parameter>;

//template <class T>
//int *** Space2DMpiLBDSR<T>::c:alcSeqFlows(int ** loadFlows,LBDSRInfo* nodesInformations, int& numSeq){
int ***calcSeqFlows(int **loadFlows, LBDSRInfo *nodesInformations, int &numSeq, int nprocs)
{

#ifdef debug
    for (int i = 0; i < nprocs; i++)
    {
        cout << "node " << i << " dimensione " << nodesInformations[i].getLocalDimX() << " tempo " << nodesInformations[i].getTime() << " loadFlow E " << loadFlows[i][E] << " loadFlow W " << loadFlows[i][W] << endl;
    }
#endif
    numSeq = 0;
    vector<int **> flowsAtStep;
    bool esci = false;
    while (!esci)
    {

        int **nloadFlow = new int *[nprocs];
        for (int n = 0; n < nprocs; n++)
        {
            nloadFlow[n] = new int[8];
        }

        nloadFlow[0][W] = 0;
        nloadFlow[nprocs - 1][E] = 0;
        /*if (numSeq>0){
            nodesInformations[nprocs-1].setLocalDimX(nodesInformations[nprocs-1].getLocalDimX()-flowsAtStep[numSeq-1][nprocs-1][E]);
            nodesInformations[nprocs-1].setLocalDimX(nodesInformations[nprocs-1].getLocalDimX()-flowsAtStep[numSeq-1][nprocs-1][W]);
        }
	*/
        for (int i = 0; i < nprocs; i++)
        {
            if (numSeq > 0)
            {
#ifdef debug
                cout << "seq" << numSeq << "nodo " << i << "vecchia dim " << nodesInformations[i].getLocalDimX() << endl;
#endif
                nodesInformations[i].setLocalDimX(nodesInformations[i].getLocalDimX() - flowsAtStep[numSeq - 1][i][E]);
                nodesInformations[i].setLocalDimX(nodesInformations[i].getLocalDimX() - flowsAtStep[numSeq - 1][i][W]);
#ifdef debug
                cout << "seq" << numSeq << "nodo " << i << "nuova dim " << nodesInformations[i].getLocalDimX() << endl;
#endif
            }
        }
        for (int i = 0; i < nprocs - 1; i++)
        {
            int flow;
            if (loadFlows[i][E] > 0)
            {
                flow = loadFlows[i][E];
                //cout << "nodo " << i << " flow " <<flow << " dimNode "
                if (flow > nodesInformations[i].getLocalDimX())
                    flow = nodesInformations[i].getLocalDimX();
            }
            else
            {
                flow = loadFlows[i][E];
                if (-flow > nodesInformations[i + 1].getLocalDimX())
                    flow = -nodesInformations[i + 1].getLocalDimX();
            }
            nloadFlow[i][E] = flow;
            nloadFlow[i + 1][W] = -flow;
            loadFlows[i][E] -= flow;
            loadFlows[i + 1][W] += flow;
#ifdef debug
            cout << "seq " << numSeq << " node " << i << " E " << nloadFlow[i][E] << " W " << nloadFlow[i][W] << endl;
#endif
        }
        flowsAtStep.push_back(nloadFlow);

        // condizione di uscita
        esci = true;
        for (int n = 0; n < nprocs; n++)
        {
            //cout << "seq " << numSeq << " node " << n << " E " << loadFlows[n][E] << " W " << loadFlows[n][W] << endl;
            if (loadFlows[n][E] > 0 || loadFlows[n][W] > 0)
            {
                esci = false;
            }
        }

        numSeq++;
    }

    int ***ris = new int **[nprocs];
    for (int n = 0; n < nprocs; n++)
    {
        ris[n] = new int *[numSeq];
        for (int i = 0; i < numSeq; i++)
        {
            ris[n][i] = new int[8];
            ris[n][i][E] = flowsAtStep[i][n][E];
            ris[n][i][W] = flowsAtStep[i][n][W];
#ifdef debug
            cout << "seq " << i << " nodo " << n << " E " << flowsAtStep[i][n][E] << " W " << flowsAtStep[i][n][W] << endl;
#endif
        }
    }

    //  AddedToday23012020
    for (int i = 0; i < flowsAtStep.size(); i++)
    {
        for (int n = 0; n < nprocs; n++)
        {
            delete[] flowsAtStep[i][n];
        }
        delete[] flowsAtStep[i];
    }

    return ris;
}

int **calcFlows(LBDSRInfo *neighTime, int nprocs)
{
    float *k = new float[nprocs];

    for (int i = 0; i < nprocs; i++)
    {
        if (neighTime[i].getTime() == 0)
            neighTime[i].setTime(1);
    }

    float kmax = 0;
    for (int i = 0; i < nprocs; i++)
    {
        k[i] = ((float)(neighTime[i].getTime())) / neighTime[i].getLocalDimX();
        if (k[i] > kmax)
            kmax = k[i];
#ifdef debug
        cout << "k[" << i << "]=" << k[i] << endl;
#endif
    }
    float *c = new float[nprocs];
    float *Scap = new float[nprocs];

    for (int i = 0; i < nprocs; i++)
    {
        c[i] = kmax / k[i];
        Scap[i] = ((float)(neighTime[i].getLocalDimX())) / c[i];
    }

    float *t = new float[nprocs - 1];
    for (int i = 0; i < nprocs - 1; i++)
    {
        t[i] = -(i + 1) * Scap[i + 1];
        float sum = 0;
        for (int j = 0; j <= i; j++)
        {
            sum += Scap[j];
        }
        t[i] += sum;
    }

    float *deltaCapx = new float[nprocs - 1];
    for (int i = 0; i < nprocs - 1; i++)
    {
        deltaCapx[i] = t[i] / (i + 2);
        float sum = 0;
        for (int j = i + 1; j < nprocs - 1; j++)
        {
            sum += ((i + 1) * t[j]) / ((j + 1) * (j + 2));
        }
        deltaCapx[i] += sum;
#ifdef debug
        cout << "deltaCapx[" << i << "]=" << deltaCapx[i] << endl;
#endif
    }

    float *deltax = new float[nprocs - 1];
    for (int k = 0; k < nprocs - 1; k++)
    {
        if (deltaCapx[k] >= 0)
        {
            if (deltaCapx[k] <= Scap[k])
                deltax[k] = c[k] * deltaCapx[k];
            else
            {
                float sum = Scap[k];
                int i = 0;
                while (sum + Scap[k - i - 1] < deltaCapx[k])
                {
                    sum += Scap[k - i - 1];
                    i++;
                }
                deltax[k] = c[k - i - 1] * (deltaCapx[k] - sum);
                float sum1 = 0;
                for (int j = k - i; j <= k; j++)
                {
                    sum1 += c[j] * Scap[j];
                }
                deltax[k] += sum1;
            }
        }
        else
        {
            if (-deltaCapx[k] <= Scap[k + 1])
                deltax[k] = c[k + 1] * deltaCapx[k];
            else
            {
                float sum = Scap[k + 1];
                int i = 0;
                while (sum + Scap[k + i + 2] < -deltaCapx[k])
                {
                    sum += Scap[k + i + 2];
                    i++;
                }
                deltax[k] = c[k + i + 2] * (-deltaCapx[k] - sum);
                float sum1 = 0;
                for (int j = k + 1; j <= k + i + 1; j++)
                {
                    sum1 += c[j] * Scap[j];
                }
                deltax[k] += sum1;
                deltax[k] = -deltax[k];
            }
        }
#ifdef debug
        cout << "deltax[" << k << "]=" << deltax[k] << endl;
#endif
    }

    int **ris = new int *[nprocs];

    for (int n = 1; n < nprocs - 1; n++)
    {
        ris[n] = new int[8];
        ris[n][E] = deltax[n];
        ris[n][W] = -deltax[n - 1];
    }
    ris[0] = new int[8];
    ris[0][E] = deltax[0];
    ris[0][W] = 0;
    ris[nprocs - 1] = new int[8];
    ris[nprocs - 1][E] = 0;
    ris[nprocs - 1][W] = -deltax[nprocs - 2];

#ifdef debug
    cout << "logFlussi elapsed time" << endl;
    cout << "logFlussi ";
    for (int n = 0; n < nprocs; n++)
    {
        cout << neighTime[n].getTime() << " ";
    }

    cout << "logFlussi vecchie dimensioni" << endl;
    cout << "logFlussi ";
    for (int n = 0; n < nprocs; n++)
    {
        cout << neighTime[n].getLocalDimX() << " ";
    }

    cout << endl;

    cout << "logFlussi deltax" << endl;
    cout << "logFlussi ";
    for (int n = 0; n < nprocs - 1; n++)
    {
        cout << deltax[n] << " ";
    }
    cout << endl;

    cout << "logFlussi nuove dimensioni" << endl;
    cout << "logFlussi ";
    for (int n = 0; n < nprocs; n++)
    {
        cout << neighTime[n].getLocalDimX() - ris[n][E] - ris[n][W] << " ";
    }
    cout << endl;
#endif

    // ris[0] = new int[8];
    // ris[0][E]=2;
    // ris[0][W]=0;
    // ris[1] = new int[8];
    // ris[1][E]=4;
    // ris[1][W]=-2;
    // ris[2] = new int[8];
    // ris[2][E]=-6;
    // ris[2][W]=-4;
    // ris[3] = new int[8];
    // ris[3][E]=0;
    // ris[3][W]=6;
    delete[] k;
    delete[] c;
    delete[] Scap;
    delete[] t;
    delete[] deltaCapx;
    delete[] deltax;

    return ris;
}

// For Nx1 load balance (PRECEDENTE SE QUALCOSA VA STORTO
// SCOMMENTARE QUESTO E COMMENTARE L'ALTRO,
// SE SI VUOLE IL COMPUTE FLOW (SULLE X) VECCHIO FUNZIONANTE
template <class T>
void Space2DMpiLBDSR<T>::computeFlowsOnXDimension(LBDSRInfo *neighTime)
{
    if (myrank == 0)
    {
#ifdef debug
        cout << "logFlussi ----------------------------" << endl;
        cout << "logFlussi step " << stepCorrente << endl;
#endif
        int **allNodesFlows = calcFlows(neighTime, nprocs);

        int ***seqs = calcSeqFlows(allNodesFlows, neighTime, numSeq, nprocs);
        for (int i = 0; i < nprocs; i++)
        {
            delete[] allNodesFlows[i];
        }
        delete allNodesFlows;

        int seqStack[nprocs][numSeq][8];
        for (int i = 0; i < nprocs; i++)
        {
            for (int j = 0; j < numSeq; j++)
            {
                for (int k = 0; k < 8; k++)
                {
                    seqStack[i][j][k] = seqs[i][j][k];
                }
                delete[] seqs[i][j];
            }
            delete[] seqs[i];
        }
        delete seqs;
        /*if(seqFlows != NULL)
	{
	    for(int i = 0; i < numSeq; i++)
            {
		delete [] seqFlows[i];
	    }
	    delete seqFlows;
	    seqFlows = NULL;
	
	}*/
        seqFlows = new int *[numSeq];
        for (int i = 0; i < numSeq; i++)
        {
            seqFlows[i] = new int[8];
        }

        for (int j = 0; j < numSeq; j++)
        {
            for (int k = 0; k < 8; k++)
            {
                seqFlows[j][k] = seqStack[0][j][k];
            }
        }

        for (int i = 1; i < nprocs; i++)
        {

            MPI_Send(&numSeq, 1, MPI_INT, i, 18, MPI_COMM_WORLD);
            MPI_Send(&seqStack[i], 8 * numSeq, MPI_INT, i, 19, MPI_COMM_WORLD);
        }
    }
    else
    {
        MPI_Status richiesta;

        MPI_Recv(&numSeq, 1, MPI_INT, 0, 18, MPI_COMM_WORLD, &richiesta);
        int flows[numSeq][8];

        MPI_Recv(flows, 8 * numSeq, MPI_INT, 0, 19, MPI_COMM_WORLD, &richiesta);

        /*if(seqFlows != NULL)
	{
	    for(int i = 0; i < numSeq; i++)
            {
		delete [] seqFlows[i];
	    }
	    delete seqFlows;
	    seqFlows = NULL;
	
	}*/

        seqFlows = new int *[numSeq];
        for (int i = 0; i < numSeq; i++)
        {
            seqFlows[i] = new int[8];
        }
        for (int j = 0; j < numSeq; j++)
        {
            for (int k = 0; k < 8; k++)
            {
                seqFlows[j][k] = flows[j][k];
            }
        }
    }
}

template <class T>
void Space2DMpiLBDSR<T>::sendBorderOnXDimension(bool loadBalance)
{
    MPI_Status status[8];
    int sizeT = sizeof(T);

#ifdef debug
    if (loadBalance)
    {
        cout << "step " << stepCorrente << " myrank " << myrank << " loadFlow[E]=" << loadFlow[E] << endl;
        cout << "step " << stepCorrente << " myrank " << myrank << " loadFlow[W]=" << loadFlow[W] << endl;
    }
#endif

    MPI_Datatype *verDataTypeE = &VerticalBordDataType;
    MPI_Datatype *verDataTypeW = &VerticalBordDataType;

    unsigned char *bytePointerE = (unsigned char *)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
    unsigned char *bytePointerW = (unsigned char *)&regionCurr[i(borderSizeX, borderSizeY)];

    if (loadBalance && loadFlow[E] > 0)
    {
        MPI_Datatype loadBalanceEst;
        MPI_Type_vector(localDimY, (borderSizeX + loadFlow[E]) * sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceEst);
        MPI_Type_commit(&loadBalanceEst);
        verDataTypeE = &loadBalanceEst;
        bytePointerE = (unsigned char *)&regionCurr[i(localDimTotX - 2 * borderSizeX - loadFlow[E], borderSizeY)];
    }

    //unsigned char* bytePointerS3 =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
    // if (loadFlow[E]>=0)
    //     MPI_Isend(bytePointerS3, 1, *verDataTypeE, nodeNeighs[E], E, MPI_COMM_WORLD, &sendBord[E]);
    if (loadFlow[E] >= 0)
    {
        if (!loadBalance || loadFlow[E] > 0 || (loadFlow[E] == 0 && loadFlow[W] == 0))
            MPI_Isend(bytePointerE, 1, *verDataTypeE, nodeNeighs[E], E, MPI_COMM_WORLD, &sendBord[E]);
        else
        {
            if (bufferSizeW > 0)
            {
#ifdef debug
                cout << "step " << stepCorrente << " myrank " << myrank << " dopo detach W" << endl;
#endif
                MPI_Buffer_detach(&bufferW, &bufferSizeW);
#ifdef debug
                cout << "step " << stepCorrente << " myrank " << myrank << " dopo detach W" << endl;
#endif
                free(bufferW);
                bufferSizeW = 0;
            }
            if (bufferSizeE > 0)
            {
#ifdef debug
                cout << "step " << stepCorrente << " myrank " << myrank << " prima detach E" << endl;
#endif
                MPI_Buffer_detach(&bufferE, &bufferSizeE);
#ifdef debug
                cout << "step " << stepCorrente << " myrank " << myrank << " dopo detach E" << endl;
#endif
                free(bufferE);
                bufferSizeE = 0;
            }
#ifdef debug
            cout << "bufferSizeE " << bufferSizeE << " MPI_BSEND_OVERHEAD " << MPI_BSEND_OVERHEAD << " myrank " << myrank << " prima attach E" << endl;
#endif
            bufferSizeE = (localDimY * borderSizeX * sizeT + MPI_BSEND_OVERHEAD) * 10;
            bufferE = (char *)malloc(bufferSizeE);
            int errorBuf = MPI_Buffer_attach(bufferE, bufferSizeE);
            if (errorBuf == MPI_SUCCESS)
            {
#ifdef debug
                cout << "step " << stepCorrente << " myrank " << myrank << " prima di send bufferizzata E" << endl;
#endif
                int errorSend = MPI_Bsend(bytePointerE, 1, *verDataTypeE, nodeNeighs[E], E, MPI_COMM_WORLD);
#ifdef debug
                cout << "step " << stepCorrente << " myrank " << myrank << " dopo di send bufferizzata E" << endl;
                if (errorSend != MPI_SUCCESS)
                    cout << "errore send E " << errorSend;
#endif
            }
            // else
            // {
            //     cout << "errore buffer E " << errorBuf << endl;
            // }
        }
#ifdef debug
        if (loadBalance)
            cout << "step " << stepCorrente << " myrank " << myrank << " spedito est" << endl;
#endif
    }

    if (loadBalance && loadFlow[W] > 0)
    {
        MPI_Datatype loadBalanceWest;
        MPI_Type_vector(localDimY, (borderSizeX + loadFlow[W]) * sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceWest);
        MPI_Type_commit(&loadBalanceWest);
        verDataTypeW = &loadBalanceWest;
    }
    // MPI_Status stat;
    // MPI_Wait(&sendBord[E],&stat);
    // cout << "spedito est" << endl;
    //unsigned char* bytePointerS7 =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
    // if (loadFlow[W]>=0)
    //     MPI_Isend(bytePointerS7, 1, *verDataTypeW, nodeNeighs[W], W, MPI_COMM_WORLD, &sendBord[W]);
    if (loadFlow[W] >= 0)
    {
        if (!loadBalance || loadFlow[W] > 0 || (loadFlow[E] == 0 && loadFlow[W] == 0))
            MPI_Isend(bytePointerW, 1, *verDataTypeW, nodeNeighs[W], W, MPI_COMM_WORLD, &sendBord[W]);
        else
        {
            if (bufferSizeW > 0)
            {
#ifdef debug
                cout << "step " << stepCorrente << " myrank " << myrank << " dopo detach W" << endl;
#endif
                MPI_Buffer_detach(&bufferW, &bufferSizeW);
#ifdef debug
                cout << "step " << stepCorrente << " myrank " << myrank << " dopo detach W" << endl;
#endif
                free(bufferW);
                bufferSizeW = 0;
            }
            if (bufferSizeE > 0)
            {
#ifdef debug
                cout << "step " << stepCorrente << " myrank " << myrank << " prima detach E" << endl;
#endif
                MPI_Buffer_detach(&bufferE, &bufferSizeE);
#ifdef debug
                cout << "step " << stepCorrente << " myrank " << myrank << " dopo detach E" << endl;
#endif
                free(bufferE);
                bufferSizeE = 0;
            }
#ifdef debug
            cout << "bufferSizeW " << bufferSizeW << " MPI_BSEND_OVERHEAD " << MPI_BSEND_OVERHEAD << " myrank " << myrank << " prima attach W" << endl;
#endif
            bufferSizeW = (localDimY * borderSizeX * sizeT + MPI_BSEND_OVERHEAD) * 10;
            bufferW = (char *)malloc(bufferSizeW);
            int errorBuf = MPI_Buffer_attach(bufferW, bufferSizeW);
            if (errorBuf == MPI_SUCCESS)
            {
#ifdef debug
                cout << "step " << stepCorrente << " myrank " << myrank << " prima di send bufferizzata W" << endl;
#endif
                int errorSend = MPI_Bsend(bytePointerW, 1, *verDataTypeW, nodeNeighs[W], W, MPI_COMM_WORLD);
#ifdef debug
                cout << "step " << stepCorrente << " myrank " << myrank << " dopo di send bufferizzata W" << endl;
                if (errorSend != MPI_SUCCESS)
                    cout << "errore send W " << errorSend;
#endif
            }
            // else
            // {
            //     cout << "errore buffer W" << errorBuf << endl;
            // }
        }
#ifdef debug
        if (loadBalance)
            cout << "step " << stepCorrente << " myrank " << myrank << " spedito west" << endl;
#endif
    }
    //cout << "step " << stepCorrente << "myrank " << myrank << "spedito west" << endl;
}

template <class T>
void Space2DMpiLBDSR<T>::receiveBorderOnXDimension(bool loadBalance)
{

    MPI_Status status[8];
    int sizeT = sizeof(T);

    if (loadBalance && (loadFlow[E] != 0 || loadFlow[W] != 0))
    {
#ifdef debug
        cout << "step " << stepCorrente << " myrank " << myrank << " qui"
             << " loadFlow[E]=" << loadFlow[E] << " loadFlow[W]=" << loadFlow[W] << endl;
#endif

        MPI_Status stat;

        if (loadFlow[W] >= 0)
        {
#ifdef debug
            cout << "step " << stepCorrente << " myrank " << myrank << " aspetto invio W" << endl;
#endif
            int err = MPI_Wait(&sendBord[W], &stat);
#ifdef debug
            cout << "STATUS-->" << stat.MPI_ERROR << " wait W step " << stepCorrente << " myrank " << myrank << endl;
            cout << "step " << stepCorrente << " myrank " << myrank << " finito inviare W" << endl;
#endif
        }
        if (loadFlow[E] >= 0)
        {
#ifdef debug

            cout << "step " << stepCorrente << " myrank " << myrank << " aspetto invio E" << endl;
#endif
            int err = MPI_Wait(&sendBord[E], &stat);
#ifdef debug
            cout << "STATUS-->" << stat.MPI_ERROR << " wait E step " << stepCorrente << " myrank " << myrank << endl;
            cout << "step " << stepCorrente << " myrank " << myrank << " finito inviare E" << endl;
#endif
        }

#ifdef debug

        cout << "step " << stepCorrente << " myrank " << myrank << " finiti wait" << endl;
#endif

        offsetX += loadFlow[W];
#ifdef debug
        cout << "loadFlow[W] = " << loadFlow[W] << "  loadFlow[E] = " << loadFlow[E] << "    localDimX  = " << localDimX;
#endif
        localDimX = localDimX - (loadFlow[W] + loadFlow[E]);
#ifdef debug
        cout << "SendSize: " << localDimX << " processo: " << myrank << " step: " << stepCorrente << endl;
#endif
        int oldLocalDimTotX = localDimTotX;
        localDimTotX = localDimX + 2 * borderSizeX;

        int sizeT = sizeof(T);

        //MPI_Type_vector(borderSizeY, localDimX*sizeT, localDimTotX*sizeT, MPI_BYTE, &HorizontalBordDataType);
        MPI_Type_vector(localDimY, borderSizeX * sizeT, localDimTotX * sizeT, MPI_BYTE, &VerticalBordDataType);
        // MPI_Type_vector(borderSizeY, borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &DiagonalBordDataType);
        // MPI_Type_commit(&HorizontalBordDataType);
        MPI_Type_commit(&VerticalBordDataType);
        // MPI_Type_commit(&DiagonalBordDataType);

        // fare copia profonda

        T *oldCurr = regionCurr;
        T *oldNext = regionNext;

        regionCurr = new T[localDimTotX * localDimTotY];
        regionNext = new T[localDimTotX * localDimTotY];

        int startReadX, endReadX, startWriteX;

        if (loadFlow[W] > 0)
        {
            startReadX = loadFlow[W];
            startWriteX = 0;
        }
        else
        {
            startReadX = borderSizeX;
            startWriteX = borderSizeX - loadFlow[W];
        }
        if (loadFlow[E] > 0)
        {
            endReadX = oldLocalDimTotX - loadFlow[E];
        }
        else
        {
            endReadX = oldLocalDimTotX - borderSizeX;
        }

        for (int y = 0; y < localDimTotY; y++)
            for (int x = startReadX; x < endReadX; x++)
            {
                regionCurr[i(startWriteX + (x - startReadX), y)] = oldCurr[y * oldLocalDimTotX + x];
            }

        delete oldCurr;
        delete oldNext;
    }

    MPI_Datatype *verDataTypeE = &VerticalBordDataType;
    MPI_Datatype *verDataTypeW = &VerticalBordDataType;

    unsigned char *bytePointerR3 = (unsigned char *)&regionCurr[i(localDimTotX - borderSizeX, borderSizeY)];
    unsigned char *bytePointerR6 = (unsigned char *)&regionCurr[i(0, borderSizeY)];

    if (loadBalance && loadFlow[E] < 0)
    {
        MPI_Datatype loadBalanceEst;
        MPI_Type_vector(localDimY, (borderSizeX - loadFlow[E]) * sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceEst);
        MPI_Type_commit(&loadBalanceEst);
        verDataTypeE = &loadBalanceEst;
        bytePointerR3 = (unsigned char *)&regionCurr[i(localDimTotX - borderSizeX + loadFlow[E], borderSizeY)];
    }

#ifdef debug
    if (loadBalance)
        cout << "step " << stepCorrente << " myrank " << myrank << " prima ricezione" << endl;
#endif

    if (loadFlow[E] <= 0)
    {
#ifdef debug
        if (loadBalance)
            cout << "step " << stepCorrente << " myrank " << myrank << " aspetto ricezione E" << endl;
#endif

        MPI_Recv(bytePointerR3, 1, *verDataTypeE, nodeNeighs[E], W, MPI_COMM_WORLD, &status[E]);
#ifdef debug
        if (loadBalance)
            cout << "step " << stepCorrente << " myrank " << myrank << " finito ricezione E" << endl;
#endif
    }

    if (loadBalance && loadFlow[W] < 0)
    {
        MPI_Datatype loadBalanceWest;
        MPI_Type_vector(localDimY, (borderSizeX - loadFlow[W]) * sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceWest);
        MPI_Type_commit(&loadBalanceWest);
        verDataTypeW = &loadBalanceWest;
    }

    if (loadFlow[W] <= 0)
    {

//cout << "step " << stepCorrente << " myrank " << myrank << " receive border inizia, loadBalance " << loadBalance << endl;
#ifdef debug
        if (loadBalance)
            cout << "step " << stepCorrente << " myrank " << myrank << " aspetto ricezione W" << endl;
#endif
        MPI_Recv(bytePointerR6, 1, *verDataTypeW, nodeNeighs[W], E, MPI_COMM_WORLD, &status[W]);
#ifdef debug
        if (loadBalance)
            cout << "step " << stepCorrente << " myrank " << myrank << " finito ricezione W" << endl;
#endif
    }

    MPI_Type_commit(&VerticalBordDataType);

    //cout << "step " << stepCorrente << " myrank " << myrank << " receive border finito, loadBalance " << loadBalance << endl;
}

/*
 int main(int argc, char const *argv[])
 {

     LBDSRInfo v[4];
     v[0].setTime(3787);
     v[0].setLocalDimX(194);
     v[1].setTime(6);
     v[1].setLocalDimX(179);
     v[2].setTime(9);
     v[2].setLocalDimX(179);
     v[3].setTime(6);
     v[3].setLocalDimX(180);
    
     int numSeq;
     int nprocs=4;
     int ** ris = calcFlows(v,4);
     for(int n = 0; n < 4; n++)
     {
         cout << "nodo " << n << " E " << ris[n][E] << " W " << ris[n][W] << endl;
     }
     for(int n = 0; n < 4; n++)
     {
         cout << "S[" << n << "]=" << v[n].getLocalDimX()-ris[n][E] - ris[n][W]<< endl;
     }
     int*** seqs = calcSeqFlows(ris, v, numSeq, nprocs);
     for(int j = 0; j < numSeq; j++)
     {
	 for(int i = 0; i < nprocs; i++)
            {
               
	     cout << "numSeq " << j <<" node  " << i << " E " << seqs[i][j][E] << " W " << seqs[i][j][W] << endl;
                
            }
            
    }

     return 0;
 }
*/
