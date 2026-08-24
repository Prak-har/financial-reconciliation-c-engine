#include<bits/stdc++.h>

using namespace std;

class parallelmergesort{
private: 
    vector<int> *nums;
public:
    parallelmergesort(vector<int> *nums);
    ~parallelmergesort();
    void sorting();
    void recursivesort(int left,int right);

};