#include "parallelmergesort.hpp"
#include<bits/stdc++.h>
#include <thread>
using namespace std;

parallelmergesort::parallelmergesort(vector<int> *nums){
    this->nums=nums;
}

parallelmergesort::~parallelmergesort(){}

void parallelmergesort::recursivesort(int left,int right){
    const int threshold=12500000;

    if(right-left<threshold){
        sort(nums->begin()+left,nums->begin()+right+1);
        return;
    }
    
    if(left>=right) return;
    int mid=left+(right-left)/2;

    thread thread_1([this,left,mid]{this->recursivesort(left,mid);});
    thread thread_2([this,mid,right]{this->recursivesort(mid+1,right);});
    thread_1.join();
    thread_2.join();

    vector<int> result;
    int i=left;
    int j=mid+1;

    while(i<=mid && j<=right){
        if((*nums)[i]<=(*nums)[j]){
            result.push_back((*nums)[i]);
            i++;
        }
        else{
            result.push_back((*nums)[j]);
            j++;
        }
    }
    while(i<=mid){
        result.push_back((*nums)[i]);
        i++;
    }
    while(j<=right){
        result.push_back((*nums)[j]);
        j++;
    }
    for(int k=0;k<result.size();k++){
        (*nums)[left+k]=result[k];
    }
    return ;
}

void parallelmergesort::sorting(){
    if((*nums).size()==0) return;
    recursivesort(0,(*nums).size()-1);
    //for(int q=0;q<(*nums).size();q++){
     //   cout<<(*nums)[q]<<endl;
    //}
}