#include "Space2DMpiLB.h"


using namespace std;



template <class T>
Space2DMpiLB<T>::Space2DMpiLB(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps)
    : Space2DMpi<T>(dimX, dimY, borderSizeX, borderSizeY, nNodeX, nNodeY, nsteps)
{
}

template <class T>
void Space2DMpiLB<T>::sendTime(long time){
   lastTime = time;
    MPI_Request richiesta;
    if (!unidimY){
        MPI_Isend(&time,1,MPI_LONG, this->nodeNeighs[this->N], this->N, MPI_COMM_WORLD, &richiesta);
        MPI_Isend(&time,1,MPI_LONG, this->nodeNeighs[this->S], this->S, MPI_COMM_WORLD, &richiesta);
    }
    if (!unidimX){
        MPI_Isend(&time,1,MPI_LONG, this->nodeNeighs[this->E], this->E, MPI_COMM_WORLD, &richiesta);
        MPI_Isend(&time,1,MPI_LONG, this->nodeNeighs[this->W], this->W, MPI_COMM_WORLD, &richiesta);
    }
        
}

template <class T>
void Space2DMpiLB<T>::computeFlows(long* neighTime){
    if (myrank < nprocs -1)
        loadFlow[E]=-2;
    if (myrank>0)
        loadFlow[W]=2;
}

template <class T>
void Space2DMpiLB<T>::receiveTime(){
    MPI_Status richiesta;

    long neighTime[8];
    if (!unidimY){
        MPI_Recv(&neighTime[N],1,MPI_LONG, this->nodeNeighs[this->N], this->S, MPI_COMM_WORLD, &richiesta);
        MPI_Recv(&neighTime[S],1,MPI_LONG, this->nodeNeighs[this->S], this->N, MPI_COMM_WORLD, &richiesta);
    }
    if (!unidimX){
        MPI_Recv(&neighTime[E],1,MPI_LONG, this->nodeNeighs[this->E], this->W, MPI_COMM_WORLD, &richiesta);
        MPI_Recv(&neighTime[W],1,MPI_LONG, this->nodeNeighs[this->W], this->E, MPI_COMM_WORLD, &richiesta);
    }
      
    computeFlows(neighTime);

}

template <class T>
void Space2DMpiLB<T>::sendBorder(bool loadBalance)
{
	MPI_Status status[8];
    int sizeT = sizeof(T);
    
	
    if (!unidimY){
        unsigned char* bytePointerS1 =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
        MPI_Isend(bytePointerS1, 1, HorizontalBordDataType, nodeNeighs[N], N, MPI_COMM_WORLD, &sendBord[N]);
    
        unsigned char* bytePointerS5 = (unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];  
        MPI_Isend(bytePointerS5, 1, HorizontalBordDataType, nodeNeighs[S], S, MPI_COMM_WORLD, &sendBord[S]);
    }

    

    if (!unidimX){

        

        MPI_Datatype* verDataType = &VerticalBordDataType;

        unsigned char* bytePointerS3 =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
        unsigned char* bytePointerS7 =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];


        if (loadBalance && loadFlow[E]>0){
            MPI_Datatype loadBalanceEst;
            MPI_Type_vector(localDimY, (borderSizeX+loadFlow[E])*sizeT, localDimTotX*sizeT, MPI_BYTE, &loadBalanceEst);
            MPI_Type_commit(&loadBalanceEst);
            verDataType = &loadBalanceEst;
            bytePointerS3 =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX - loadFlow[E], borderSizeY)];
        }

        if (loadBalance && loadFlow[W]>0){
            MPI_Datatype loadBalanceWest;
            MPI_Type_vector(localDimY, (borderSizeX+loadFlow[W])*sizeT, localDimTotX*sizeT, MPI_BYTE, &loadBalanceWest);
            MPI_Type_commit(&loadBalanceWest);
            verDataType = &loadBalanceWest;
        }
        //unsigned char* bytePointerS3 =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
        if (loadFlow[E]>=0)
            MPI_Isend(bytePointerS3, 1, *verDataType, nodeNeighs[E], E, MPI_COMM_WORLD, &sendBord[E]);
        // MPI_Status stat;
        // MPI_Wait(&sendBord[E],&stat);
        // cout << "spedito est" << endl;
        //unsigned char* bytePointerS7 =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
        if (loadFlow[W]>=0)
            MPI_Isend(bytePointerS7, 1, *verDataType, nodeNeighs[W], W, MPI_COMM_WORLD, &sendBord[W]);
        // cout << "spedito west" << endl;
        

    }

    if (!unidimX && !unidimY){
        unsigned char* bytePointerS2 =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
        MPI_Isend(bytePointerS2, 1, DiagonalBordDataType, nodeNeighs[NE], NE, MPI_COMM_WORLD, &sendBord[NE]);
        
        unsigned char* bytePointerS4 =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, localDimTotY - 2 * borderSizeY)];
        MPI_Isend(bytePointerS4, 1, DiagonalBordDataType, nodeNeighs[SE], SE, MPI_COMM_WORLD, &sendBord[SE]);
            
        unsigned char* bytePointerS6 =(unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];
        MPI_Isend(bytePointerS6, 1, DiagonalBordDataType, nodeNeighs[SW], SW, MPI_COMM_WORLD, &sendBord[SW]);
        
        unsigned char* bytePointerS8 =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
        MPI_Isend(bytePointerS8, 1, DiagonalBordDataType, nodeNeighs[NW], NW, MPI_COMM_WORLD, &sendBord[NW]);
    }
}
 
