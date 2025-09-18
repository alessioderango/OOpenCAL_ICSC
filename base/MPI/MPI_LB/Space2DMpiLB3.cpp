#include "Space2DMpiLB3.h"

//#define debug   

using namespace std;

template <class T>
Space2DMpiLB3<T>::Space2DMpiLB3(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, char* outputFileName )
: Space2DMpiLB<T>(dimX, dimY, borderSizeX, borderSizeY, nNodeX, nNodeY, nsteps, outputFileName)
{
    getNodeNeighbours();
    resetDatatypesLB3();
    loadBalance = false;
    statusBorderN = new MPI_Request[nNodeX];
    statusBorderS = new MPI_Request[nNodeX];
}

template <class T>
Space2DMpiLB3<T>::Space2DMpiLB3(Config * config, char* contextExecution) : Space2DMpiLB<T>(config, contextExecution)
{
    getNodeNeighbours();
    resetDatatypesLB3();
    loadBalance = false;
    statusBorderN = new MPI_Request[nNodeX];
    statusBorderS = new MPI_Request[nNodeX];
}


template <class T>
void Space2DMpiLB3<T>::getNodeNeighbours()
{
    // cout << "getNodeNeighbours LB333333333333 " << endl;
	int x = myrank % nNodeX;
	int y = myrank / nNodeX;
    nodeNeigh[E] = new NeighInfo[1];
    nodeNeigh[W] = new NeighInfo[1];
    nodeNeigh[S] = new NeighInfo[3];
    nodeNeigh[N] = new NeighInfo[3];
    nodeNeigh[NE] = NULL;
    nodeNeigh[SE] = NULL;
    nodeNeigh[SW] = NULL;
    nodeNeigh[NW] = NULL;

    numNeigh[E]  = 1;
    numNeigh[W]  = 1;
    numNeigh[S]  = 3;
    numNeigh[N]  = 3;
    numNeigh[NE] = 0;
    numNeigh[SE] = 0;
    numNeigh[SW] = 0;
    numNeigh[NW] = 0;

    nodeNeigh[E][0].setRank(this->getRankFromCoords(x+1,y,nNodeX,nNodeY));
    nodeNeigh[W][0].setRank(this->getRankFromCoords(x-1,y,nNodeX,nNodeY));

    nodeNeigh[S][0].setRank(this->getRankFromCoords(x-1,y+1,nNodeX,nNodeY));
    nodeNeigh[N][0].setRank(this->getRankFromCoords(x-1,y-1,nNodeX,nNodeY));
    nodeNeigh[S][1].setRank(this->getRankFromCoords(x,y+1,nNodeX,nNodeY));
    nodeNeigh[N][1].setRank(this->getRankFromCoords(x,y-1,nNodeX,nNodeY));
    nodeNeigh[S][2].setRank(this->getRankFromCoords(x+1,y+1,nNodeX,nNodeY));
    nodeNeigh[N][2].setRank(this->getRankFromCoords(x+1,y-1,nNodeX,nNodeY));

    // cout << "myrank = " << myrank << " vicino SW "<< nodeNeigh[S][0].getRank() << " - vicino SE " << nodeNeigh[S][2].getRank() << endl;
    // cout << "myrank = " << myrank << " vicino NW "<< nodeNeigh[N][0].getRank() << " - vicino NE " << nodeNeigh[N][2].getRank() << endl;


    nodeNeigh[E][0].setBegin(0);
    nodeNeigh[W][0].setBegin(0);
    nodeNeigh[E][0].setEnd(0);
    nodeNeigh[W][0].setEnd(0);

    nodeNeigh[S][0].setBegin(0);
    nodeNeigh[N][0].setBegin(0);

    nodeNeigh[S][1].setBegin(borderSizeX+offsetX);
    nodeNeigh[N][1].setBegin(borderSizeX+offsetX);

    nodeNeigh[S][2].setBegin(offsetX+localDimX+borderSizeX);
    nodeNeigh[N][2].setBegin(offsetX+localDimX+borderSizeX);


    nodeNeigh[S][0].setEnd(borderSizeX+offsetX);
    nodeNeigh[N][0].setEnd(borderSizeX+offsetX);

    nodeNeigh[S][1].setEnd(offsetX+localDimX+borderSizeX);
    nodeNeigh[N][1].setEnd(offsetX+localDimX+borderSizeX);

    nodeNeigh[S][2].setEnd(dimX);
    nodeNeigh[N][2].setEnd(dimX);
}

