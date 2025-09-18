#ifndef MODEL2D_H
#define MODEL2D_H

#include "Space2D.h"

#define REDUCER_CREATE(redCriteria,name,neutralValue,type, reset) this->space->template createReducer<type,redCriteria>(name, neutralValue,reset)
#define REDUCER_UPDATE_INIT(name,x,y,value,type) this->space->reducers->get(name)->template update<type>(x,y, value)
#define REDUCER_UPDATE(name,value,type,cond) this->space->reducers->get(name)->template update<type>(value,cond)
#define REDUCER_GET_VALUE(name,type) this->space->reducers->get(name)->template getValue<type>()
#define REDUCER_REDUCE(name,type) this->space->reducers->get(name)->template reduce<type>()

template <class T, class S, class M>
class Model2D
{
  public:
    Space2D<T,S> *space;//!< the CA space

  //protected:

    // __host__ __device__ S *& getSpace()
    // {
    //     return this->space;
    // }


    // __host__ __device__ T& getCell(int x, int y)
    // {
    //     return ((S*)space)->S::getCell(x,y);
    // }

    /*! \brief sets the space

      This function must be called during the setup phase in order to give acquaintance of the space to the application model 
    
      \param space the CA space
    */
  
    void setSpace(Space2D<T,S> *space)
    {
        this->space = space;
    }

    /*! \brief Initializes the space
    
      This function is called once at the beginning of the control loop. It must contain the initialization of the whole space through the use of \link Space2D<T>::initCell initCell \endlink
    */
    virtual void init() = 0;

    /*! \brief Transition function of the (x,y) cell
    
      \param x the X coordinate
      \param y the Y coordinate
      
    */
    OPENCALF void transitionFunction(int x, int y)
    {
      return ((M*)this)->M::transitionFunction(x,y);
    }

    /*! \brief reducer update of the (x,y) cell
    
      \param x the X coordinate
      \param y the Y coordinate
      
    */
   OPENCALF void reducerUpdate(int x, int y, T c)
   {
     return ((M*)this)->M::reducerUpdate(x,y,c);
   }

    /*! \brief This function is called at the end of each step and after the init phase
    
      \param step the current step
      \param y the Y coordinate
      
    */
    OPENCALF void endStep(int step)
    {
       ((M*)this)->M::endStep(step);
    }

    /*! \brief Final operations
    
      This function is called once at the end of the control loop. It can contain possible final operations that need to be executed after the CA execution
    */
    virtual void finalize() = 0;
};

#endif
