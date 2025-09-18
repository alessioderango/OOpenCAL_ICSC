#ifndef SPACE2DMPILB_CPP
#define SPACE2DMPILB_CPP

#include "Space2DMpiLB.h"

//#define debug   

using namespace std;


template <class T>
Space2DMpiLB<T>::Space2DMpiLB(Config * config, char* contextExecution) : Space2DMpi<T>(config, contextExecution)
{
    bufferSizeE=0;
    bufferE=NULL;
    bufferSizeW=0;
    bufferW=NULL;

    for(int i = 0; i < 8; i++)
        loadFlow[i] =0;
       
    nodeLBManager=0;

    deltaFlow = new int[nprocs];
    seqFlows=NULL;
    neighTime = new LBInfo[nprocs];
}



template <class T>
Space2DMpiLB<T>::Space2DMpiLB(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, char* outputFileName)
    : Space2DMpi<T>(dimX, dimY, borderSizeX, borderSizeY, nNodeX, nNodeY, nsteps, outputFileName)
{
    bufferSizeE=0;
    bufferE=NULL;
    bufferSizeW=0;
    bufferW=NULL;

    for(int i = 0; i < 8; i++)
        loadFlow[i] =0;
       
    nodeLBManager=0;

    deltaFlow = new int[nprocs];
    seqFlows=NULL;
    neighTime = new LBInfo[nprocs];
}

template <class T>
void Space2DMpiLB<T>::sendTime(long time){
    lastTime = time;

    // I processi diversi dal 'master' inviano i tempi
    if (myrank>0){
        #ifdef debug
        cout << "step->" << stepCorrente << "Sono il processo: " << myrank << " Invio il tempo" << endl;
        #endif
        LBInfo info(time, localDimX, localDimY);
        unsigned char* p = (unsigned char*)&info;
        MPI_Request richiesta;
        // tutti i processi inviano le informazioni di load balance la 'master'
        
        MPI_Send(p,sizeof(LBInfo),MPI_BYTE, nodeLBManager, 800 + myrank, MPI_COMM_WORLD);
        
        #ifdef debug
        cout << "step->" << stepCorrente << "Sono il processo: " << myrank << " Ho inviato il tempo" << endl;
        #endif
    }
        
}


template <class T>
void Space2DMpiLB<T>::receiveTime(){
    MPI_Status richiesta;
    //cout << "Sono il processo: " << myrank << " Ricevo il tempo" << endl;

    // LBInfo neighTime[nprocs];
    // il master riceve i tempi dagli altri processi
    if (myrank==0){

        // il primo tempo è quello di 0 stesso
        //LBInfo neighTime[nprocs];
        neighTime[0].setTime(lastTime);
        neighTime[0].setLocalDimX(localDimX);
        neighTime[0].setLocalDimY(localDimY); 
        // cout << "Sono il processo: " << myrank << " sto ricevendo il tempo" << endl;

        // tempi egli altri processi      
        for(int i = 1; i < nprocs; i++)
        {
            unsigned char* p = (unsigned char*)&neighTime[i];
            // ricevo da tutti gli altri processi
            MPI_Recv(p,sizeof(LBInfo),MPI_BYTE, i, 800+i, MPI_COMM_WORLD, &richiesta);
        }
        // Essendo il processo 0 'master' computo i flussi passando i tempi (informaizoni per il load balance)
        //cout <<"Tempi di esecuzione (PRIMA DEL COMPUTE FLOW): " << neighTime[0].getTime() <<  " Processo: 0" << " Step: " << stepCorrente << endl;
        
        // computeFlows(neighTime);
    }
    // else{
    //     //NON essendo il processo master eseguo il compute flow, ma senza passare niente
    //     computeFlows(NULL);
    // }

    // cout << "Sono il processo: " << myrank << " Ho ricevuto il tempo" << endl;



    
}

inline void buildK(float* k, LBInfo *neighTime, int nprocs, char dimType){
	for (int i = 0; i < nprocs; i++)
	{
		if (neighTime[i].getTime() == 0)
			neighTime[i].setTime(1);
	}
	for (int i = 0; i < nprocs; i++)
	{
		k[i] = ((float)(neighTime[i].getTime())) / neighTime[i].getLocalDim(dimType); //Il tempo medio richiesto per computare la FT di una singola colonna della regione i
#ifdef debug
		cout << "k[" << i << "]=" << k[i] << endl;
#endif
	}


}

