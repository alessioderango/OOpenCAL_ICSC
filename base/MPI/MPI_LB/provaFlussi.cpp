// #include "LBInfo.h"
// #include <iostream>
// #include<vector>
// #include<cmath>
// using namespace std;

 
// enum Direction{
//     N,
//     NE,
//     E,
//     SE,
//     S,
//     SW,
//     W,
//     NW
//   };

// const int nprocs = 4;

// /**
//  * @brief calcFlows
//  * 
//  * Calcola la seuenza di flussi per ogni nodo in ogni step
//  * 
//  * @param loadFlows flussi (array di 8 direzioni) per ogni nodo
//  * @param nodesInformations  informazioni di load balance dei nodi (dimensione e tempo)
//  */
// int*** calcFlows(int **loadFlows, LBInfo *nodesInformations, int& numSeq);


// /**
//  * @brief allZeros
//  * 
//  * Verifica che i loadFLows per ogni nodo siano tutti 0
//  * 
//  * @param loadFlows flussi (array di 8 direzioni) per ogni nodo (loadFlow[NODO][PUNTO_CARDINALE])
//  * @return true se sono tutti 0 (non ho più niente da scambiare)
//  * @return false se NON sono tutti 0 (ho ancora qualcosa da scambiare)
//  */
// bool allZeros(int **loadFlows);


// int main(){


//     // alloco i nodesInformations
//     LBInfo *nodesInformations = new LBInfo[nprocs];
    
//     // alloco i fllussi (array di 8 punti cardinali per ogni nodo)
//     int **loadFlows = new int*[nprocs];
//     for(int i=0; i<nprocs; i++){
//         loadFlows[i] = new int[8];
//         // inizializo tutti flussi a 0
//         for(int j=0; j<8; j++){
//             loadFlows[i][j] = 0;
//         }
//     }

//     // Esempio 1
//     // nodesInformations[0] = LBInfo(100, 150, 300);
//     // nodesInformations[1] = LBInfo(5, 150, 300);
//     // nodesInformations[2] = LBInfo(10, 150, 300);
//     // nodesInformations[3] = LBInfo(90, 150, 300);

//     // loadFlows[0][W] = 0;
//     // loadFlows[0][E] = 50;

//     // loadFlows[1][W] = -loadFlows[0][E];
//     // loadFlows[1][E] = 160;

//     // loadFlows[2][W] = -loadFlows[1][E];
//     // loadFlows[2][E] = 50;

//     // loadFlows[3][W] = -loadFlows[2][E];
//     // loadFlows[3][E] = 0;


//     // Esempio 2
//     nodesInformations[0] = LBInfo(100, 5, 300);
//     nodesInformations[1] = LBInfo(5, 5, 300);
//     nodesInformations[2] = LBInfo(10, 300, 300);
//     nodesInformations[3] = LBInfo(10, 5, 300);


//     loadFlows[0][W] = 0;
//     loadFlows[0][E] = -100;

//     loadFlows[1][W] = -loadFlows[0][E];
//     loadFlows[1][E] = -200;

//     loadFlows[2][W] = -loadFlows[1][E];
//     loadFlows[2][E] = 50;

//     loadFlows[3][W] = -loadFlows[2][E];
//     loadFlows[3][E] = 0;

//     int numSeq=0;
//     int *** seqFlows= calcFlows(loadFlows, nodesInformations, numSeq);

//     for (int i = 0; i < numSeq; i++)
//     {
//         cout << "seq: " << i << endl;
//         for (int n = 0; n < nprocs-1; n++)
//         {
//             cout << seqFlows[n][i][E] << " ";
//             /* code */
//         }
//         cout << endl;
//     }
    

//     // dealloca i load flows
//     for(int i=0; i<nprocs; i++)
//         delete[] loadFlows[i];
//     delete loadFlows;
    
//     // dealloca gli lbinfo
//     delete nodesInformations;

//     return 0;
// }


// bool allZeros(int **loadFlows){
//     for(int i=0; i<nprocs; i++){
//         for(int j=0; j<8; j++){
//             if(loadFlows[i][W]!=0 || loadFlows[i][E]!=0) return false;
//         }
//     }
//     return true;
// }

// int *** calcFlows(int ** loadFlows,LBInfo* nodesInformations, int& numSeq){
//     numSeq=0;
//     vector<int**> flowsAtStep;
//     bool esci=false;
//     while (!esci){
//         int** nloadFlow = new int*[nprocs];
//         for (int n = 0; n < nprocs; n++)
//         {
//             nloadFlow[n]=new int[8];
//         }
        
//         nloadFlow[0][W]=0;
//         nloadFlow[nprocs-1][E]=0;
//         for (int i = 0; i < nprocs-1; i++)
//         {
//             int flow; 
//             if (loadFlows[i][E]>0){
//                 flow = loadFlows[i][E];
//                 if (flow>nodesInformations[i].getLocalDimX())
//                     flow=nodesInformations[i].getLocalDimX();
//             } else{
//                 flow = loadFlows[i][E];
//                 if (-flow>nodesInformations[i+1].getLocalDimX())
//                     flow=-nodesInformations[i+1].getLocalDimX();
//             }
//             nloadFlow[i][E]=flow;
//             nloadFlow[i+1][W]=-flow;
//             loadFlows[i][E]-=flow;
//             loadFlows[i+1][W]+=flow;
//             nodesInformations[i].setLocalDimX(nodesInformations[i].getLocalDimX()-flow);
//             nodesInformations[i+1].setLocalDimX(nodesInformations[i+1].getLocalDimX()+flow);
//         }
//         flowsAtStep.push_back(nloadFlow);
//         // condizione di uscita
//         esci=true;
//         for (int n = 0; n < nprocs; n++)
//         {
//             cout << "step " << numSeq << " node " << n << " E " << loadFlows[n][E] << " W " << loadFlows[n][W] << endl;
//             if (loadFlows[n][E]>0 || loadFlows[n][W]>0){
//                 esci=false;
//             }
//         }
        
        
//         numSeq++;
//     }

//     int *** ris = new int**[nprocs];
//     for (int n = 0; n < nprocs; n++){
//         ris[n]=new int*[numSeq];
//         for (int i = 0; i < numSeq; i++)
//         {
//             ris[n][i]=new int[8];
//             ris[n][i][E]=flowsAtStep[i][n][E];
//             ris[n][i][W]=flowsAtStep[i][n][W];
//         }
        
//     }
//     return ris;
// }

