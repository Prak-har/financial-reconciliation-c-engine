#include<bits/stdc++.h>
#include"mergesort.hpp"
#include"parallelmergesort.hpp"

using namespace std;

int main(){
    const int size=100000000;
    vector<int> nums(size);
    vector<int> nums1(size);
    for(int i=0;i<size;i++){
        nums[i]=rand()%10000000;
        nums1[i]=rand()%1000000;
    }
    
    mergesort* ms=new mergesort((&nums));
    auto start=chrono::high_resolution_clock::now();
    ms->sorting();
    auto end=chrono::high_resolution_clock::now();
    chrono::duration<double> mergesortduration=end-start;
    cout<<"standardsort duration "<<mergesortduration.count()<<endl;
    delete ms;

    parallelmergesort* ps=new parallelmergesort((&nums1));
    start=chrono::high_resolution_clock::now();
    ps->sorting();
    end=chrono::high_resolution_clock::now();
    mergesortduration=end-start;
    cout<<"parallelsort duration "<<mergesortduration.count()<<endl;
    delete ps;

    return 0;
}ī