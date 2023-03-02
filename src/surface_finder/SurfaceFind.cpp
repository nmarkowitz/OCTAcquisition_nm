#include "SurfaceFind.h"

std::vector<int> ZProfile::FindPeaks(int n){
	// I have to find all the peaks and that's a bummer!
	if (size == 0)
	{
		std::cerr << "The size of the profile is 0" << std::endl;
		exit(1);
	}
	std::vector<int> peak_locs; 
	int sta = (n>1)?n:1;
	int k = sta;
	while (k < size-sta){
		if (n==0){
			if (data[k-1] < data[k] && data[k+1] < data[k]){
				peak_locs.push_back(k);
				k += 2;
			}else{
				k++;
			}
		}else{
			if (data[k-1] < data[k] && data[k+1] <= data[k] && data[k-n] < data[k] && data[k+n] <= data[k]){
				peak_locs.push_back(k);
				k += 2*n;
			}else{
				k++;
			}
		}
	}
	return peak_locs;
}

ZProfile ZProfile::Derivative(){
	ZProfile dzp(this->size);
	dzp.data[0] = 0.0f;
	dzp.data[size-1] = 0.0f;
	for (int k = 1; k < size-1; k++){
		dzp.data[k] = (data[k+1] - data[k-1]) / 2.0f;
	}
	return dzp;
}

float ZProfile::Average(int start, int end){
	// This function computes the average in the profile between start and end
	int start_ = start >= 0 ? start : 0;
	int end_ = end <= size ? end : size;
	float average = 0; 
	for (int i = start_; i < end_; i++){
		average += this->data[i]; 
	}
	if (start_ != end_)
		average = average / (float)(end_ - start_); 
	return average; 
}

float ZProfile::Max(int start, int end){
	// This function computes the max in the profile between start and end
	int start_ = start >= 0 ? start : 0;
	int end_ = end <= size ? end : size;
	float maxv = -10000; 
	for (int i = start_; i < end_; i++){
		maxv = maxv > this->data[i] ? maxv : this->data[i];
	}	
	return maxv; 	
}
float ZProfile::Min(int start, int end){
	// This function computes the min in the profile between start and end
	int start_ = start >= 0 ? start : 0;
	int end_ = end <= size ? end : size;
	float minv = 10000; 
	for (int i = start_; i < end_; i++){
		minv = minv < this->data[i] ? minv : this->data[i];
	}	
	return minv; 	
}

int ZProfile::MaxCount(int start, int end, float th){
	// This function counts the number of points that has higher or equal intensity than th
	int start_ = start >= 0 ? start : 0;
	int end_ = end <= size ? end : size;
	int count=0;
	for (int i = start_; i < end_; i++){
		if (this->data[i] >= th)
			count++;
	}	
	return count; 	
}
int ZProfile::MinCount(int start, int end, float th){
	// This function counts the number of points that has lower or equal intensity than th
	int start_ = start >= 0 ? start : 0;
	int end_ = end <= size ? end : size;
	int count = 0; 
	for (int i = start_; i < end_; i++){
		if (this->data[i] <= th)
			count++;
	}
	return count;
}

int ZProfile::FindEndPoint(int start, float th, int direction){
    // This function determines the first point that is lower than th after start
    int end_point = start;
    if (direction > 0){
        for (int k = start; k < this->size; k++){
            if (this->Max(k, k+direction) < th){
                end_point = k;
                break;
            }
        }
    }else{
        for (int k = start; k >= 0; k--){
            if (this->Max(k+direction, k) < th){
                end_point = k;
                break;
            }
            if (k == 0)
            	end_point = k;            
        }
    }
    return end_point;
}

void ZProfile::WriteProfile(char* file_name){
	std::ofstream outfile(file_name, std::ofstream::binary);
	for (int k = 0; k < this->size; k++){
		outfile << this->data[k] << std::endl;
	}
	outfile.close(); 
}

void BoxSmooth(float *oct, float *oct_sm, std::vector<int> im_size, std::vector<int> box_size){
	long int index1, index2, index1_, index2_; 
	float sum; int count; 
	int y_, x_; 
	for (int y = 0; y < im_size[1]; y++){
		index1_ = y * im_size[0]; 
		for (int x = 0; x < im_size[0]; x++){
			index1 = x + index1_; 
			sum = 0.0f;
			count = 0; 
			for (int by = -box_size[1]; by <= box_size[1]; by++){
				y_ = by + y; 
				if (y_ >= 0 && y_ < im_size[1]){
					index2_ = y_ * im_size[0];
					for (int bx = -box_size[0]; bx <= box_size[0]; bx++){
						x_ = bx + x; 
						if(x_ >= 0 && x_ < im_size[0]){
							count++; 
							index2 = x_ + index2_; 
							sum += oct[index2]; 
						}
					}
				}
			}
			oct_sm[index1] = sum / (float)count; 
		}
	}
}