template <class T>
void Space2DMpiLB3<T>::sendLoadY()
{
	int sizeT = sizeof(T);
    int start_local = 0;
    int end_local   = localDimTotX;
    if(loadFlow[N] > 0)
    {
        for(int n = 0; n < numNeigh[N]; n++)
        {
            int beginn_locale = nodeNeigh[N][n].getBegin()-borderSizeX-offsetX;
            int endn_locale   = nodeNeigh[N][n].getEnd()+borderSizeX-offsetX;
            #ifdef debug
                cout << "myrank " << myrank <<  " offsetX " << offsetX << " Nord start_local= " <<  start_local << " end_local= " << end_local << " \n " << " sono il vicino= "<< nodeNeigh[N][n].getRank() << "(" << nodeNeigh[N][n].getBegin() << "," << nodeNeigh[N][n].getEnd()<< ")"<<" beginn_locale= " << beginn_locale << " endn_locale= " << endn_locale << endl;
            #endif

            if(start_local == (endn_locale-2*borderSizeX) || (end_local-2*borderSizeX) == beginn_locale){
            #ifdef debug            
                cout << "myrank " << myrank << " skip load a NOrd il rank " <<  nodeNeigh[N][n].getRank() << endl;
            #endif 
                continue;
            }
        
            if(endn_locale > end_local)
                endn_locale = end_local;

            #ifdef debug
            if(loadBalance)
                cout << "myrank " << myrank << " invio carico Nord a " << nodeNeigh[N][n].getRank() << " di " << (endn_locale-start_local)*sizeT << " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;      
            #endif 

            MPI_Datatype loadBalanceNord;
            MPI_Type_vector(borderSizeY+loadFlow[N], (endn_locale-start_local)*sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceNord);
            MPI_Type_commit(&loadBalanceNord);
            unsigned char* bytePointerN =(unsigned char*)&regionCurr[i(start_local, borderSizeY)];
            MPI_Send(bytePointerN, 1, loadBalanceNord, nodeNeigh[N][n].getRank(), N+EXCHBORDTAG, MPI_COMM_WORLD);
            start_local = endn_locale-2*borderSizeX;

        }
    }

    
    if(loadFlow[S] > 0)
    {
        start_local = 0;
        for(int n = 0; n < numNeigh[S]; n++)
        {
            int beginn_locale = nodeNeigh[S][n].getBegin()-borderSizeX-offsetX;
            int endn_locale   = nodeNeigh[S][n].getEnd()+borderSizeX-offsetX;
            #ifdef debug
            if(loadBalance)
                cout << "myrank " << myrank << " Sud start_local= " <<  start_local << " end_local= " << end_local << " \n "<< " sono il vicino= "<< nodeNeigh[S][n].getRank() << "(" << nodeNeigh[S][n].getBegin() << "," << nodeNeigh[S][n].getEnd()<< ")" << " beginn_locale= " << beginn_locale << " endn_locale= " << endn_locale << endl;
            #endif
            if(start_local == (endn_locale-2*borderSizeX) || (end_local-2*borderSizeX) == beginn_locale){
            #ifdef debug
            if(loadBalance)
                 cout << "myrank " << myrank << " skip Load Sud il rank " <<  nodeNeigh[S][n].getRank() << endl;
            #endif
                continue;
            }

            if(endn_locale > end_local)
                endn_locale = end_local;
#ifdef debug 
            if(loadBalance)
                cout << "myrank " << myrank << " invio laod Sud a " << nodeNeigh[S][n].getRank() << " di " << (endn_locale-start_local)*sizeT << " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;      
#endif 
            MPI_Datatype loadBalanceSud;
            MPI_Type_vector(borderSizeY+loadFlow[S], (endn_locale-start_local)*sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceSud);
            MPI_Type_commit(&loadBalanceSud);
            unsigned char* bytePointerS =(unsigned char*)&regionCurr[i(start_local, localDimTotY-2*borderSizeY-loadFlow[S])];
            MPI_Send(bytePointerS, 1, loadBalanceSud, nodeNeigh[S][n].getRank(), S+EXCHBORDTAG, MPI_COMM_WORLD);
            start_local = endn_locale-2*borderSizeX;
        }
    }
}

template <class T>
void Space2DMpiLB3<T>::receiveLoadY()
{
    MPI_Status status[8];
	int sizeT = sizeof(T);

    if ((loadFlow[S] != 0 || loadFlow[N] != 0))
    {
        #ifdef debug
        cout << "step " << this->stepCorrente << " myrank " << myrank << " qui"
             << " loadFlow[S]=" << loadFlow[S] << " loadFlow[N]=" << loadFlow[N] << endl;
        #endif

        MPI_Status stat;

        #ifdef debug

        cout << "step " << this->stepCorrente << " myrank " << myrank << " finiti wait" << endl;
        #endif

        offsetY += loadFlow[N];
        #ifdef debug
        cout << "loadFlow[N] = "<<loadFlow[N] << "  loadFlow[S] = " << loadFlow[S] << "    localDimY  = "<< localDimY;
        #endif
        localDimY = localDimY - (loadFlow[N] + loadFlow[S]);
        #ifdef debug
        cout << "SendSize: " << localDimY << " processo: " << myrank << " step: " << this->stepCorrente << endl;
        #endif
        int oldLocalDimTotY = localDimTotY;
        localDimTotY = localDimY + 2 * borderSizeY;

        int sizeT = sizeof(T);

        // fare copia profonda

        T *oldCurr = regionCurr;
        T *oldNext = regionNext;

        regionCurr = new T[localDimTotX * localDimTotY];
        regionNext = new T[localDimTotX * localDimTotY];

        int startReadY, endReadY, startWriteY;

        if (loadFlow[N] > 0)
        {
            startReadY = loadFlow[N];
            startWriteY = 0;
        }
        else
        {
            startReadY = borderSizeY;
            startWriteY = borderSizeY - loadFlow[N];
        }
        if (loadFlow[S] > 0)
        {
            endReadY = oldLocalDimTotY - loadFlow[S];
        }
        else
        {
            endReadY = oldLocalDimTotY - borderSizeY;
        }

        for (int y = startReadY; y < endReadY; y++)
            for (int x = 0; x < localDimTotX; x++)
            {
                regionCurr[i(x, startWriteY + (y - startReadY))] = oldCurr[y * localDimTotX + x];
                //regionNext[i(startWriteX + (x - startReadX), y)] = oldNext[y * oldLocalDimTotX + x];
            }

        delete oldCurr;
        delete oldNext;

    }

    int start_local = 0;
    int end_local   = localDimTotX;
    if(loadFlow[N] < 0)
    {
        for(int n = 0; n < numNeigh[N]; n++)
        {
            int beginn_locale = nodeNeigh[N][n].getBegin()-borderSizeX-offsetX;
            int endn_locale   = nodeNeigh[N][n].getEnd()+borderSizeX-offsetX;

            if(start_local == (endn_locale-2*borderSizeX) || (end_local-2*borderSizeX) == beginn_locale){
                continue;
            }

            if(endn_locale > end_local)
                endn_locale = end_local;
#ifdef debug
            if(loadBalance)
                cout << "myrank " << myrank << " sto ricevendo bordo da Nord carico " <<  nodeNeigh[N][n].getRank() << " di " << (endn_locale-start_local)*sizeT<< " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;            
#endif 
            MPI_Datatype loadBalanceNord;
            MPI_Type_vector(borderSizeY-loadFlow[N], (endn_locale-start_local)*sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceNord);
            MPI_Type_commit(&loadBalanceNord);
            unsigned char* bytePointerN =(unsigned char*)&regionCurr[i(start_local, 0)];
            MPI_Recv(bytePointerN, 1, loadBalanceNord, nodeNeigh[N][n].getRank(), S+EXCHBORDTAG, MPI_COMM_WORLD, &status[N]);
            start_local = endn_locale-2*borderSizeX;

        }
    }

    if(loadFlow[S] < 0)
    {
        start_local = 0;
        for(int n = 0; n < numNeigh[S]; n++)
        {
            int beginn_locale = nodeNeigh[S][n].getBegin()-borderSizeX-offsetX;
            int endn_locale   = nodeNeigh[S][n].getEnd()+borderSizeX-offsetX;
            #ifdef debug
                cout << "myrank " << myrank <<  " offsetX " << offsetX << " Nord start_local= " <<  start_local << " end_local= " << end_local << " \n " << " sono il vicino= "<< nodeNeigh[S][n].getRank() << "(" << nodeNeigh[S][n].getBegin() << "," << nodeNeigh[N][n].getEnd()<< ")"<<" beginn_locale= " << beginn_locale << " endn_locale= " << endn_locale << endl;
            #endif
            if(start_local == (endn_locale-2*borderSizeX) || (end_local-2*borderSizeX) == beginn_locale){
                continue;
            }

            if(endn_locale > end_local)
                endn_locale = end_local;
#ifdef debug
            if(loadBalance)
                cout << "myrank " << myrank << " sto ricevendo da Sud carico da " <<  nodeNeigh[S][n].getRank() << " di " << (endn_locale-start_local)*sizeT << " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;            
#endif
            MPI_Datatype loadBalanceSud;
            MPI_Type_vector(borderSizeY-loadFlow[S], (endn_locale-start_local)*sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceSud);
            MPI_Type_commit(&loadBalanceSud);
            unsigned char* bytePointerS =(unsigned char*)&regionCurr[i(start_local, localDimTotY-borderSizeY+loadFlow[S])];
            MPI_Recv(bytePointerS, 1, loadBalanceSud, nodeNeigh[S][n].getRank(), N+EXCHBORDTAG, MPI_COMM_WORLD, &status[S]);
            start_local = endn_locale-2*borderSizeX;

        }
    }
    resetDatatypesLB3();
}

