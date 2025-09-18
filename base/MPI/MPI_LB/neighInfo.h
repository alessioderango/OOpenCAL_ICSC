#ifndef NEIGHINFO_H
#define NEIGHINFO_H

using namespace std;

class NeighInfo
{
    private:
        int rank;
        int begin;
        int end;

    public:

        int getRank()
        {
            return rank;
        }
        void setRank(int _rank)
        {
            rank = _rank;
        }

        int getBegin()
        {
            return begin;
        }
        void setBegin(int _begin)
        {
            begin = _begin;
        }

        int getEnd()
        {
            return end;
        }
        void setEnd(int _end)
        {
            end = _end;
        }

};
#endif