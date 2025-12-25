
#include "b9verticaltricontainer.h"

B9VerticalTriContainer::B9VerticalTriContainer()
{
    upContainer = NULL;
    downContainer = NULL;
}

bool B9VerticalTriContainer::TriangleFitsZ(Triangle3D* tri)
{
    //test if the triangle has any part in the container.
    if((tri->maxBound.z() >= (minZ - TRICONTAINER_PLAY))&&
       (tri->minBound.z() <= (maxZ + TRICONTAINER_PLAY)))
        return true;

    return false;
}
bool B9VerticalTriContainer::TriangleFitsX(Triangle3D* tri)
{
    //test if the triangle has any part in the container.
    if((tri->maxBound.x() >= (minX - TRICONTAINER_PLAY))&&
       (tri->minBound.x() <= (maxX + TRICONTAINER_PLAY)))
        return true;

    return false;
}
bool B9VerticalTriContainer::TriangleFitsY(Triangle3D* tri)
{
    //test if the triangle has any part in the container.
    if((tri->maxBound.y() >= (minY - TRICONTAINER_PLAY))&&
       (tri->minBound.y() <= (maxY + TRICONTAINER_PLAY)))
        return true;

    return false;
}