void LineSmoothX(float *oct, float *oct_sm, std::vector<int> im_size, std::vector<int> box_size){
	long int index1, index2, index1_, index2_; 
	float sum; int count; 
	int y_, x_; 
	for (int y = 0; y < im_size[1]; y++){
		index1_ = y * im_size[0]; 
		for (int x = 0; x < im_size[0]; x++){
			index1 = x + index1_; 
			sum = 0.0f;
			count = 0; 
			y_ = y; 
			index2_ = y_ * im_size[0];
			for (int bx = -box_size[0]; bx <= box_size[0]; bx++){
				x_ = bx + x; 
				if(x_ >= 0 && x_ < im_size[0]){
					count++; 
					index2 = x_ + index2_; 
					sum += oct[index2]; 
				}
			}
			oct_sm[index1] = sum / (float)count; 
		}
	}
}
void LineSmoothY(float *oct, float *oct_sm, std::vector<int> im_size, std::vector<int> box_size){
	long int index1, index2, index1_, index2_; 
	float sum; int count; 
	int y_, x_; 
	for (int y = 0; y < im_size[1]; y++){
		index1_ = y * im_size[0]; 
		for (int x = 0; x < im_size[0]; x++){
			index1 = x + index1_; 
			sum = 0.0f;
			count = 0; 
			x_ = x; 
			index2_ = x_;
			for (int by = -box_size[1]; by <= box_size[1]; by++){
				y_ = by + y; 
				if(y_ >= 0 && y_ < im_size[1]){
					count++; 
					index2 = y_ * im_size[0] + index2_; 
					sum += oct[index2]; 
				}
			}
			oct_sm[index1] = sum / (float)count; 
		}
	}
}

void InvertImage(float* oct, float* oct_inv, int dimx, int dimy)
{
	long int index, index_, indexinv, indexinv_; 
	for (int j = 0; j < dimy; j++){
		index_ = j * dimx; 
		indexinv_ = (dimy - 1 - j) * dimx; 
		for (int i = 0; i < dimx; i++){
			index = index_ + i; 
			indexinv = indexinv_ + i; 
			oct_inv[indexinv] = oct[index]; 
		}
	}
			
}

void CutImage(float* oct, float* oct_cut, int dimx, int dimy, int dimcut){
	long int index, index_, indexcut, indexcut_; 
	for (int j = dimcut; j < dimy; j++){
		index_ = j * dimx; 
		indexcut_ = (j - dimcut) * dimx; 
		for (int i = 0; i < dimx; i++){
			index = index_ + i; 
			indexcut = indexcut_ + i; 
			oct_cut[indexcut] = oct[index]; 
		}
	}
}

ZProfile ComputeZProfile2DSlice(float* oct, int i, std::vector<int> im_size){
	// Extracts the z profile from the oct image at the point i
	ZProfile zp(im_size[1]);
	long int index, index_; 
	index_ = i; 
	for (int k = 0; k < im_size[1]; k++)
	{
		index = index_ + im_size[0] * k; 
		zp.data[k] = oct[index];
	}
	return zp;
}