template <class T>
void Space2DMpiLB<T>::sendLoadY()
{
    MPI_Status status[8];
    int sizeT = sizeof(T);

    MPI_Datatype *horDataTypeS = &HorizontalBordDataType;
    MPI_Datatype *horDataTypeN = &HorizontalBordDataType;

    unsigned char *bytePointerS = (unsigned char *)&regionCurr[i(0, localDimTotY - 2 * borderSizeY)];
    unsigned char *bytePointerN = (unsigned char *)&regionCurr[i(0, borderSizeY)];
     #ifdef debug
        cout <<  " myrank " << myrank << " sendLoadY " << " loadFlow[S] " << loadFlow[S]  << " loadFlow[N] " << loadFlow[N]<< endl;
        
     #endif
    if (loadFlow[S] > 0)
    {
        // MPI_Datatype loadBalanceSud;
        // MPI_Type_vector(borderSizeY + loadFlow[S], localDimTotX * sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceSud);
        // MPI_Type_commit(&loadBalanceSud);
        // horDataTypeS = &loadBalanceSud;
        bytePointerS = (unsigned char *)&regionCurr[i(0, localDimTotY - 2 * borderSizeY - loadFlow[S])];
        #ifdef debug
            cout << "step " << stepCorrente << " myrank " << myrank << " sud invio a " << nodeNeighs[S] << " con tag " << S << endl;
        #endif
        // std::string s = std::to_string(myrank) + "_invio.txt";
        // FILE* f=fopen(s.c_str(), "a");
        // fprintf(f, "invio %d a S \n", myrank);
        // for(int i = 0; i < (borderSizeY + loadFlow[S])*localDimTotX*sizeT; i++)
        // {
        //     fprintf(f, "%d ", (int)bytePointerS[i]);
        // }
        // fprintf(f, "\n");
        // fclose(f);
        // MPI_Isend(bytePointerS, (borderSizeY + loadFlow[S])*localDimTotX * sizeT, MPI_BYTE, nodeNeighs[S], S, MPI_COMM_WORLD, &sendBord[S]);
        MPI_Send(bytePointerS, (borderSizeY + loadFlow[S])*localDimTotX * sizeT, MPI_BYTE, nodeNeighs[S], S+SENDLOADYTAG, MPI_COMM_WORLD);

        #ifdef debug
            cout << "step " << stepCorrente << " myrank " << myrank << " spedito sud" << endl;
        #endif
    }

    if (loadFlow[N] > 0)
    {
        #ifdef debug
            cout << "loadFlow[N] " << loadFlow[N] << " myrank " << myrank << " CREO  loadBalanceNord " << endl;
        #endif

        // MPI_Datatype loadBalanceNord;
        // MPI_Type_vector(borderSizeY + loadFlow[N], localDimTotX * sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceNord);
        // MPI_Type_commit(&loadBalanceNord);
        // horDataTypeN = &loadBalanceNord;
        #ifdef debug
            cout << "step " << stepCorrente << " myrank " << myrank << " nord invio a " << nodeNeighs[S] << " con tag " << S << endl;
        #endif
        // MPI_Isend(bytePointerN, (borderSizeY + loadFlow[N])*localDimTotX * sizeT, MPI_BYTE, nodeNeighs[N], N, MPI_COMM_WORLD, &sendBord[N]);
        MPI_Send(bytePointerN, (borderSizeY + loadFlow[N])*localDimTotX * sizeT, MPI_BYTE, nodeNeighs[N], N+SENDLOADYTAG, MPI_COMM_WORLD);

        #ifdef debug
            cout << "step " << stepCorrente << " myrank " << myrank << " spedito nord" << endl;
        #endif
    }
    //cout << "step " << stepCorrente << "myrank " << myrank << "spedito west" << endl;    
}

