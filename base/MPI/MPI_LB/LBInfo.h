#ifndef LBINFO_H
#define LBINFO_H


/**
 * @brief 
 * Load balance info class
 */
class LBInfo{
    long time;
    int localDimX;
    int localDimY;

    public:
    LBInfo(){

    }
    LBInfo(long time, int localDimX, int localDimY){
        this->time=time;
        this->localDimX=localDimX;
        this->localDimY=localDimY;
    }
    
    long getTime(){
        return time;
    }
    int getLocalDim(char dimType){
        if(dimType == 'X')
            return localDimX;
        return localDimY;
    }
    int getLocalDimX(){
        return localDimX;
    }
    int getLocalDimY(){
        return localDimY;
    }
    void setTime(long time){
        this->time=time;
    }
    void setLocalDim(char dimType, int localDim){
        if(dimType == 'X')
            this->localDimX=localDim;
        else
            this->localDimY=localDim;
    }
    void setLocalDimX(int localDimX){
        this->localDimX=localDimX;
    }
    void setLocalDimY(int localDimY){
        this->localDimY=localDimY;
    }
};

#endif