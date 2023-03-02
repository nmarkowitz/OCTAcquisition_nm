//
//  Graph.h
//  Graphical Models
//
//  Created by Ender Konukoglu on 2/16/14.
//  Copyright (c) 2014 Ender Konukoglu. All rights reserved.
//

#ifndef __Graphical_Models__Graph__
#define __Graphical_Models__Graph__

#include <iostream>
#include "Node.h"
#include <cstdlib>
using namespace std;

template <typename TYPE> class Graph{
public:
    const static int SUCCESS = 1;
    const static int FAILURE = 0;
    // member variables
    vector< Node<TYPE>* > nodes;
    long int** edges;
    unsigned int* nHoodSize;
    long int numOfNodes;
    // constructors
    Graph(){
        numOfNodes = 0;
        nHoodSize = NULL;
        edges=NULL;
    }
    Graph(vector< Node<TYPE>* > *nodes_){
        SetNodes(*nodes_);
    }
    Graph(vector<Node<TYPE>*>* nodes_, long int** edges_, unsigned int* nHoodSize_){
        SetNodes(*nodes_);
        SetEdges(edges_, nHoodSize_);
    }
	~Graph(){
		// need to clean the nodes
		for (int i = 0; i < numOfNodes; i++){
			delete (nodes[i]); 
		}
		nodes.clear(); 
	
	}
    // member functions
    void SetEdges(long int** edges_, unsigned int* nHoodSize_){
        edges = edges_;
        nHoodSize = nHoodSize_;
    }
    //
    void SetNodes(vector<Node<TYPE>*>* nodes_){
        nodes.swap(*nodes_);
        numOfNodes = nodes.size();
    }
    //
   	TYPE GetData(long int node_id){
        try{
            if (numOfNodes <= node_id){throw 10;}
            return nodes[node_id]->data;
        }catch(int e){
            cout<<"ERROR: Trying to access a node that's not in the graph!"<<endl;
            std::exit(1);
        }
    }
    //
    void SetData(TYPE data_, long int node_id){
        try{
            if (numOfNodes <= node_id){throw 10;}
            nodes[node_id]->data = data_;
        }catch(int e){
            cout<<"ERROR: Trying to access a node that's not in the graph!"<<endl;
        }
    }
    //
    vector< Node<TYPE> > GetNeighbours(unsigned int node_id){
        vector< Node<TYPE> > neighbours;
        try{
            if (numOfNodes <= node_id){throw 10;}
            if (edges == NULL){throw 20;}
            for (int j = 0; j < nHoodSize[node_id]; j++){
                neighbours.push_back(*(nodes[edges[node_id][j]]));
            }
        }catch(int e){
            switch (e)
            {
                case 10:
                    cout <<"ERROR: Trying to access a node that's not in the graph!"<<endl;
                case 20:
                    cout <<"ERROR: Connectivity not set!"<<endl;
            }
        }
        return neighbours;
        
    }
    void SetLocation(vector<int> *loc, unsigned int node_id){
        try{
            if (numOfNodes <= node_id){throw 10;}
            nodes[node_id]->loc = new vector<int>;
            nodes[node_id]->loc->swap(*loc);
        }catch(int e){
            cout<<"ERROR: Trying to access a node that's not in the graph!"<<endl;
        }
    }
    virtual double ComputeUnary(unsigned int node_id){
        return 0;
    }
    virtual double ComputePairwise(unsigned int node_id){
        return 0;
    }
    virtual TYPE SampleValue(unsigned int node_id){
        return 0;
    }
};

