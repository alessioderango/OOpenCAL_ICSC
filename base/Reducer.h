#ifndef REDUCER_H
#define REDUCER_H

#ifdef __CUDACC__
  #define OPENCALF __host__ __device__ 
#else	
  #define OPENCALF inline
#endif

// Since C++ 11
// template<typename V>
// using redFuncType = void (*) (V&, V);

template<class V>
class redFuncType{
    public:
    OPENCALF virtual void update(V& reduced, V value)=0;
};

template<class V>
class RedInfo{
    public:
    V globalValue,localValue,neutralValue;
    redFuncType<V>* redCriteria;

    //void (*resetReducer)(V&);
    OPENCALF RedInfo(V neutralValue, redFuncType<V>* redCriteria){
   
        this->neutralValue=neutralValue;
        this->globalValue=neutralValue;
        this->localValue=neutralValue;
        this->redCriteria=redCriteria;
   
        
    }
   
};

template<class S>
class Reducer{
    public:
    //protected:
    char* name;
    void* info;
    
    
    template<class V>
    OPENCALF V getValue(){
        return ((typename S::ReducerImpl*)this)->template getValue<V>();
    }
    template<class V>
    OPENCALF void update(int x, int y,V val){
        ((typename S::ReducerImpl*)this)->template update<V>(x,y,val);
    }
    template<class V>
    OPENCALF void update(V val, bool cond){
        ((typename S::ReducerImpl*)this)->template update<V>(val,cond);
    }

    template<class V>
    OPENCALF void reduce(){
        ((typename S::ReducerImpl*)this)->template reduce<V>();
    }

    
    OPENCALF void setSpace(S* space){
        ((typename S::ReducerImpl*)this)->template setSpace(space);
    }

    OPENCALF char* getName(){
        
        return ((typename S::ReducerImpl*)this)->template getName();
    }

};


// class Reducer{
//     protected:
//     char* name;
//     void* info;
//     public:
//     template<class V>
//     virtual V getValue()=0;

//     template<class V>
//     virtual void update(V val)=0

//     template<class V>
//     virtual void reduce()=0

//     char* getName(){
//         return name;
//     }

// };


#endif