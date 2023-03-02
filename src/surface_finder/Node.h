//
//  Node.h
//  Graphical Models
//
//  Created by Ender Konukoglu on 2/16/14.
//  Copyright (c) 2014 Ender Konukoglu. All rights reserved.
//

#ifndef Graphical_Models_Node_h
#define Graphical_Models_Node_h
#include<iostream>
#include<vector>
using namespace std;

template <typename TYPE> struct Node{
	TYPE data;	
	vector<int> *loc; 
};
template <typename TYPE> struct MultiValuedNode{
	vector<TYPE> data; 
	vector<int> *loc; 
	vector<float> probs; 
	TYPE most_likely_value;
};
#endif
