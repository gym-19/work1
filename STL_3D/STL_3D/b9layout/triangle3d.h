//切片算法用的线段、层片、三角面元结构。
#ifndef TRIANGLE3D_H
#define TRIANGLE3D_H
#include <QVector3D>

#define SMALL_NUM   0.00000001 // anything that avoids division overflow

class Triangle3D
{
public:	
	Triangle3D();
	~Triangle3D();

	QVector3D vertex[3]; //定点
	QVector3D normal; //法线方向
	float TriAngle;/*面片与Z轴平面夹角*/

	QVector3D maxBound; /*三角面片边界最大值*/
	QVector3D minBound; /*三角面片边界最小值 */

public:
	void FlipTri();
	bool tobesupported(float supportAngle);/*是否需要支撑*/
	float UpdateTriAngle(QVector3D rot=QVector3D(0.0,0.0,0.0)); /*计算面片支撑角*/
	void UpdateBounds(); //更新边界
    void UpdateNormalFromGeom();//recomputes normal from vertex's
	bool IsBad(); //returns true if the triangle has no "area" or no bounds.

    bool ParallelXYPlane(); //面片和xy平面平行
	bool IntersectsXYPlane(double realAltitude); //z轴平面是否和面片相交

    bool ParallelXZPlane(); //面片和xz平面平行
    bool IntersectsXZPlane(double realAltitude); //y轴平面是否和面片相交

    bool ParallelYZPlane(); //面片和yz平面平行
    bool IntersectsYZPlane(double realAltitude); //x轴平面是否和面片相交

    float GetArea();//获取面积
    bool collideToCylinder(QVector3D botcenter,QVector3D topcenter,float R);
    float dist3D_Segment_to_Segment( QVector3D S1P0,QVector3D S1P1,QVector3D S2P0,QVector3D S2P1);
    int intersect3D_RayTriangle( QVector3D RP0,  QVector3D RP1,  QVector3D* I );
												 
    static bool GreaterTopAltitude(Triangle3D* t1, Triangle3D* t2) /* t1的t2的z最高值比较 t1->maxBound.z() < t2->maxBound.z() */
    {
        return (t1->maxBound.z() < t2->maxBound.z());
    }

    static bool GreaterBottomAltitude(Triangle3D* t1, Triangle3D* t2) /* t1的t2的z最小值比较 t1->minBound.z() < t2->minBound.z()*/
    {
        return (t1->minBound.z() < t2->minBound.z());
    }

    static bool GreaterRightAltitude(Triangle3D* t1, Triangle3D* t2) /* t1的t2的z最高值比较 t1->maxBound.x() < t2->maxBound.x() */
    {
        return (t1->maxBound.x() < t2->maxBound.x());
    }

    static bool GreaterLeftAltitude(Triangle3D* t1, Triangle3D* t2) /* t1的t2的z最小值比较 t1->minBound.x() < t2->minBound.x()*/
    {
        return (t1->minBound.x() < t2->minBound.x());
    }

    static bool GreaterBackAltitude(Triangle3D* t1, Triangle3D* t2) /* t1的t2的z最高值比较 t1->maxBound.y() < t2->maxBound.y() */
    {
        return (t1->maxBound.y() < t2->maxBound.y());
    }

    static bool GreaterFrontAltitude(Triangle3D* t1, Triangle3D* t2) /* t1的t2的z最小值比较 t1->minBound.y() < t2->minBound.y()*/
    {
        return (t1->minBound.y() < t2->minBound.y());
    }
};

#endif