template <class T>
void Space2DMpiLB<T>::receiveBorder(bool loadBalance)
{
    MPI_Status status[8];
	int sizeT = sizeof(T);

	if (!unidimY){
        unsigned char* bytePointerR1 = (unsigned char*)&regionCurr[i(borderSizeX, 0)];
        MPI_Recv(bytePointerR1, 1, HorizontalBordDataType, nodeNeighs[N], S, MPI_COMM_WORLD, &status[N]);
        
        unsigned char* bytePointerR8 = (unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - borderSizeY)];
        MPI_Recv(bytePointerR8, 1, HorizontalBordDataType, nodeNeighs[S], N, MPI_COMM_WORLD, &status[S]);
    }

    if (!unidimX){

         if (loadBalance && (loadFlow[E]!= 0 || loadFlow[W]!=0 )){
             
            MPI_Status stat;
            MPI_Wait(&sendBord[E],&stat);
           
            MPI_Wait(&sendBord[W],&stat);


            offsetX += loadFlow[W] ;
            localDimX = localDimX - (loadFlow[W] + loadFlow[E]);
            int oldLocalDimTotX = localDimTotX;
            localDimTotX = localDimX + 2 * borderSizeX;
            
             
            int sizeT = sizeof(T);
       
            //MPI_Type_vector(borderSizeY, localDimX*sizeT, localDimTotX*sizeT, MPI_BYTE, &HorizontalBordDataType);
            MPI_Type_vector(localDimY, borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &VerticalBordDataType);
           // MPI_Type_vector(borderSizeY, borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &DiagonalBordDataType);
           // MPI_Type_commit(&HorizontalBordDataType);
            MPI_Type_commit(&VerticalBordDataType);
           // MPI_Type_commit(&DiagonalBordDataType);

            

            // fare copia profonda

            T* oldCurr = regionCurr;
            T* oldNext = regionNext;
            
            regionCurr = new T[localDimTotX * localDimTotY];
            regionNext = new T[localDimTotX * localDimTotY];

            

            int startReadX, endReadX, startWriteX;

            if (loadFlow[W]>0){
                startReadX = loadFlow[W];
                startWriteX = 0;
            } else {
                startReadX = borderSizeX;
                startWriteX = borderSizeX-loadFlow[W];
            }
            if (loadFlow[E]>0){
                endReadX = oldLocalDimTotX - loadFlow[E];
            } else {
                endReadX = oldLocalDimTotX - borderSizeX;
            }
            
            // if (myrank==0){
            //     cout << "step " << stepCorrente << " startReadX " << startReadX << endl;
            //     cout << "startReadX " << startReadX << endl;
            //     cout << "startWriteX " << startWriteX << endl;
            //     cout << "endReadX " << endReadX << endl;
              
            // }
            
            

            for (int y = 0;y<localDimTotY;y++)
                for (int x=startReadX; x<endReadX; x++){
                    regionCurr[i(startWriteX+(x-startReadX),y)] = oldCurr[y*oldLocalDimTotX+x];
                }
                
            delete oldCurr;
            delete oldNext;

            
            // MPI_Type_vector(localDimY, borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &VerticalBordDataType);
            // MPI_Type_commit(&VerticalBordDataType);
        
           
        }


        MPI_Datatype* verDataType = &VerticalBordDataType;

        unsigned char* bytePointerR3 =(unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, borderSizeY)];
        unsigned char* bytePointerR6 =(unsigned char*)&regionCurr[i(0, borderSizeY)];

        if (loadBalance && loadFlow[E]<0){
            MPI_Datatype loadBalanceEst;
            MPI_Type_vector(localDimY, (borderSizeX-loadFlow[E])*sizeT, localDimTotX*sizeT, MPI_BYTE, &loadBalanceEst);
            MPI_Type_commit(&loadBalanceEst);
            verDataType = &loadBalanceEst;
            bytePointerR3 =(unsigned char*)&regionCurr[i(localDimTotX - borderSizeX + loadFlow[E], borderSizeY)];
        }

        if (loadBalance && loadFlow[W]<0){
            MPI_Datatype loadBalanceWest;
            MPI_Type_vector(localDimY, (borderSizeX-loadFlow[W])*sizeT, localDimTotX*sizeT, MPI_BYTE, &loadBalanceWest);
            MPI_Type_commit(&loadBalanceWest);
            verDataType = &loadBalanceWest;
        }

        if (loadFlow[E]<=0){
            MPI_Recv(bytePointerR3, 1, *verDataType, nodeNeighs[E], W, MPI_COMM_WORLD, &status[E]);
            
        }

        if (loadFlow[W]<=0){
            MPI_Recv(bytePointerR6, 1, *verDataType, nodeNeighs[W], E, MPI_COMM_WORLD, &status[W]);
           
        }

        //unsigned char* bytePointerR3 = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, borderSizeY)];
        
        //unsigned char* bytePointerR6 = (unsigned char*)&regionCurr[i(0, borderSizeY)];
       
    }

    if (!unidimX && !unidimY){
        unsigned char* bytePointerR2 = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, 0)];
        MPI_Recv(bytePointerR2, 1, DiagonalBordDataType, nodeNeighs[NE], SW, MPI_COMM_WORLD, &status[NE]);
        
        unsigned char* bytePointerR4 = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, localDimTotY - borderSizeY)];
        MPI_Recv(bytePointerR4, 1, DiagonalBordDataType, nodeNeighs[SE], NW, MPI_COMM_WORLD, &status[SE]);
        
        unsigned char* bytePointerR5 = (unsigned char*)&regionCurr[i(0, localDimTotY - borderSizeY)];
        MPI_Recv(bytePointerR5, 1, DiagonalBordDataType, nodeNeighs[SW], NE, MPI_COMM_WORLD, &status[SW]);
        
        unsigned char* bytePointerR7 = (unsigned char*)&regionCurr[i(0, 0)];
        MPI_Recv(bytePointerR7, 1, DiagonalBordDataType, nodeNeighs[NW], SE, MPI_COMM_WORLD, &status[NW]);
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