template <typename TYPE> class MultiValuedGraph{
public:
    const static int SUCCESS = 1;
    const static int FAILURE = 0;
    // member variables
    vector< MultiValuedNode<TYPE>* > nodes;
    long int** edges;
    unsigned int* nHoodSize;
    long int numOfNodes;
    // constructors
    MultiValuedGraph(){
        numOfNodes = 0;
        nHoodSize = NULL;
        edges=NULL;
    }
    MultiValuedGraph(vector< MultiValuedNode<TYPE>* > *nodes_){
        SetNodes(*nodes_);
    }
    MultiValuedGraph(vector<MultiValuedNode<TYPE>*>* nodes_, long int** edges_, unsigned int* nHoodSize_){
        SetNodes(*nodes_);
        SetEdges(edges_, nHoodSize_);
    }
	~MultiValuedGraph(){
		// need to clean the nodes
		for (int i = 0; i < numOfNodes; i++){
			delete (nodes[i]); 
		}
		nodes.clear(); 
	
	}
    // member functions
    void SetEdges(long int** edges_, unsigned int* nHoodSize_){
        edges = edges_;
        nHoodSize = nHoodSize_;
    }
    //
    void SetNodes(vector<MultiValuedNode<TYPE>*>* nodes_){
        nodes.swap(*nodes_);
        numOfNodes = nodes.size();
    }
    //
   	vector<TYPE> GetData(long int node_id){
        try{
            if (numOfNodes <= node_id){throw 10;}
            return nodes[node_id]->data;
        }catch(int e){
            cout<<"ERROR: Trying to access a node that's not in the graph!"<<endl;
            vector<TYPE> empty;
            return empty;
        }
    }	
	TYPE GetData(long int node_id, int ind){
        try{
            if (numOfNodes <= node_id && ind >= nodes[node_id]->data.size()){throw 10;}
            return nodes[node_id]->data[ind];
        }catch(int e){
            cout<<"ERROR: Trying to access a node that's not in the graph!"<<endl;
            std::exit(1);
        }
	}
	TYPE GetMostLikelyValue(long int node_id){
        try{
            if (numOfNodes <= node_id){throw 10;}
            return nodes[node_id]->most_likely_value;
        }catch(int e){
            cout<<"ERROR: Trying to access a node that's not in the graph!"<<endl;
            std::exit(1);
        }
    }
    //
    void SetData(vector<TYPE> data_, long int node_id){
        try{
            if (numOfNodes <= node_id){throw 10;}
            nodes[node_id]->data.swap(data_);
        }catch(int e){
            cout<<"ERROR: Trying to access a node that's not in the graph!"<<endl;
        }
    }
	void SetData(TYPE data_, long int node_id, int ind){
		try{
			if (numOfNodes <= node_id && ind >= nodes[node_id]->data.size()){throw 10;}
			nodes[node_id]->data[ind] = data_;
        }catch(int e){
            cout<<"ERROR: Trying to access a node that's not in the graph!"<<endl;
        }	
		
	}
	void SetMostLikelyValue(TYPE most_likely_value, long int node_id){
		try{
			if (numOfNodes <= node_id){throw 10;}
			nodes[node_id]->most_likely_value = most_likely_value; 
		}catch(int e){
			cout << "ERROR: Trying to access a node that's not in the graph!"<<endl;
		}
	}
    //
    vector< MultiValuedNode<TYPE> > GetNeighbours(unsigned int node_id){
        vector< MultiValuedNode<TYPE> > neighbours;
        try{
            if (numOfNodes <= node_id){throw 10;}
            if (edges == NULL){throw 20;}
            for (int j = 0; j < nHoodSize[node_id]; j++){
                neighbours.push_back(*(nodes[edges[node_id][j]]));
            }
        }catch(int e){
            switch (e)
            {
                case 10:
                    cout <<"ERROR: Trying to access a node that's not in the graph!"<<endl;
                case 20:
                    cout <<"ERROR: Connectivity not set!"<<endl;
            }
        }
        return neighbours;
        
    }
    void SetLocation(vector<int> *loc, unsigned int node_id){
        try{
            if (numOfNodes <= node_id){throw 10;}
            nodes[node_id]->loc = new vector<int>;
            nodes[node_id]->loc->swap(*loc);
        }catch(int e){
            cout<<"ERROR: Trying to access a node that's not in the graph!"<<endl;
        }
    }
    virtual vector<float> ComputeUnary(unsigned int node_id) = 0;
    virtual vector<float> ComputePairwise(unsigned int node_id) = 0;
    virtual TYPE SampleValue(unsigned int node_id) = 0;
};
#endif /* defined(__Graphical_Models__Graph__) */
