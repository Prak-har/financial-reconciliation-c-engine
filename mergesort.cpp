#include "mergesort.hpp"
#include<bits/stdc++.h>
using namespace std;

mergesort::mergesort(vector<int> *nums){
    this->nums=nums;
}

mergesort::~mergesort(){}

void mergesort::recursivesort(int left,int right){
    if(left>=right) return;
    int mid=left+(right-left)/2;
    recursivesort(left,mid);
    recursivesort(mid+1,right);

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

void mergesort::sorting(){
    if((*nums).size()==0) return;
    recursivesort(0,(*nums).size()-1);
    //for(int q=0;q<(*nums).size();q++){
    //    cout<<(*nums)[q]<<endl;
    //}
}