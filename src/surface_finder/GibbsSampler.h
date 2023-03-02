#ifndef GIBBSSAMPLER_H
#define GIBBSSAMPLER_H

#include "Graph.h"
using namespace std;

template <class TYPE> class GibbsSampler{
	public: 
		
		GibbsSampler(){}

		void SequentialSampling(Graph<TYPE>* graph, int numIter){
			int it = 1;
			int nodeSize = graph->nodes.size();
			TYPE value;
			while(it <= numIter){
				for (long int n = 0; n < nodeSize; n++){
					value = graph->SampleValue(n);
					graph->SetData(value,n);
				}
				it++;
			}
		}
};

template <class TYPE> class MultiValuedGibbsSampler{
public: 
	MultiValuedGibbsSampler(){}
	void SequentialSampling(MultiValuedGraph<TYPE>* graph, int numIter){
		int it = 1; 
		int nodeSize = graph->nodes.size();
		TYPE value; 
		while (it <= numIter){
			for (long int n = 0; n < nodeSize; n++){
				value = graph->SampleValue(n); 
				graph->SetMostLikelyValue(value, n);
			}
            //cout << "MRF iteration " << it << "/" << numIter << " done." << endl;
            it++;
		}
	}
	
};


#endif
