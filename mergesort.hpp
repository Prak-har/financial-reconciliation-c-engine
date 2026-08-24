#include<bits/stdc++.h>

using namespace std;

class mergesort{
private: 
    vector<int> *nums;
public:
    mergesort(vector<int> *nums);
    ~mergesort();
    void sorting();
    void recursivesort(int left,int right);

};