template <class T>
void Space2DMpiLB<T>::receiveLoadY(){

    MPI_Status status[8];
	int sizeT = sizeof(T);

    if ((loadFlow[S] != 0 || loadFlow[N] != 0))
    {
        #ifdef debug
        cout << "step " << stepCorrente << " myrank " << myrank << " qui"
             << " loadFlow[S]=" << loadFlow[S] << " loadFlow[N]=" << loadFlow[N] << endl;
        #endif

        MPI_Status stat;

        // if (loadFlow[N] > 0)
        // {
        //     #ifdef debug
        //     cout << "step " << stepCorrente << " myrank " << myrank << " aspetto invio N" << endl;
        //     #endif
        //     int err = MPI_Wait(&sendBord[N], &stat);
        //     #ifdef debug
        //     cout<< "STATUS-->" << stat.MPI_ERROR << " wait N step " << stepCorrente << " myrank " << myrank << endl;
        //     cout << "step " << stepCorrente << " myrank " << myrank << " finito inviare N" << endl;
        //     #endif
        // }
        // if (loadFlow[S] > 0)
        // {
        //     #ifdef debug

        //     cout << "step " << stepCorrente << " myrank " << myrank << " aspetto invio S" << endl;
        //     #endif
        //     int err = MPI_Wait(&sendBord[S], &stat);
        //     #ifdef debug
        //     cout<< "STATUS-->" << stat.MPI_ERROR << " wait S step " << stepCorrente << " myrank " << myrank << endl;
        //     cout << "step " << stepCorrente << " myrank " << myrank << " finito inviare S" << endl;
        //     #endif
        // }
        // sleep(3);

        #ifdef debug

        cout << "step " << stepCorrente << " myrank " << myrank << " finiti wait" << endl;
        #endif

        offsetY += loadFlow[N];
        #ifdef debug
        cout << "loadFlow[N] = "<<loadFlow[N] << "  loadFlow[S] = " << loadFlow[S] << "    localDimY  = "<< localDimY;
        #endif
        localDimY = localDimY - (loadFlow[N] + loadFlow[S]);
        #ifdef debug
        cout << "SendSize: " << localDimY << " processo: " << myrank << " step: " << stepCorrente << endl;
        #endif
        int oldLocalDimTotY = localDimTotY;
        localDimTotY = localDimY + 2 * borderSizeY;

        int sizeT = sizeof(T);

        MPI_Type_vector(borderSizeY, localDimTotX*sizeT, localDimTotX*sizeT, MPI_BYTE, &HorizontalBordDataType);
        // MPI_Type_vector(localDimY, borderSizeX * sizeT, localDimTotX * sizeT, MPI_BYTE, &VerticalBordDataType);
        // MPI_Type_vector(borderSizeY, borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &DiagonalBordDataType);
        MPI_Type_commit(&HorizontalBordDataType);
        // MPI_Type_commit(&VerticalBordDataType);
        // MPI_Type_commit(&DiagonalBordDataType);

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

    MPI_Datatype *horDataTypeS = &HorizontalBordDataType;
    MPI_Datatype *horDataTypeN = &HorizontalBordDataType;

    unsigned char *bytePointerS = (unsigned char *)&regionCurr[i(0, localDimTotY - borderSizeY)];
    unsigned char *bytePointerN = (unsigned char *)&regionCurr[i(0, 0)];

    if (loadFlow[S] < 0)
    {
        // MPI_Datatype loadBalanceSud;
        // MPI_Type_vector(borderSizeY - loadFlow[S], localDimTotX * sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceSud);
        // MPI_Type_commit(&loadBalanceSud);
        // horDataTypeS = &loadBalanceSud;
        bytePointerS = (unsigned char *)&regionCurr[i(0, localDimTotY - borderSizeY + loadFlow[S])];
        #ifdef debug
            cout << "step " << stepCorrente << " myrank " << myrank << " aspetto ricezione S da "<<nodeNeighs[S] <<" con tag "<< N+SENDLOADYTAG  << endl;
        #endif  

        MPI_Recv(bytePointerS, (borderSizeY - loadFlow[S])*localDimTotX * sizeT, MPI_BYTE, nodeNeighs[S], N+SENDLOADYTAG, MPI_COMM_WORLD, &status[S]);
        #ifdef debug
            cout << "step " << stepCorrente << " myrank " << myrank << " finito ricezione S" << endl;
        #endif
    }

    if (loadFlow[N] < 0)
    {
        cout << "myrank " << myrank << " localDimTotX = "<< localDimTotX << " localDimTotY = " << localDimTotY << endl;
        cout << "myrank " << myrank << " loadFlow[N] = "<< loadFlow[N] << " borderSizeY = " << borderSizeY << endl;
        // std::string s = std::to_string(myrank) + "_ricevo.txt";
        // FILE* f=fopen(s.c_str(), "a");
        // fprintf(f, "ricevo %d da N \n", myrank);
        // for(int i = 0; i <  (borderSizeY - loadFlow[N])*localDimTotX * sizeT; i++)
        // {
        //     fprintf(f, "%d ", (int)bytePointerN[i]);
        //     bytePointerN[i]=0;
        // }
        // fprintf(f, "\n");
        // fclose(f);
        // MPI_Datatype loadBalanceNord;
        // MPI_Type_vector(1, (borderSizeY - loadFlow[N])*localDimTotX * sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceNord);
        // MPI_Type_commit(&loadBalanceNord);
        // horDataTypeN = &loadBalanceNord;
        //cout << "step " << stepCorrente << " myrank " << myrank << " receive border inizia, loadBalance " << loadBalance << endl;
        #ifdef debug
            cout << "step " << stepCorrente << " myrank " << myrank << " aspetto ricezione N da "<<nodeNeighs[N] <<" con tag "<< S+SENDLOADYTAG  << endl;
        #endif  
        MPI_Recv(bytePointerN, (borderSizeY - loadFlow[N])*localDimTotX * sizeT, MPI_BYTE, nodeNeighs[N], S+SENDLOADYTAG, MPI_COMM_WORLD, &status[N]);
        #ifdef debug
            cout << "step " << stepCorrente << " myrank " << myrank << " finito ricezione N" << endl;
        #endif
    }

    // MPI_Type_commit(&HorizontalBordDataType);
    resetDatatypes();

}

template <class T>
void Space2DMpiLB<T>::sendLoadX()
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
    if (loadFlow[E] > 0)
    {
        MPI_Datatype loadBalanceEst;
        MPI_Type_vector(localDimTotY, (borderSizeX + loadFlow[E]) * sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceEst);
        MPI_Type_commit(&loadBalanceEst);
        verDataTypeE = &loadBalanceEst;
        bytePointerE = (unsigned char *)&regionCurr[i(localDimTotX - 2 * borderSizeX - loadFlow[E], 0)];
        MPI_Send(bytePointerE, 1, *verDataTypeE, nodeNeighs[E], E, MPI_COMM_WORLD);
        #ifdef debug
            cout << "step " << stepCorrente << " myrank " << myrank << " spedito est" << endl;
        #endif
    }

    if (loadFlow[W] > 0)
    {
        MPI_Datatype loadBalanceWest;
        MPI_Type_vector(localDimTotY, (borderSizeX + loadFlow[W]) * sizeT, localDimTotX * sizeT, MPI_BYTE, &loadBalanceWest);
        MPI_Type_commit(&loadBalanceWest);
        verDataTypeW = &loadBalanceWest;
        MPI_Send(bytePointerW, 1, *verDataTypeW, nodeNeighs[W], W, MPI_COMM_WORLD);
        #ifdef debug
            cout << "step " << stepCorrente << " myrank " << myrank << " spedito west" << endl;
        #endif
    }
}
template <class T>
void Space2DMpiLB<T>::resetDatatypes(){
    int sizeT = sizeof(T);
    MPI_Type_free(&HorizontalBordDataType);
    MPI_Type_free(&VerticalBordDataType);
    MPI_Type_free(&DiagonalBordDataType);

    MPI_Type_vector(this->borderSizeY, localDimX*sizeT, localDimTotX*sizeT, MPI_BYTE, &HorizontalBordDataType);
    MPI_Type_vector(localDimY, this->borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &VerticalBordDataType);
    MPI_Type_vector(this->borderSizeY, this->borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &DiagonalBordDataType);
    MPI_Type_commit(&HorizontalBordDataType);
    MPI_Type_commit(&VerticalBordDataType);
    MPI_Type_commit(&DiagonalBordDataType);
}