template <class T>
void Space2DMpiLB3<T>::updateBorders()
{
    // cout << "scambio Bordi LB333333333" << endl;
    MPI_Status status[8];
    int sizeT = sizeof(T);

    unsigned char* bytePointerS3 =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
    MPI_Isend(bytePointerS3, 1, VerticalBordDataType, nodeNeigh[E][0].getRank(), E+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[E]);
    MPI_Request_free(&sendBord[E]);
        
    unsigned char* bytePointerS7 =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
    MPI_Isend(bytePointerS7, 1, VerticalBordDataType, nodeNeigh[W][0].getRank(), W+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[W]);
    MPI_Request_free(&sendBord[W]);

    unsigned char* bytePointerR3 = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, borderSizeY)];
    MPI_Recv(bytePointerR3, 1, VerticalBordDataType, nodeNeigh[E][0].getRank(), W+EXCHBORDTAG, MPI_COMM_WORLD, &status[E]);
       
    unsigned char* bytePointerR6 = (unsigned char*)&regionCurr[i(0, borderSizeY)];
    MPI_Recv(bytePointerR6, 1, VerticalBordDataType, nodeNeigh[W][0].getRank(), E+EXCHBORDTAG, MPI_COMM_WORLD, &status[W]);


#ifdef debug
    if(loadBalance)
        cout << "myrank " << myrank << " FINE EST AND WEST BBBBBBBBB " << endl;      
