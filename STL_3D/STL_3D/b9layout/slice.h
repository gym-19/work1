//切片算法用的线段、层片、三角面元结构。
#ifndef SLICE_H
#define SLICE_H

#include "b9modelinstance.h"
#include "segment.h"
#include <vector>

class Triangle3D;

class Slice
{
public:
    Slice(double alt);
	~Slice();

	void AddSegment(Segment* pSeg);	

    int GenerateZSegments(B9ModelInstance* inputInstance);//returns number of initial segments
    int GenerateXSegments(B9ModelInstance* inputInstance);//returns number of initial segments

    void RenderOutlinesZ(double z);
    void RenderOutlinesX(double x);

	std::vector<Segment*> segmentList;//list of segments	
    double realZmm;//in mm;
    double realXmm;
};


#endif