template <class T>
void Space2DMpiLB<T>::receiveLoadX(){

    MPI_Status status[8];
	int sizeT = sizeof(T);

    if ((loadFlow[E] != 0 || loadFlow[W] != 0))
    {
        #ifdef debug
        cout << "step " << stepCorrente << " myrank " << myrank << " qui"
             << " loadFlow[E]=" << loadFlow[E] << " loadFlow[W]=" << loadFlow[W] << endl;
        #endif

        MPI_Status stat;

        // if (loadFlow[W] >= 0)
        // {
        //     #ifdef debug
        //     cout << "step " << stepCorrente << " myrank " << myrank << " aspetto invio W" << endl;
        //     #endif
        //     int err = MPI_Wait(&sendBord[W], &stat);
        //     #ifdef debug
        //     cout<< "STATUS-->" << stat.MPI_ERROR << " wait W step " << stepCorrente << " myrank " << myrank << endl;
        //     cout << "step " << stepCorrente << " myrank " << myrank << " finito inviare W" << endl;
        //     #endif
        // }
        // if (loadFlow[E] >= 0)
        // {
        //     #ifdef debug

        //     cout << "step " << stepCorrente << " myrank " << myrank << " aspetto invio E" << endl;
        //     #endif
        //     int err = MPI_Wait(&sendBord[E], &stat);
        //     #ifdef debug
        //     cout<< "STATUS-->" << stat.MPI_ERROR << " wait E step " << stepCorrente << " myrank " << myrank << endl;
        //     cout << "step " << stepCorrente << " myrank " << myrank << " finito inviare E" << endl;
        //     #endif
        // }

        #ifdef debug

        cout << "step " << stepCorrente << " myrank " << myrank << " finiti wait" << endl;
        #endif

        offsetX += loadFlow[W];
        #ifdef debug
        cout << "loadFlow[W] = "<<loadFlow[W] << "  loadFlow[E] = " << loadFlow[E] << "    localDimX  = "<< localDimX;
        #endif
        localDimX = localDimX - (loadFlow[W] + loadFlow[E]);
        #ifdef debug
        cout << "SendSize: " << localDimX << " processo: " << myrank << " step: " << stepCorrente << endl;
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
            cout << "step " << stepCorrente << " myrank " << myrank << " aspetto ricezione E" << endl;
        #endif
        MPI_Recv(bytePointerE, 1, *verDataTypeE, nodeNeighs[E], W, MPI_COMM_WORLD, &status[E]);
        #ifdef debug
            cout << "step " << stepCorrente << " myrank " << myrank << " finito ricezione E" << endl;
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
            cout << "step " << stepCorrente << " myrank " << myrank << " aspetto ricezione W" << endl;
        #endif
        MPI_Recv(bytePointerW, 1, *verDataTypeW, nodeNeighs[W], E, MPI_COMM_WORLD, &status[W]);
        #ifdef debug
            cout << "step " << stepCorrente << " myrank " << myrank << " finito ricezione W" << endl;
        #endif
    }

    // MPI_Type_commit(&VerticalBordDataType);
    resetDatatypes();


}




template <class T>
void Space2DMpiLB<T>::sendBorder(bool loadBalance)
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
    if (!unidimX && unidimY){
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
void Space2DMpiLB<T>::receiveBorder(bool loadBalance)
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
    if (!unidimX && unidimY){
        receiveBorderOnXDimension(loadBalance);
    }

    
   
    if (loadBalance){
        
        for(int i = 0; i < 8; i++)
        {
            loadFlow[i]=0;
        }
        
    }
       
}

// #include "../../Models/Life/Parameter.h"
// template class Space2DMpiLB<Parameter>;