#endif  
    int start_local = borderSizeX;
    int end_local   = localDimX+borderSizeX;
    for(int n = 0; n < numNeigh[N]; n++)
    {
        int beginn_locale = nodeNeigh[N][n].getBegin()-offsetX;
        int endn_locale   = nodeNeigh[N][n].getEnd()-offsetX;

        if(start_local == endn_locale && start_local != end_local)
        {
            // if(loadBalance)
            //     cout << "myrank " << myrank << " invio bordo NordWest a " <<  nodeNeigh[N][n].getRank() << " di " << (endn_locale-start_local)*sizeT<< " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;            
            //spedizione diagonale NW
            unsigned char* bytePointerS8 =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
            MPI_Isend(bytePointerS8, 1, DiagonalBordDataType, nodeNeigh[N][n].getRank(), NW+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[NW]);
            MPI_Request_free(&sendBord[NW]);

        }else if(end_local == beginn_locale) 
        {
            // if(loadBalance)
            //     cout << "myrank " << myrank << " invio bordo NordEst a " <<  nodeNeigh[N][n].getRank() << " di " << (endn_locale-start_local)*sizeT<< " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;            
            //spedizione diagonale NE
            unsigned char* bytePointerS2 =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
            MPI_Isend(bytePointerS2, 1, DiagonalBordDataType, nodeNeigh[N][n].getRank(), NE+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[NE]);
            MPI_Request_free(&sendBord[NE]);
        }
        else 
        {
            int bufX_west = 0;
            int bufX_est = 0;

            //Devo mandare bordi X di West
            if(beginn_locale > borderSizeX)
            {
                bufX_west=borderSizeX;
            }
            
            //Devo mandare bordi X di Est
            if(endn_locale < end_local)
            {
                bufX_est=borderSizeX;
            }

            if(endn_locale > end_local)
                endn_locale = end_local;
            // if(loadBalance)
            //     cout << "myrank " << myrank << " invio bordo Nord a " << nodeNeigh[N][n].getRank() << " di " << (endn_locale-start_local)*sizeT << " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;      
            MPI_Datatype loadBalanceNord;
            MPI_Type_vector(borderSizeY, (endn_locale-start_local+bufX_west+bufX_est)*sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceNord);
            MPI_Type_commit(&loadBalanceNord);
            unsigned char* bytePointerN =(unsigned char*)&regionCurr[i(start_local-bufX_west, borderSizeY)];
            MPI_Isend(bytePointerN, 1, loadBalanceNord, nodeNeigh[N][n].getRank(), N+EXCHBORDTAG, MPI_COMM_WORLD, &statusBorderN[n]);
            MPI_Request_free(&statusBorderN[n]);
            MPI_Type_free(&loadBalanceNord);
            start_local = endn_locale;
        }

    }

    start_local = borderSizeX;

    // cout << "myrank " << myrank << "  numNeigh[S] " <<   numNeigh[S] << endl;            

    for(int n = 0; n < numNeigh[S]; n++)
    {
        int beginn_locale = nodeNeigh[S][n].getBegin()-offsetX;
        int endn_locale = nodeNeigh[S][n].getEnd()-offsetX;
        // cout << "myrank " << myrank << " vicino n " <<  nodeNeigh[S][n].getRank() << " offsetX= " << offsetX << " getBegin()= " <<  nodeNeigh[S][n].getBegin() << " getEnd() "<< nodeNeigh[S][n].getEnd() << " - beginn_locale= " << beginn_locale << " - endn_locale= " << endn_locale << " - end_local="<< end_local<< " - start_local= "<< start_local  << endl;            

        if(start_local == endn_locale && start_local != end_local)
        {
            // if(loadBalance)
            //     cout << "myrank " << myrank << " invio bordo SudWest a " <<  nodeNeigh[S][n].getRank() << " di " << (endn_locale-start_local)*sizeT<< " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;            
            //spedizione diagonale SW
            unsigned char* bytePointerS6 =(unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];
            MPI_Isend(bytePointerS6, 1, DiagonalBordDataType, nodeNeigh[S][n].getRank(), SW+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[SW]);
            MPI_Request_free(&sendBord[SW]);

        }else if(end_local == beginn_locale) 
        {
            // if(loadBalance)
            //     cout << "myrank " << myrank << " invio bordo SudEst a " <<  nodeNeigh[S][n].getRank() << " di " << (endn_locale-start_local)*sizeT<< " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;            
            //spedizione diagonale SE
            unsigned char* bytePointerS4 =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, localDimTotY - 2 * borderSizeY)];
            MPI_Isend(bytePointerS4, 1, DiagonalBordDataType, nodeNeigh[S][n].getRank(), SE+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[SE]);
            MPI_Request_free(&sendBord[SE]);
        }
        else 
        {
            int bufX_west = 0;
            int bufX_est = 0;

            //Devo mandare bordi X di West
            if(beginn_locale > borderSizeX)
            {
                bufX_west=borderSizeX;
            }
            
            //Devo mandare bordi X di Est
            if(endn_locale < end_local)
            {
                bufX_est=borderSizeX;
            }
            if(endn_locale > end_local)
                endn_locale = end_local;
            // if(loadBalance)
            //     cout << "myrank " << myrank << " invio bordo Sud a " << nodeNeigh[S][n].getRank() << " di " << (endn_locale-start_local)*sizeT << " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;      
            MPI_Datatype loadBalanceSud;
            MPI_Type_vector(borderSizeY, (endn_locale-start_local+bufX_west+bufX_est)*sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceSud);
            MPI_Type_commit(&loadBalanceSud);
            unsigned char* bytePointerS =(unsigned char*)&regionCurr[i(start_local-bufX_west, localDimTotY-2*borderSizeY)];
            MPI_Isend(bytePointerS, 1, loadBalanceSud, nodeNeigh[S][n].getRank(), S+EXCHBORDTAG, MPI_COMM_WORLD, &statusBorderS[n]);
            MPI_Request_free(&statusBorderS[n]);
            MPI_Type_free(&loadBalanceSud);
            start_local = endn_locale;

        }
    }

    start_local = borderSizeX;
    for(int n = 0; n < numNeigh[N]; n++)
    {
        int beginn_locale = nodeNeigh[N][n].getBegin()-offsetX;
        int endn_locale = nodeNeigh[N][n].getEnd()-offsetX;

        if(start_local == endn_locale && start_local != end_local)
        {
            // if(loadBalance)
            //     cout << "myrank " << myrank << " ricevuto bordo NordWest da " <<  nodeNeigh[N][n].getRank() << " di " << (endn_locale-start_local)*sizeT<< " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;            
            //ricezione diagonale NW
            unsigned char* bytePointerR7 = (unsigned char*)&regionCurr[i(0, 0)];
            MPI_Recv(bytePointerR7, 1, DiagonalBordDataType, nodeNeigh[N][n].getRank(), SE+EXCHBORDTAG, MPI_COMM_WORLD, &status[NW]); 
        }else if(end_local == beginn_locale) 
        {
            // if(loadBalance)
            //     cout << "myrank " << myrank << " ricevuto bordo NordEst da " <<  nodeNeigh[N][n].getRank() << " di " << (endn_locale-start_local)*sizeT<< " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;            
            //ricezione diagonale NE
            unsigned char* bytePointerR2 = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, 0)];
            MPI_Recv(bytePointerR2, 1, DiagonalBordDataType, nodeNeigh[N][n].getRank(), SW+EXCHBORDTAG, MPI_COMM_WORLD, &status[NE]);
        }else
        {
            int bufX_west = 0;
            int bufX_est = 0;

            //Devo mandare bordi X di West
            if(beginn_locale < borderSizeX)
            {
                bufX_west=borderSizeX;
            }
            
            //Devo mandare bordi X di Est
            if(endn_locale > end_local)
            {
                bufX_est=borderSizeX;
            }

            if(endn_locale > end_local)
                endn_locale = end_local;
            // if(loadBalance)
            //     cout << "myrank " << myrank << " ricevuto bordo Nord da " <<  nodeNeigh[N][n].getRank() << " di " << (endn_locale-start_local)*sizeT<< " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;            
            MPI_Datatype loadBalanceNord;
            MPI_Type_vector(borderSizeY, (endn_locale-start_local+bufX_west+bufX_est)*sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceNord);
            MPI_Type_commit(&loadBalanceNord);
            unsigned char* bytePointerN =(unsigned char*)&regionCurr[i(start_local-bufX_west, 0)];
            MPI_Recv(bytePointerN, 1, loadBalanceNord, nodeNeigh[N][n].getRank(), S+EXCHBORDTAG, MPI_COMM_WORLD, &status[N]);
            MPI_Type_free(&loadBalanceNord);
            start_local = endn_locale;
        }

    }

    start_local = borderSizeX;
    for(int n = 0; n < numNeigh[S]; n++)
    {
        int beginn_locale = nodeNeigh[S][n].getBegin()-offsetX;
        int endn_locale   = nodeNeigh[S][n].getEnd()-offsetX;

        if(start_local == endn_locale && start_local != end_local)
        {
            // if(loadBalance)
            //     cout << "myrank " << myrank << " ricevuto bordo SudWest da " <<  nodeNeigh[S][n].getRank() << " di " << (endn_locale-start_local)*sizeT<< " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;            
            //ricezione diagonale SW
            unsigned char* bytePointerR5 = (unsigned char*)&regionCurr[i(0, localDimTotY - borderSizeY)];
            MPI_Recv(bytePointerR5, 1, DiagonalBordDataType, nodeNeigh[S][n].getRank(), NE+EXCHBORDTAG, MPI_COMM_WORLD, &status[SW]);

        }else if(end_local == beginn_locale) 
        {
            // if(loadBalance)
            //     cout << "myrank " << myrank << " ricevuto bordo SudEst da " <<  nodeNeigh[S][n].getRank() << " di " << (endn_locale-start_local)*sizeT<< " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;            
            //ricezione diagonale SE
            unsigned char* bytePointerR4 = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, localDimTotY - borderSizeY)];
            MPI_Recv(bytePointerR4, 1, DiagonalBordDataType, nodeNeigh[S][n].getRank(), NW+EXCHBORDTAG, MPI_COMM_WORLD, &status[SE]);       

        }else
        {
            int bufX_west = 0;
            int bufX_est = 0;

            //Devo mandare bordi X di West
            if(beginn_locale < borderSizeX)
            {
                bufX_west=borderSizeX;
            }
            
            //Devo mandare bordi X di Est
            if(endn_locale > end_local)
            {
                bufX_est=borderSizeX;
            }

            if(endn_locale > end_local)
                endn_locale = end_local;
#ifdef debug
            if(loadBalance)
                cout << "myrank " << myrank << " ricevuto bordo Sud da " <<  nodeNeigh[S][n].getRank() << " di " << (endn_locale-start_local)*sizeT << " bytes con endn_locale= " << endn_locale << " start_local= "<< start_local << " sizeT = " << sizeT << endl;            
#endif
            MPI_Datatype loadBalanceSud;
            MPI_Type_vector(borderSizeY, (endn_locale-start_local+bufX_west+bufX_est)*sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceSud);
            MPI_Type_commit(&loadBalanceSud);
            unsigned char* bytePointerS =(unsigned char*)&regionCurr[i(start_local-bufX_west, localDimTotY-borderSizeY)];
            MPI_Recv(bytePointerS, 1, loadBalanceSud, nodeNeigh[S][n].getRank(), N+EXCHBORDTAG, MPI_COMM_WORLD, &status[S]);
            MPI_Type_free(&loadBalanceSud);
            start_local = endn_locale;

        }
    }
}