void FindSurface2DMultiValued(float *oct, float* surface_z, int dimx, int dimy_, float logSignalThreshold, int dimcut){
	// OCT is a float array representing a 2D array. 
	// The vectorization is assumed to be in the form of 
	// index = x + y * xdim.
	// dimx is assumed to run along the surface and dimy goes in depth. 
	// The surface is assumed to be closer to y = 0 than y = dimy. 
	//
	

	int num_smoothing_iter = 3; // iterations of GibbsSampling on MRF
	int dimy = dimy_ - dimcut; 

	float* oct_cut = new float[dimx * dimy]; // TO DELETE
	float* oct_inv = new float[dimx * dimy]; // TO DELETE
	float* oct_sm2 = new float[dimx * dimy]; // TO DELETE
	float* oct_sm = new float[dimx * dimy]; // TO DELETE
	 
	CutImage(oct, oct_cut, dimx, dimy_, dimcut); 
		
	// invert image. 
	InvertImage(oct_cut, oct_inv, dimx, dimy); 

	// next we smooth the cut slide. 
	std::vector<int> im_size(2); im_size[0] = dimx; im_size[1] = dimy;   
	std::vector<int> box_size(2); box_size[0] = 0; box_size[1] = 5; 
	// only one side of a central box: real size = (box_size[0]*2+1, box_size[1]*2+1)
	//BoxSmooth(oct, oct_sm2, im_size, box_size); 
	LineSmoothY(oct_inv, oct_sm2, im_size, box_size); 
	box_size[0] = 3; box_size[1] = 0; 
	//BoxSmooth(oct_sm2, oct_sm, im_size, box_size); 
	LineSmoothX(oct_sm2, oct_sm, im_size, box_size); 
/*	
	std::ofstream outfileX("xsmooth.txt"); 
	std::ofstream outfileY("ysmooth.txt");
	for (int i = 0; i < dimx * dimy; i++){
		outfileX << oct_sm2[i] << endl;
		outfileY << oct_sm[i] << endl;
	}
	outfileX.close(); 
	outfileY.close(); 
*/	
    MultiValuedNode<float>* node;
    vector< MultiValuedNode<float>* > node_container;
    
    for (int i = 0; i < dimx; i++){
		ZProfile zp_ = ComputeZProfile2DSlice(oct_sm, i, im_size);
		ZProfile zp = zp_.Derivative(); 
		std::vector<int> peaks = zp.FindPeaks(5);
		node = new MultiValuedNode<float>;
		float prob_most_likely = 0.0f;
		if (peaks.size() > 0){
			for (int k = 0; k < peaks.size(); k++){
				if (zp_.Max(peaks[k]-10,peaks[k]+10) > logSignalThreshold
						&& zp.data[peaks[k]] > 0
						&& peaks[k] < dimy - 100 
						&& peaks[k] > 10){
					node->data.push_back((float)peaks[k]);
					float unary_prob = exp(-peaks[k]/(float)dimy) * exp(zp.data[peaks[k]]);
					node->probs.push_back( unary_prob );
					if (unary_prob > prob_most_likely){
						prob_most_likely = unary_prob;
						node->most_likely_value = peaks[k];
					}                       
				}                    
			}
		}else{
			node->most_likely_value = -20.0f;
		}
		node_container.push_back(node);   
	}

    
    // setting the connectivity
	long int index1, index2; 
    long int** edges = new long int*[dimx];
    unsigned int* nHoodSize = new unsigned int[dimx];
	for (int x = 0; x < dimx; x++){
		index1 = x;           
		edges[index1] = new long int[2];
		nHoodSize[index1] = 0;
		// find the neighbours
		for (int kx = x-1; kx <= x+1; kx++){
			if (kx >= 0 && kx < dimx && kx != x){
				index2 = kx;
				edges[index1][nHoodSize[index1]] = index2; 
				nHoodSize[index1]++;
			} 
		}
	}
    // building the graph.
	MultiClassMRF mrf; 
    mrf.SetNodes(&node_container);
    mrf.SetEdges(edges, nHoodSize);
    mrf.SetPairwisePrecision(0.1f);
    // clear the containers
    node_container.clear(); node_container.resize(0);
    // Gibbs sampling
    MultiValuedGibbsSampler<float> gibbs;
    gibbs.SequentialSampling((MultiValuedGraph<float>*)(&mrf), num_smoothing_iter);
    // Writing down the surface
    for (int x = 0; x < dimx; x++) {
		surface_z[x] = mrf.GetMostLikelyValue(x);
	}


	// smoothing the nodes
	Node<float>* snode; 
	vector< Node<float>* > snode_container; 
	vector<float> original_data; 
	for (int x = 0; x < dimx; x++) {
		snode = new Node< float >;
		snode->data = surface_z[x]; 
		snode_container.push_back(snode); 
		original_data.push_back(surface_z[x]);
	}
	DenoisingMRF dmrf(&original_data); 
	dmrf.SetNodes(&snode_container); 
	dmrf.SetEdges(edges, nHoodSize); 
	dmrf.SetNoiseVariance(35.0f, 0.5f);
	dmrf.SetInteractionThreshold(50.0f);
	original_data.clear(); original_data.resize(0);
	
	GibbsSampler< float > dgibbs; 
	dgibbs.SequentialSampling((Graph<float>*)(&dmrf), 25); 
	
	// inverting the surface back and adding the cut part.  
	for(int x = 0; x < dimx; x++){
		surface_z[x] = dimy - dmrf.GetData(x) + dimcut;
	}
    // cleaning the edges and nHoodSize containers.
	///*
    for (int i = 0; i < dimx; i++){
        delete edges[i];
    }
    delete [] edges; 
    delete [] nHoodSize; 
	//*/
	delete [] oct_sm; 
	delete [] oct_sm2; 
	delete [] oct_inv; 
	delete [] oct_cut; 
}