//template <class T>
//int *** Space2DMpiLB<T>::c:alcSeqFlows(int ** loadFlows,LBInfo* nodesInformations, int& numSeq){
inline int *** calcSeqFlows(int ** loadFlows,LBInfo* nodesInformations, int& numSeq, int nprocs, int next, int prev, char dimType){
    
    #ifdef debug2
    cout << "/******************* CALCOLO SEQUENZE **********************/" << endl;
    for(int i = 0; i < nprocs; i++)
    {
        cout<< "node " << i << " dimensione "<< nodesInformations[i].getLocalDim(dimType) << " tempo " << nodesInformations[i].getTime() << " loadFlow next " << loadFlows[i][next] << " loadFlow prev " << loadFlows[i][prev] << endl;
    }
    #endif
    numSeq=0;
    vector<int**> flowsAtStep;
    bool esci=false;
    while (!esci){

        int ** nloadFlow= new int*[nprocs];
        for (int n = 0; n < nprocs; n++)
        {
            nloadFlow[n]=new int[8];
        }
        
        nloadFlow[0][prev]=0;
        nloadFlow[nprocs-1][next]=0;
        /*if (numSeq>0){
            nodesInformations[nprocs-1].setLocalDimX(nodesInformations[nprocs-1].getLocalDimX()-flowsAtStep[numSeq-1][nprocs-1][next]);
            nodesInformations[nprocs-1].setLocalDimX(nodesInformations[nprocs-1].getLocalDimX()-flowsAtStep[numSeq-1][nprocs-1][prev]);
        }
	    */
        for (int i = 0; i < nprocs; i++)
        {
            if (numSeq>0){
                #ifdef debug2
                cout << "seq num" << numSeq << " nodo " << i << " vecchia dim " << nodesInformations[i].getLocalDim(dimType) << endl;
                #endif
                nodesInformations[i].setLocalDim(dimType, nodesInformations[i].getLocalDim(dimType)-flowsAtStep[numSeq-1][i][next]);
                nodesInformations[i].setLocalDim(dimType, nodesInformations[i].getLocalDim(dimType)-flowsAtStep[numSeq-1][i][prev]);
                #ifdef debug2
                cout << "seq num" << numSeq << " nodo " << i << " nuova dim " << nodesInformations[i].getLocalDim(dimType) << endl;
                #endif
            }
	    }
        for (int i = 0; i < nprocs-1; i++)
   	    {	
	        int flow; 
            if (loadFlows[i][next]>0){
                flow = loadFlows[i][next];
                //cout << "nodo " << i << " flow " <<flow << " dimNode "
                if (flow>nodesInformations[i].getLocalDim(dimType))
                    flow=nodesInformations[i].getLocalDim(dimType);
            } else{
                flow = loadFlows[i][next];
                if (-flow>nodesInformations[i+1].getLocalDim(dimType))
                    flow=-nodesInformations[i+1].getLocalDim(dimType);
            }
            nloadFlow[i][next]=flow;
            nloadFlow[i+1][prev]=-flow;
            loadFlows[i][next]-=flow;
            loadFlows[i+1][prev]+=flow;
            #ifdef debug2
            cout << "seq num" << numSeq << " node " << i << " next " << nloadFlow[i][next] << " prev " << nloadFlow[i][prev] << endl;
            #endif
        }
        flowsAtStep.push_back(nloadFlow);
        
        // condizione di uscita
        esci=true;
        for (int n = 0; n < nprocs; n++)
        {
            //cout << "seq " << numSeq << " node " << n << " E " << loadFlows[n][next] << " W " << loadFlows[n][prev] << endl;
            if (loadFlows[n][next]>0 || loadFlows[n][prev]>0){
                esci=false;
            }
        }
        
        
        numSeq++;
    }

    for (int i = 0; i < nprocs; i++)
    {
        #ifdef debug2
        cout << "seq num" << numSeq << " nodo " << i << " vecchia dim " << nodesInformations[i].getLocalDim(dimType) << endl;
        #endif
        nodesInformations[i].setLocalDim(dimType, nodesInformations[i].getLocalDim(dimType)-flowsAtStep[numSeq-1][i][next]);
        nodesInformations[i].setLocalDim(dimType, nodesInformations[i].getLocalDim(dimType)-flowsAtStep[numSeq-1][i][prev]);
        #ifdef debug2
        cout << "seq num" << numSeq << " nodo " << i << " nuova dim " << nodesInformations[i].getLocalDim(dimType) << endl;
        #endif
	}

    int *** ris = new int**[nprocs];
    for (int n = 0; n < nprocs; n++){
        ris[n]=new int*[numSeq];
        for (int i = 0; i < numSeq; i++)
        {
            ris[n][i]=new int[8];
            ris[n][i][next]=flowsAtStep[i][n][next];
            ris[n][i][prev]=flowsAtStep[i][n][prev];
            #ifdef debug2
            cout << "seq " << i << " nodo " << n << " next " << flowsAtStep[i][n][next] << " prev " << flowsAtStep[i][n][prev] << endl;
            #endif
        }
        
    }
    #ifdef debug2
    cout << "/******************* FINE CALCOLO SEQUENZE **********************/" << endl;
    #endif

//  AddedToday23012020
    for(int i = 0; i < flowsAtStep.size();i++){
	for(int n = 0; n < nprocs; n++)
	{
		delete [] flowsAtStep[i][n];
	}
	delete [] flowsAtStep[i];
    }
	

    return ris;
}

inline int ***calcSeqFlows_X(int **loadFlows, LBInfo *nodesInformations, int &numSeq, int nprocs)
{
    return calcSeqFlows(loadFlows, nodesInformations, numSeq, nprocs, E, W, 'X');
}

inline int ***calcSeqFlows_Y(int **loadFlows, LBInfo *nodesInformations, int &numSeq, int nprocs)
{
    return calcSeqFlows(loadFlows, nodesInformations, numSeq, nprocs, S, N, 'Y');
}