template <class T>
void Space2DMpiLB3<T>::sendLoadX()
{
    MPI_Status status[8];
    int sizeT = sizeof(T);

    MPI_Datatype *verDataTypeE = &VerticalBordDataType;
    MPI_Datatype *verDataTypeW = &VerticalBordDataType;

    unsigned char *bytePointerE = (unsigned char *)&regionCurr[i(localDimTotX - 2 * borderSizeX, 0)];
    unsigned char *bytePointerW = (unsigned char *)&regionCurr[i(borderSizeX, 0)];
     #ifdef debug
        cout <<  " myrank " << myrank << " sendLoadX " << " loadFlow[E] " << loadFlow[E]  << " loadFlow[W] " << loadFlow[W]<< endl;
        
     #endif
        #ifdef debug
            cout << "step " << this->stepCorrente << " myrank " << myrank << " prima  nodeNeigh[E][0].getRank() " << nodeNeigh[E][0].getRank() << endl;
        #endif
    if (loadFlow[E] > 0)
    {
        MPI_Datatype loadBalanceEst;
        MPI_Type_vector(localDimTotY, (borderSizeX + loadFlow[E]) * sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceEst);
        MPI_Type_commit(&loadBalanceEst);
        verDataTypeE = &loadBalanceEst;
        bytePointerE = (unsigned char *)&regionCurr[i(localDimTotX - 2 * borderSizeX - loadFlow[E], 0)];
        #ifdef debug
            cout << "step " << this->stepCorrente << " myrank " << myrank << " nodeNeigh[E][0].getRank() " << nodeNeigh[E][0].getRank() << endl;
        #endif
        MPI_Send(bytePointerE, 1, *verDataTypeE, nodeNeigh[E][0].getRank(), E, MPI_COMM_WORLD);
        #ifdef debug
            cout << "step " << this->stepCorrente << " myrank " << myrank << " spedito est" << endl;
        #endif
    }

    if (loadFlow[W] > 0)
    {
        MPI_Datatype loadBalanceWest;
        MPI_Type_vector(localDimTotY, (borderSizeX + loadFlow[W]) * sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceWest);
        MPI_Type_commit(&loadBalanceWest);
        verDataTypeW = &loadBalanceWest;
        MPI_Send(bytePointerW, 1, *verDataTypeW, nodeNeigh[W][0].getRank(), W, MPI_COMM_WORLD);
        #ifdef debug
            cout << "step " << this->stepCorrente << " myrank " << myrank << " spedito west" << endl;
        #endif
    }    
}

template <class T>
void Space2DMpiLB3<T>::resetDatatypesLB3(){
    int sizeT = sizeof(T);
    MPI_Type_free(&VerticalBordDataType);
    MPI_Type_vector(localDimY, this->borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &VerticalBordDataType);
    MPI_Type_commit(&VerticalBordDataType);

    MPI_Type_free(&DiagonalBordDataType);
    MPI_Type_vector(this->borderSizeY, this->borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &DiagonalBordDataType);
    MPI_Type_commit(&DiagonalBordDataType);
}

