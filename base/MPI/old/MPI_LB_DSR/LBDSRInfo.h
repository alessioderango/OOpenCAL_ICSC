#ifndef LBINFO_H
#define LBINFO_H


/**
 * @brief 
 * Load balance info class
 */
class LBDSRInfo{
    long time;
    int localDimX;
    int localDimY;

    public:
    LBDSRInfo(){

    }
    LBDSRInfo(long time, int localDimX, int localDimY){
        this->time=time;
        this->localDimX=localDimX;
        this->localDimY=localDimY;
    }
    
    long getTime(){
        return time;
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
    void setLocalDimX(int localDimX){
        this->localDimX=localDimX;
    }
    void setLocalDimY(int localDimY){
        this->localDimY=localDimY;
    }
};

#endif