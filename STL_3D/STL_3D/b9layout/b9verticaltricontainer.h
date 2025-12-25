#ifndef B9VERTICALTRICONTAINER_H
#define B9VERTICALTRICONTAINER_H
//竖直三角容器，用于切片或支撑计算。
#include <vector>
#include "triangle3d.h"

#define TRICONTAINER_PLAY 0.001

class B9VerticalTriContainer
{
public:
    B9VerticalTriContainer();

    double maxZ, minZ;
    double maxX, minX;
    double maxY, minY;

    B9VerticalTriContainer* upContainer;
    B9VerticalTriContainer* downContainer;

    std::vector<Triangle3D*> tris;

public:
    bool TriangleFitsZ(Triangle3D* tri);
    bool TriangleFitsX(Triangle3D* tri);
    bool TriangleFitsY(Triangle3D* tri);
};

#endif // B9VERTICALTRICONTAINER_H