template <class T>
void Space2DMpiLB3<T>::receiveLoadX()
{
    MPI_Status status[8];
	int sizeT = sizeof(T);

    if ((loadFlow[E] != 0 || loadFlow[W] != 0))
    {
        #ifdef debug
        cout << "step " << this->stepCorrente << " myrank " << myrank << " qui"
             << " loadFlow[E]=" << loadFlow[E] << " loadFlow[W]=" << loadFlow[W] << endl;
        #endif

        MPI_Status stat;

        #ifdef debug

        cout << "step " << this->stepCorrente << " myrank " << myrank << " finiti wait" << endl;
        #endif

        offsetX += loadFlow[W];
        #ifdef debug
        cout << "loadFlow[W] = "<<loadFlow[W] << "  loadFlow[E] = " << loadFlow[E] << "    localDimX  = "<< localDimX;
        #endif
        localDimX = localDimX - (loadFlow[W] + loadFlow[E]);
        #ifdef debug
        cout << "SendSize: " << localDimX << " processo: " << myrank << " step: " << this->stepCorrente << endl;
        #endif
        int oldLocalDimTotX = localDimTotX;
        localDimTotX = localDimX + 2 * borderSizeX;

        int sizeT = sizeof(T);

        //MPI_Type_vector(borderSizeY, localDimX*sizeT, localDimTotX*sizeT, MPI_BYTE, &HorizontalBordDataType);
        MPI_Type_vector(localDimTotY, borderSizeX * sizeT, localDimTotX * sizeT, MPI_BYTE, &VerticalBordDataType);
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
                //regionNext[i(startWriteX + (x - startReadX), y)] = oldNext[y * oldLocalDimTotX + x];
            }

        delete oldCurr;
        delete oldNext;

    }

    MPI_Datatype *verDataTypeE = &VerticalBordDataType;
    MPI_Datatype *verDataTypeW = &VerticalBordDataType;

    unsigned char *bytePointerE = (unsigned char *)&regionCurr[i(localDimTotX - borderSizeX, 0)];
    unsigned char *bytePointerW = (unsigned char *)&regionCurr[i(0, 0)];

    if (loadFlow[E] < 0)
    {
        MPI_Datatype loadBalanceEst;
        MPI_Type_vector(localDimTotY, (borderSizeX - loadFlow[E]) * sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceEst);
        MPI_Type_commit(&loadBalanceEst);
        verDataTypeE = &loadBalanceEst;
        bytePointerE = (unsigned char *)&regionCurr[i(localDimTotX - borderSizeX + loadFlow[E], 0)];
        #ifdef debug
            cout << "step " << this->stepCorrente << " myrank " << myrank << " aspetto ricezione E" << endl;
        #endif
        MPI_Recv(bytePointerE, 1, *verDataTypeE, nodeNeigh[E][0].getRank(), W, MPI_COMM_WORLD, &status[E]);
        #ifdef debug
            cout << "step " << this->stepCorrente << " myrank " << myrank << " finito ricezione E" << endl;
        #endif
    }

    
    if (loadFlow[W] < 0)
    {
        MPI_Datatype loadBalanceWest;
        MPI_Type_vector(localDimTotY, (borderSizeX - loadFlow[W]) * sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceWest);
        MPI_Type_commit(&loadBalanceWest);
        verDataTypeW = &loadBalanceWest;
        //cout << "step " << stepCorrente << " myrank " << myrank << " receive border inizia, loadBalance " << loadBalance << endl;
        #ifdef debug
            cout << "step " << this->stepCorrente << " myrank " << myrank << " aspetto ricezione W" << endl;
        #endif
        MPI_Recv(bytePointerW, 1, *verDataTypeW, nodeNeigh[W][0].getRank(), E, MPI_COMM_WORLD, &status[W]);
        #ifdef debug
            cout << "step " << this->stepCorrente << " myrank " << myrank << " finito ricezione W" << endl;
        #endif
    }





    // MPI_Type_commit(&VerticalBordDataType);
    resetDatatypesLB3();    
}

inline void recalcNeighDimensionX(int*** seqsAll, LBInfo* neighTime, int nprocs, int* numSeqAll, int nNodeX)
{
#ifdef debug
    for(int n = 0; n < nprocs; n++)
    { 
        cout << " node " << n << " numSeqs = " << numSeqAll[n/nNodeX] << endl;
        for(int s = 0 ; s < numSeqAll[n/nNodeX]; s++)
        {
            cout << "node " << n << " seqs " << s << " E " << seqsAll[n][s][E]  << " W " << seqsAll[n][s][W] << endl;
        }   
    }
#endif
    for(int n = 0; n < nprocs; n++)
    {   
        cout << "n = " << n << endl;
        int newXdim = neighTime[n].getLocalDimX();
        cout << "recalcNeighDimensionX node " << n << " neighTime[n].getLocalDimX() = " << neighTime[n].getLocalDimX() << endl;

        for(int s = 0 ; s < numSeqAll[n/nNodeX]; s++)
        {
            newXdim = newXdim - seqsAll[n][s][E] - seqsAll[n][s][W];
        }
        neighTime[n].setLocalDimX(newXdim);
        cout << "recalcNeighDimensionX node " << n << " nnewXdimew = " << newXdim << endl;
    }
}