inline void fixZeroPartition(LBInfo * neighTime,char dimType, int nprocs, float* deltax)
{
  int totDim = 0;
  int * newDimCopy = new int[nprocs];
  for (int i = 0; i < nprocs; i++)
  {
    totDim += neighTime[i].getLocalDim(dimType);
    if(i == 0)
      newDimCopy[i] = neighTime[i].getLocalDim(dimType) - (int)deltax[i];
    else
      if(i == nprocs-1)
        newDimCopy[i] = neighTime[i].getLocalDim(dimType) + (int)deltax[i-1];
      else
        newDimCopy[i] = neighTime[i].getLocalDim(dimType) - (int)deltax[i] + (int)deltax[i-1];
 
  }

  int somma = 0;
  for(int i = 0; i < nprocs; i++)
  {

    if(newDimCopy[i] == 0)
    {
      if(totDim - somma <= (nprocs-1) - i)
      {
        int j = i-1;
        deltax[j]++;
        newDimCopy[j]--;
        newDimCopy[j+1]++;

        while(newDimCopy[j] == 0)
        {
          j--;
          deltax[j]++;
          newDimCopy[j]--;
          newDimCopy[j+1]++;
        }
      }
      else{
        deltax[i]--;
        newDimCopy[i]++;
        newDimCopy[i+1]--;
      }
    }
    somma += newDimCopy[i];
  }

  delete [] newDimCopy;

}


inline int ** calcFlows(LBInfo* neighTime, int nprocs, float* kappa, int next, int prev, char dimType){
    // float * k = new float[nprocs];
    
    // for(int i = 0; i < nprocs; i++)
    // {
    //     if (neighTime[i].getTime() == 0)
    //         neighTime[i].setTime(1); 
    // }
   
    float kmax = 0;
    for(int i = 0; i < nprocs; i++)
    {
        // k[i] = ((float)(neighTime[i].getTime()))/neighTime[i].getLocalDimX();
        // if (k[i]>kmax)
        //     kmax=k[i];
        if (kappa[i]>kmax)
            kmax=kappa[i];
        #ifdef debug
        cout<< "kappa[" << i << "]=" << kappa[i] <<endl;
        #endif
    }
    float * c = new float[nprocs];
    float * Scap = new float[nprocs];

    for(int i = 0; i < nprocs; i++)
    {
        c[i] = kmax/kappa[i];
        Scap[i]=((float)(neighTime[i].getLocalDim(dimType)))/c[i];
    }

    float * t = new float[nprocs-1];
    for(int i = 0; i < nprocs-1; i++)
    {
        t[i] = - (i+1)*Scap[i+1];
        float sum = 0;
        for(int j = 0; j <= i; j++)
        {
            sum+=Scap[j];
        }
        t[i]+=sum;
    }

    float * deltaCapx = new float[nprocs-1];
    for(int i = 0; i < nprocs-1; i++)
    {
        deltaCapx[i] = t[i]/(i+2);
        float sum = 0;
        for(int j = i+1; j < nprocs-1; j++){
            sum += ((i+1)*t[j])/((j+1)*(j+2));
        }
        deltaCapx[i] += sum;
        #ifdef debug
        cout<< "deltaCapx[" << i << "]=" << deltaCapx[i] <<endl;
        #endif
    }
    
    float * deltax = new float[nprocs-1];
    for(int k = 0; k < nprocs-1; k++)
    {
        if (deltaCapx[k]>=0) {
            if (deltaCapx[k]<=Scap[k])
               deltax[k] = c[k]*deltaCapx[k];
            else {
                float sum = Scap[k];
                int i=0;
                while (sum + Scap[k-i-1]<deltaCapx[k]){
                    sum += Scap[k-i-1];
                    i++;
                }
                deltax[k] = c[k-i-1]*(deltaCapx[k] - sum);
                float sum1 = 0;
                for(int j = k-i; j <= k; j++)
                {
                    sum1 += c[j]*Scap[j];
                }
                deltax[k] += sum1;
            }
        } else {
            if (-deltaCapx[k]<=Scap[k+1])
               deltax[k] = c[k+1]*deltaCapx[k];
            else {
                float sum = Scap[k+1];
                int i=0;
                while (sum + Scap[k+i+2]<-deltaCapx[k]){
                    sum += Scap[k+i+2];
                    i++;
                }
                deltax[k] = c[k+i+2]*(-deltaCapx[k] - sum);
                float sum1 = 0;
                for(int j = k+1; j <= k+i+1; j++)
                {
                    sum1 += c[j]*Scap[j];
                }
                deltax[k] += sum1;
                deltax[k] = -deltax[k];
            }
        }
        #ifdef debug   
        cout<< "deltax[" << k << "]=" << deltax[k] <<endl;
        #endif
    }

    fixZeroPartition(neighTime, dimType, nprocs, deltax);

    int ** ris = new int*[nprocs];
    
    for(int n = 1; n < nprocs-1; n++){
        ris[n] = new int[8];
        ris[n][next] = deltax[n];
        ris[n][prev] = -deltax[n-1];
    }
    ris[0] = new int[8];
    ris[0][next]=deltax[0];
    ris[0][prev]=0;
    ris[nprocs-1] = new int[8];
    ris[nprocs-1][next]=0;
    ris[nprocs-1][prev]=-deltax[nprocs-2];

    #ifdef debug2
    cout << "logFlussi elapsed time" << endl; 
    cout << "logFlussi "; 
    for(int n = 0; n < nprocs; n++)
    {
        cout <<  neighTime[n].getTime()<< " ";
    }
    cout << endl;
    cout << "logFlussi vecchie dimensioni" << endl; 
    cout << "logFlussi "; 
    for(int n = 0; n < nprocs; n++)
    {
        cout <<  neighTime[n].getLocalDim(dimType)<< " ";
    }

    cout << endl;

    cout << "logFlussi deltax" << endl;
    cout << "logFlussi ";
    for(int n = 0; n < nprocs-1; n++){
        cout  << deltax[n]<<" ";
    }
    cout << endl;

    cout << "logFlussi nuove dimensioni" << endl;
    cout << "logFlussi ";
    for(int n = 0; n < nprocs; n++)
    {
        cout  << neighTime[n].getLocalDim(dimType)-ris[n][next] - ris[n][prev]<< " ";
    }
    cout << endl;
    #endif
    
    // delete [] k;
    delete [] c;
    delete [] Scap; 
    delete [] t;
    delete [] deltaCapx;
    delete [] deltax;
    
    return ris;
}

