#ifndef SURFACEFIND_H
#define SURFACEFIND_H

#include <vector>
#include "Graph.h"
#include "GibbsSampler.h"
#include <cmath> 
#include <fstream>

struct ZProfile{
	float* data; 
	int size;
	ZProfile(){
		size = 0; 
		data = NULL;
	}
	ZProfile(int size_){
		data = new float[size_];
		size = size_;
	}
	~ZProfile(){
		if (data != NULL)
			delete [] data; 
	}
	std::vector<int> FindPeaks(int);
    int FindEndPoint(int, float, int);
    float Average(int, int);
    float Max(int, int); 
    float Min(int, int);
    int MaxCount(int, int, float); 
    int MinCount(int, int, float);
	void WriteProfile(char* file_name); 
	void MRFDenoiseZProfile(int num_iter);
	ZProfile Derivative(); 
};

class DenoisingMRF : public Graph< float >{
public: 
	float sigma_n, sigma_s; 
	float ratio_n, ratio_s; 
	float sigma_t; 
	float interaction_threshold; 
	std::vector<float> original_data; 
	DenoisingMRF(){
		sigma_n = 10.0f; 
		sigma_s = 10.0f;
		interaction_threshold = 25.0f; 
	}
	DenoisingMRF(vector<float> *original_data_){
		original_data.swap(*original_data_);
	}
	~DenoisingMRF(){
		if (original_data.size() > 0)
		{
			original_data.clear(); 
			original_data.resize(0);
		}
	}
	void SetNoiseVariance(float sigma_n_, float sigma_s_){
		sigma_n = sigma_n_; 
		sigma_s = sigma_s_; 
		ratio_n = sigma_n*sigma_n / (sigma_n * sigma_n + sigma_s * sigma_s); 
		ratio_s = sigma_s*sigma_s / (sigma_n * sigma_n + sigma_s * sigma_s); 
		sigma_t = sigma_n * sigma_s; 
	}
	void SetInteractionThreshold(float interaction_threshold_){
		interaction_threshold = interaction_threshold_;
	}
	float SampleValue(unsigned int node_id){
		float mu = 0.0f; 
		vector< Node<float> > neighbours; 
		float neighbour_data, my_data; 
		my_data = GetData(node_id);
		neighbours = GetNeighbours(node_id); 
		int numNeighbours = neighbours.size(); 
		int count = 0; 
		for (int n = 0; n < numNeighbours; n++){
			neighbour_data = neighbours[n].data; 
			if (abs(neighbour_data - my_data) <= interaction_threshold){
				mu += neighbour_data; 
				count++;
			}
		}
		if (count == 0){
			mu = my_data; 
		}else{
			mu = mu / count; 
		}
		float mu_t; 
		float my_original_data = original_data[node_id];
		mu_t = ratio_s * my_original_data + ratio_n * mu; 
		neighbours.clear(); neighbours.resize(0);
		return mu_t; 
	}

};

class MultiClassMRF : public MultiValuedGraph<float>{
public:

    float pairwise_precision;
    float unary_precision;
    MultiClassMRF(){
        pairwise_precision = 1.0f/5.0f;
        unary_precision = 1.0f/100.0f;
    }
    void SetPairwisePrecision(float val){
        pairwise_precision = val;
    }
    void SetUnaryPrecision(float val){
        unary_precision = val;
    }
    std::vector<float> ComputeUnary(unsigned int node_id){
        // returns the log of the unnormalized distribution.
        std::vector<float> unary(nodes[node_id]->data.size(), 0.0f);
        for (int k = 0; k < unary.size(); k++)
            unary[k] = log(nodes[node_id]->probs[k]);
        return unary;
    }
    
    std::vector<float> ComputePairwise(unsigned int node_id){
        // returns the log of the unnormalized distribution.
        std::vector<MultiValuedNode<float> > neighbours = GetNeighbours(node_id);
        std::vector<float> values = GetData(node_id);
        std::vector<float> pairwise(values.size(), 0.0f);
        for (int k = 0; k < pairwise.size(); k++){
            for (int j = 0; j < neighbours.size(); j++){
                if (neighbours[j].data.size() > 0)
                    pairwise[k] -= (values[k] - neighbours[j].most_likely_value)*(values[k] - neighbours[j].most_likely_value) * pairwise_precision;
            }
        }
        return pairwise;
    }
    float SampleValue(unsigned int node_id){
        std::vector<float> unary = ComputeUnary(node_id);
        std::vector<float> pairwise = ComputePairwise(node_id);
        float max_val;
        float max_ind;
        float return_val;
        if (unary.size() > 0){
            max_val = unary[0] + pairwise[0];
            max_ind = 0;
            float val;
            for (int k = 1; k < unary.size(); k++){
                val = unary[k] + pairwise[k];
                if (max_val < val){
                    max_val = val;
                    max_ind = k;
                }
            }
            return_val = GetData(node_id, max_ind);
        }else{
            return_val = -20.0f;
        }
        return return_val;
    }
    
};



void BoxSmooth(float*, float*, std::vector<int>, std::vector<int>); 
void LineSmoothX(float*, float*, std::vector<int>, std::vector<int>); 
void LineSmoothY(float*, float*, std::vector<int>, std::vector<int>); 
ZProfile ComputeZProfile2DSlice(float*, int, std::vector<int>); 
void FindSurface2DMultiValued(float*, float*, int, int, float, int); 


#endif 