template <class T>
void Space2DMpiLB3<T>::updateNeighbourhood()
{   
    if(myrank == 0){

        int begin;
        int end;
        for(int i = 0; i < nprocs; i++)
        {
            int x = i % nNodeX;
	        int y = i / nNodeX;
        //    begin = borderSizeX + offsetX + neighTime[i].getLocalDimX();
           if(i%nNodeX == 0)
           {
               end = 0;
           }
           begin = end;
           end += neighTime[i].getLocalDimX();

           int rN = (i/nNodeX + nNodeY-1)%nNodeY;
           int rS = (i/nNodeX + 1)%nNodeY;
#ifdef debug2
        cout << "myrank " << myrank << " updateNeighbourhood " << endl;
        cout << "myrank " << myrank << " Node " << i << endl;
        cout << "myrank " << myrank << " Node " << i << " begin = " << begin << " end = " << end << endl;
#endif 
           int countS = 0;
           int numNeighS = 0;

            if( i%nNodeX == 0)
            {
                numNeighS++;
            }  

            for(int c = 0 ; c < nNodeX; c++)
            {    
                int beginNode = countS;
                int endNode = countS+neighTime[rS*nNodeX+c].getLocalDimX();
                if((beginNode >= begin && beginNode <= end) || (endNode >= begin && endNode <= end) ||
                    (begin >= beginNode && end <= endNode ))
                    numNeighS++;
                countS+=neighTime[rS*nNodeX+c].getLocalDimX();
            }

            if(i%nNodeX == nNodeX-1)
            {
                numNeighS++;
            }  
#ifdef debug2
        cout << "myrank " << myrank << " calcolo vicino Sud  nodo " << i << " = " << numNeighS << endl;
#endif           
           NeighInfo* newNeighS = new NeighInfo[numNeighS];
           int countNewNeighS=0;
           countS = 0;
            if( i%nNodeX == 0)
            {
                newNeighS[countNewNeighS].setRank(this->getRankFromCoords(x-1,y+1,nNodeX,nNodeY));
                newNeighS[countNewNeighS].setBegin(begin);
                newNeighS[countNewNeighS].setEnd(begin);
                countNewNeighS++;
            } 

           for(int c = 0 ; c < nNodeX; c++)
           {    
                int beginNode = countS;
                int endNode = countS+neighTime[rS*nNodeX+c].getLocalDimX();
                if((beginNode >= begin && beginNode <= end) || (endNode >= begin && endNode <= end) ||
                    (begin >= beginNode && end <= endNode ))
                {
                    newNeighS[countNewNeighS].setRank(rS*nNodeX+c);
                    newNeighS[countNewNeighS].setBegin(beginNode);
                    newNeighS[countNewNeighS].setEnd(endNode);
                    countNewNeighS++;
                }
                countS+=neighTime[rS*nNodeX+c].getLocalDimX();
           }
            if( i%nNodeX == nNodeX-1)
            {
                newNeighS[countNewNeighS].setRank(this->getRankFromCoords(x+1,y+1,nNodeX,nNodeY));
                newNeighS[countNewNeighS].setBegin(end);
                newNeighS[countNewNeighS].setEnd(end);
                countNewNeighS++;
            } 
#ifdef debug2
           for(int n = 0; n < numNeighS; n++)
           {
              cout << "myrank " << myrank << " vicino del Nodo " << i << " = " << newNeighS[n].getRank() << endl;
           }    
#endif  



           int countN = 0;
           int numNeighN = 0;
            if( i%nNodeX == 0)
            {
                numNeighN++;
            }
           for(int c = 0 ; c < nNodeX; c++)
           {    
                int beginNode = countN;
                int endNode = countN+neighTime[rN*nNodeX+c].getLocalDimX();
                if((beginNode >= begin && beginNode <= end) || (endNode >= begin && endNode <= end) ||
                    (begin >= beginNode && end <= endNode ))
                    numNeighN++;
                countN+=neighTime[rN*nNodeX+c].getLocalDimX();
           }
            if( i%nNodeX == nNodeX-1)
            {
                numNeighN++;
            }
#ifdef debug2
        cout << "myrank " << myrank << " calcolo vicino Nord nodo " << i << " = " << numNeighN << endl;
#endif
           
           NeighInfo* newNeighN = new NeighInfo[numNeighN];
           int countNewNeighN=0;
           countN = 0;
            if( i%nNodeX == 0)
            {
                newNeighN[countNewNeighN].setRank(this->getRankFromCoords(x-1,y-1,nNodeX,nNodeY));
                newNeighN[countNewNeighN].setBegin(begin);
                newNeighN[countNewNeighN].setEnd(begin);
                countNewNeighN++;
            }
           for(int c = 0 ; c < nNodeX; c++)
           {    
                int beginNode = countN;
                int endNode = countN+neighTime[rN*nNodeX+c].getLocalDimX();
                if((beginNode >= begin && beginNode <= end) || (endNode >= begin && endNode <= end) ||
                    (begin >= beginNode && end <= endNode ))
                {
                    newNeighN[countNewNeighN].setRank(rN*nNodeX+c);
                    newNeighN[countNewNeighN].setBegin(beginNode);
                    newNeighN[countNewNeighN].setEnd(endNode);
                    countNewNeighN++;
                }
                countN+=neighTime[rN*nNodeX+c].getLocalDimX();
           }   
            if( i%nNodeX == nNodeX-1)
            {
                newNeighN[countNewNeighN].setRank(this->getRankFromCoords(x+1,y-1,nNodeX,nNodeY));
                newNeighN[countNewNeighN].setBegin(end);
                newNeighN[countNewNeighN].setEnd(end);
                countNewNeighN++;
            }        
#ifdef debug2
           for(int n = 0; n < numNeighN; n++)
           {
              cout << "myrank " << myrank << " vicino del Nodo " << i << " = " << newNeighN[n].getRank() << endl;
           }    
#endif 


           if(i != 0)
           {
                MPI_Send(&numNeighS, 1, MPI_INT, i, SENDNUMNEIGHSTAG, MPI_COMM_WORLD);
                unsigned char* byteNodeNeighS =(unsigned char*) newNeighS;
                MPI_Send(byteNodeNeighS, sizeof(NeighInfo)*numNeighS, MPI_BYTE, i, SENDNEIGHINFOSTAG, MPI_COMM_WORLD);

                MPI_Send(&numNeighN, 1, MPI_INT, i, SENDNUMNEIGHNTAG, MPI_COMM_WORLD);
                unsigned char* byteNodeNeighN =(unsigned char*) newNeighN;
                MPI_Send(byteNodeNeighN, sizeof(NeighInfo)*numNeighN, MPI_BYTE, i, SENDNEIGHINFONTAG, MPI_COMM_WORLD); 
           }
           else{
                numNeigh[S] = numNeighS;
                delete [] nodeNeigh[S];
                nodeNeigh[S] = newNeighS;

                numNeigh[N] = numNeighN;
                delete [] nodeNeigh[N];
                nodeNeigh[N] = newNeighN;
           }

        }

    }else
    {
        MPI_Status richiesta;
        MPI_Recv(&numNeigh[S], 1, MPI_INT, 0, SENDNUMNEIGHSTAG, MPI_COMM_WORLD, &richiesta);
        delete [] nodeNeigh[S];
        nodeNeigh[S] = new NeighInfo[numNeigh[S]];
        unsigned char* bytesPointS = (unsigned char*) nodeNeigh[S];
        MPI_Recv(bytesPointS, sizeof(NeighInfo)*numNeigh[S], MPI_BYTE, 0, SENDNEIGHINFOSTAG, MPI_COMM_WORLD, &richiesta);

        MPI_Recv(&numNeigh[N], 1, MPI_INT, 0, SENDNUMNEIGHNTAG, MPI_COMM_WORLD, &richiesta);
        delete [] nodeNeigh[N];
        nodeNeigh[N] = new NeighInfo[numNeigh[N]];
        unsigned char* bytesPointN = (unsigned char*) nodeNeigh[N];
        MPI_Recv(bytesPointN, sizeof(NeighInfo)*numNeigh[N], MPI_BYTE, 0, SENDNEIGHINFONTAG, MPI_COMM_WORLD, &richiesta);

    }


}