inline int **calcFlows_X(LBInfo *neighTime, int nprocs, float* k)
{
    return calcFlows(neighTime, nprocs, k, E, W, 'X');
}

inline int **calcFlows_Y(LBInfo *neighTime, int nprocs, float* k)
{
    return calcFlows(neighTime, nprocs, k, S, N, 'Y');
}

inline int*** computeFlowsOnYDimension(LBInfo* neighTime, int nprocs, float*k, int &numSeq ){
        #ifdef debug
        cout<< "logFlussi ----------------------------" << endl;
        #endif
        int** allNodesFlows = calcFlows_Y(neighTime, nprocs, k);
        
        int*** seqs = calcSeqFlows_Y(allNodesFlows, neighTime, numSeq, nprocs);
        for(int i = 0; i < nprocs; i++)
        {
		delete [] allNodesFlows[i];
	    }
	    delete allNodesFlows;

        return seqs;
}

// For Nx1 load balance (PRECEDENTE SE QUALCOSA VA STORTO
// SCOMMENTARE QUESTO E COMMENTARE L'ALTRO,
// SE SI VUOLE IL COMPUTE FLOW (SULLE X) VECCHIO FUNZIONANTE
inline int*** computeFlowsOnXDimension(LBInfo* neighTime, int nprocs, float*k, int &numSeq ){
        #ifdef debug
        cout<< "logFlussi ----------------------------" << endl;
        #endif
        int** allNodesFlows = calcFlows_X(neighTime, nprocs, k);
        
        int*** seqs = calcSeqFlows_X(allNodesFlows, neighTime, numSeq, nprocs);
        for(int i = 0; i < nprocs; i++)
        {
		delete [] allNodesFlows[i];
	    }
	    delete allNodesFlows;

        return seqs;
}
    
template <class T>
void Space2DMpiLB<T>::exchangeLoad2D(){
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
                        LBInfo lbInfo(time, neighTime[j].getLocalDimX(), neighTime[j].getLocalDimY());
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
                    sendSeqs(ris);
                }else{
                    receiveSeqs();
                }  

                // MPI_Barrier(MPI_COMM_WORLD);
                for (int i = 0; i < numSeq; i++)
                {
                    loadFlow[E] = seqFlows[i][E];
                    loadFlow[W] = seqFlows[i][W];
                    sendLoadX();
                    receiveLoadX();   
                }      
                this->updateBorders();

}

template <class T>
void Space2DMpiLB<T>::getNodeNeighbours()
{
    this->getNodeNeighbours();
}

template <class T>
void Space2DMpiLB<T>::exchangeBorder(bool loadBalance){
    if (!loadBalance){
        this->updateBorders();
    } else {
        

        if(unidimY)
        {
            if(myrank == 0){
                //updateK(false)  
                float* kappa = new float[nprocs]; 
               	buildK(kappa, neighTime, nprocs, 'X');   
                int***seqsOneDim = computeFlowsOnXDimension(neighTime, nNodeX, kappa, numSeq);
                sendSeqs(seqsOneDim);
                delete []kappa;
            }else{
                receiveSeqs();
            }  
            for(int i = 0; i < numSeq; i++)
            {
                loadFlow[E]=seqFlows[i][E];
                loadFlow[W]=seqFlows[i][W];
                sendLoadX();
                receiveLoadX();
            }
            this->updateBorders();
            for(int i = 0; i < numSeq; i++)
            {
                delete [] seqFlows[i];
            }
            delete [] seqFlows;

        }

        if(unidimX)
        {
            if(myrank == 0){
                //updateK(false)  
                float* kappa = new float[nprocs]; 
               	buildK(kappa, neighTime, nprocs, 'Y');   
                int***seqsOneDim = computeFlowsOnYDimension(neighTime, nNodeY, kappa, numSeq);
                sendSeqs(seqsOneDim);
                delete []kappa;
            }else{
                receiveSeqs();
            }  

            // cout << " rank " << myrank << " ricevuto sequenze" << endl;

            for(int i = 0; i < numSeq; i++)
            {
                loadFlow[S]=seqFlows[i][S];
                loadFlow[N]=seqFlows[i][N];
                sendLoadY();
                receiveLoadY();
            }
            this->updateBorders();
            for(int i = 0; i < numSeq; i++)
            {
                delete [] seqFlows[i];
            }
            delete [] seqFlows;

        }

        if(!unidimX && !unidimY)
        {
            exchangeLoad2D();
        }
        
    }
}


template <class T>
void Space2DMpiLB<T>::sendSeqs(int ***seqs)
{
    int*seqStack = new int[nprocs*numSeq*8];  
    // int seqStack[nprocs][numSeq][8];
        for(int i = 0; i < nprocs; i++)
        {
            for(int j = 0; j < numSeq; j++)
            {
                for(int k = 0; k < 8; k++)
                {
                    // seqStack[i][j][k]=seqs[i][j][k];
                    seqStack[i*numSeq*8+j*8+k]=seqs[i][j][k];
                    // cout << " Node " << i << " seqs["<<i<<"]["<<j<<"]["<<k<<"]=" << seqs[i][j][k] << endl;
                }
               delete [] seqs[i][j]; 
            }
	    delete [] seqs[i];
            
        }
	delete seqs;
	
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
        
    for(int i = 1; i < nprocs; i++)
    {
       MPI_Send(&numSeq,1,MPI_INT, i, SEQNUMTAG, MPI_COMM_WORLD);
       MPI_Send(&seqStack[i*numSeq*8],8*numSeq,MPI_INT, i, SEQTAG, MPI_COMM_WORLD); //19
    }
    delete [] seqStack;    
}

template <class T>
void Space2DMpiLB<T>::receiveSeqs()
{
    MPI_Status richiesta;
        
    MPI_Recv(&numSeq,1,MPI_INT, 0, SEQNUMTAG, MPI_COMM_WORLD, &richiesta);
    // int flows[numSeq][8];
    int *flows = new int[8*numSeq];
#ifdef debug
            cout << "receiveSeqs myrank " << myrank << " numSeq = "<< numSeq << endl;
#endif
    MPI_Recv(flows,8*numSeq,MPI_INT, 0, SEQTAG, MPI_COMM_WORLD, &richiesta);
    seqFlows=new int*[numSeq];
    for(int i = 0; i < numSeq; i++)
    {
        seqFlows[i]=new int[8];
    }
    for(int j = 0; j < numSeq; j++)
    {
        for(int k = 0; k < 8; k++)
        {
            // seqFlows[j][k]=flows[j][k];
            seqFlows[j][k]=flows[j*8+k];

        }
#ifdef debug
            cout << "receiveSeqs myrank " << myrank << " seqFlows["<< j << "][E]=" << seqFlows[j][E]<< " seqFlows["<< j << "][W]=" << seqFlows[j][W] << endl;
#endif
    }    

    delete [] flows;
}





template <class T>
void Space2DMpiLB<T>::sendBorderOnXDimension(bool loadBalance){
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
        {
            MPI_Isend(bytePointerE, 1, *verDataTypeE, nodeNeighs[E], E, MPI_COMM_WORLD, &sendBord[E]);
            MPI_Request_free(&sendBord[E]);
        }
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
		bufferSizeW=0;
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
		bufferSizeE=0;
            }
            #ifdef debug
            cout << "bufferSizeE " << bufferSizeE << " MPI_BSEND_OVERHEAD " << MPI_BSEND_OVERHEAD << " myrank " << myrank << " prima attach E" << endl;
            #endif
            bufferSizeE = (localDimY * borderSizeX * sizeT + MPI_BSEND_OVERHEAD) *10;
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
        {
            MPI_Isend(bytePointerW, 1, *verDataTypeW, nodeNeighs[W], W, MPI_COMM_WORLD, &sendBord[W]);
            MPI_Request_free(&sendBord[W]);
        }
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
		bufferSizeW=0;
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
		bufferSizeE=0;
            }
            #ifdef debug
            cout << "bufferSizeW " << bufferSizeW << " MPI_BSEND_OVERHEAD " << MPI_BSEND_OVERHEAD << " myrank " << myrank << " prima attach W" << endl;
            #endif
            bufferSizeW = (localDimY * borderSizeX * sizeT + MPI_BSEND_OVERHEAD)*10;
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
void Space2DMpiLB<T>::receiveBorderOnXDimension(bool loadBalance){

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
            cout<< "STATUS-->" << stat.MPI_ERROR << " wait W step " << stepCorrente << " myrank " << myrank << endl;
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
            cout<< "STATUS-->" << stat.MPI_ERROR << " wait E step " << stepCorrente << " myrank " << myrank << endl;
            cout << "step " << stepCorrente << " myrank " << myrank << " finito inviare E" << endl;
            #endif
        }

        #ifdef debug

        cout << "step " << stepCorrente << " myrank " << myrank << " finiti wait" << endl;
        #endif

        offsetX += loadFlow[W];
        #ifdef debug
        cout << "loadFlow[W] = "<<loadFlow[W] << "  loadFlow[E] = " << loadFlow[E] << "    localDimX  = "<< localDimX;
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
                //regionNext[i(startWriteX + (x - startReadX), y)] = oldNext[y * oldLocalDimTotX + x];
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

     LBInfo v[4];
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




#endif