template <class T>
void Space2DMpiLB3<T>::sendSeqs(int ***seqs, int *numSeqsAll)
{
    for(int y = 0; y < nNodeY; y++)
    {
        int numSeq = numSeqsAll[y];
        int*seqStack = new int[nNodeX*numSeq*8];  
        for(int i = 0; i < nNodeX; i++)
        {
            for(int j = 0; j < numSeq; j++)
            {
                for(int k = 0; k < 8; k++)
                {
                    // seqStack[i][j][k]=seqs[i][j][k];
                    seqStack[i*numSeq*8+j*8+k]=seqs[y*nNodeX+i][j][k];
                    // cout << "sendSeqs Node " << y*nNodeX+i << " seqs["<<y*nNodeX+i<<"]["<<j<<"]["<<k<<"]=" << seqs[y*nNodeX+i][j][k] << endl;
                }
               delete [] seqs[y*nNodeX+i][j]; 
            }
    	    delete [] seqs[y*nNodeX+i];

        }

        for(int i = 0; i < nNodeX; i++)
        {
           if(i != 0 || y != 0)
           {
                // cout << "sendSeqs Invio Seqs a " << y*nNodeX+i << endl;

                MPI_Send(&numSeq,1,MPI_INT, y*nNodeX+i, SEQNUMTAG, MPI_COMM_WORLD);
                MPI_Send(&seqStack[i*numSeq*8],8*numSeq,MPI_INT, y*nNodeX+i, SEQTAG, MPI_COMM_WORLD);
           }else
           {
                seqFlows=new int*[numSeq];
                for(int i = 0; i < numSeq; i++)
                {
                    seqFlows[i]=new int[8];
                }
        
                for(int j = 0; j < numSeq; j++)
                {
                    for(int k = 0; k < 8; k++)
                    {
                        // seqFlows[j][k]=seqStack[0][j][k];
                        seqFlows[j][k]=seqStack[j*8+k];
                    }
                }
                this->numSeq = numSeq;
           }
        }
        delete [] seqStack;   
        
    }
    delete seqs;
 
}
bool firstLB_LB3 = true;
template <class T>
void Space2DMpiLB3<T>::exchangeLoad2D()
{
        loadBalance = true;
        this->updateBorders();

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
            sendSeqs(ris);
        }else{
            this->receiveSeqs();
        }  
        // cout << "myrank " <<  myrank << " LLLLLLLLLLL PRIMA sendLoadY Y " << endl;

        for (int i = 0; i < numSeq; i++)
        {
            loadFlow[S] = seqFlows[i][S];
            loadFlow[N] = seqFlows[i][N];
            this->sendLoadY();
            // cout << "myrank " <<  myrank << " LLLLLLLLLLL DOPO sendLoadY Y " << endl;

            this->receiveLoadY();   
        }  
        // cout << "myrank " <<  myrank << " LLLLLLLLLLL DOPO receiveLoadY Y " << endl;

        // cout << "myrank " <<  myrank << " AAAAAAAAAAAAAA PRIMA updateBorders Y " << endl;
        this->updateBorders();
        // cout << "myrank " <<  myrank << " AAAAAAAAAAAAAA DOPO  updateBorders Y " << endl;

        for(int i = 0; i < numSeq; i++)
        {
            delete [] seqFlows[i];
        }
        delete [] seqFlows; 
        // cout << "myrank " <<  myrank << " Before barrier " << endl;

        MPI_Barrier(MPI_COMM_WORLD);

        // cout << "myrank " <<  myrank << " After barrier " << endl;
        if(firstLB_LB3){
        //firstLB = false;
        int *** seqsAll = NULL;
        int * numSeqAll = new int[nNodeY];
        for(int i = 0; i < nNodeY; i++){
            if(myrank == 0){
                //updateK(false)  
                float* kappa = new float[nNodeX]; 
               	buildK(kappa, &neighTime[i*nNodeX], nNodeX, 'X');   
                int***seqsOneDim = computeFlowsOnXDimension(&neighTime[i*nNodeX], nNodeX, kappa, numSeq);
#ifdef debug
                cout << " i = " << i <<endl;
                for(int n = 0; n < nNodeX; n++)
                { 
                    cout << "node " << n << " numSeq = " << numSeq << endl;
                    for(int s = 0 ; s < numSeq; s++)
                    {
                        cout << "node " << n << " seqs " << s << " E " << seqsOneDim[n][s][E]  << " W " << seqsOneDim[n][s][W] << endl;
                    }   
                }
#endif                
                numSeqAll[i] = numSeq;
                
                if(seqsAll == NULL)
                    seqsAll = seqsOneDim;
                else
                {
                    // cout << " aggiungo seqsAll riga " << i << endl;

                    int *** tmp = seqsAll;
                    
                    seqsAll = new int**[(i+1)*nNodeX];
                    for(int n = 0; n < i*nNodeX; n++)
                    {
                        seqsAll[n] = tmp[n];
                    }
                    delete [] tmp;
                    // cout << " cancellato tmp riga " << i << endl;

                    for(int n = i*nNodeX; n < (i+1)*nNodeX; n++)
                    {
                        seqsAll[n] = seqsOneDim[n-i*nNodeX];  
                    }


                    delete [] seqsOneDim;
                }
                delete []kappa;

                // cout << " calcolata riga " << i << endl;
            } 

        }
#ifdef debug
    cout << "step " << this->stepCorrente << " myrank " << myrank << " nodeNeigh[E][0].getRank() " << nodeNeigh[E][0].getRank() << endl;
#endif

        if(myrank == 0){
#ifdef debug2
                for(int i = 0; i < nprocs; i++)
                { 
                    cout << "node " << i << " localDimX " << neighTime[i].getLocalDimX() << endl;
                }
#endif 
            // cout << " prima di ricalcolato vicinato " << endl;
            // recalcNeighDimensionX(seqsAll, neighTime, nprocs, numSeqAll, nNodeX);
            // cout << " ricalcolato vicinato " << endl;

            sendSeqs(seqsAll, numSeqAll);
        }else{
            this->receiveSeqs();
        }
#ifdef debug2
        cout << "myrank " << myrank << " numSeq Andrea " << numSeq << endl;
#endif 
        for(int i = 0; i < numSeq; i++)
        {
            // cout  <<"rank  " <<myrank << " invio carico della sequenza " << i << endl;
            loadFlow[E]=seqFlows[i][E];
            loadFlow[W]=seqFlows[i][W];
            sendLoadX();
            receiveLoadX();
            // cout  <<"rank  " <<myrank << " finito carico della sequenza " << i << endl;
        }

        // cout  <<"rank  " <<myrank << " prima di updateNeighbourhood " << endl;
        updateNeighbourhood();
        // MPI_Barrier(MPI_COMM_WORLD);

        // cout  <<"rank  " <<myrank << " dopo di updateNeighbourhood "<< endl;
        this->updateBorders();

        
        // cout  <<"rank  " <<myrank << " dopo di updateBorders " << endl;
        loadBalance = false;
        
        for(int i = 0; i < numSeq; i++)
        {
            delete [] seqFlows[i];
        }
        delete [] seqFlows;
        
        
        delete [] numSeqAll;
}
            
            // MPI_Barrier(MPI_COMM_WORLD);

            
}
