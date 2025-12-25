
#include "triangle3d.h"
#include <QDebug>
#include "geometricfunctions.h"
#include <QMessageBox>

Triangle3D::Triangle3D()
{
	normal*=0.0;//make the normal 0,0,0

	for(int i=0; i < 3; i++)
	{
		vertex[i]*= 0.0;//make the vertex all reside on 0,0,0
	}

	maxBound.setX(-99999999.0);
	maxBound.setY(-99999999.0);
	maxBound.setZ(-99999999.0);

	minBound.setX(99999999.0);
	minBound.setY(99999999.0);
	minBound.setZ(99999999.0);
}

Triangle3D::~Triangle3D()
{
}

void Triangle3D::FlipTri()
{
	QVector3D tempp;
	tempp = this->vertex[0];
	this->vertex[0] = this->vertex[2];
	this->vertex[2] = tempp;
}
bool Triangle3D::tobesupported(float supportAngle)
{
    if (TriAngle >=supportAngle ) { return true; }
	else return false;
}

float Triangle3D::UpdateTriAngle(QVector3D rot) /*计算面片支撑角，需考虑模型旋转*/
{
	//rotate
	QVector3D localnormal = normal;
	RotateVector(localnormal, rot.y(), QVector3D(0, 1, 0));
	RotateVector(localnormal, rot.x(), QVector3D(1, 0, 0));
	RotateVector(localnormal, rot.z(), QVector3D(0, 0, 1));

	TriAngle = qAtan2((localnormal.z()), qSqrt(localnormal.x()*localnormal.x() + localnormal.y()*localnormal.y()));
	TriAngle = 90.0+(TriAngle * 180.0 / M_PI);
	return TriAngle;
}
void Triangle3D::UpdateBounds()
{	
	//reset the bounds:
	maxBound.setX(-99999999.0);
	maxBound.setY(-99999999.0);
	maxBound.setZ(-99999999.0);

	minBound.setX(99999999.0);
	minBound.setY(99999999.0);
	minBound.setZ(99999999.0);

	for(int i=0; i < 3; i++)
	{
		//max
		if(vertex[i].x() > maxBound.x())
		{
			maxBound.setX(vertex[i].x());
		}
		if(vertex[i].y() > maxBound.y())
		{
			maxBound.setY(vertex[i].y());
		}
		if(vertex[i].z() > maxBound.z())
		{
			maxBound.setZ(vertex[i].z());
		}

		//min
		if(vertex[i].x() < minBound.x())
		{
			minBound.setX(vertex[i].x());
		}
		if(vertex[i].y() < minBound.y())
		{
			minBound.setY(vertex[i].y());
		}
		if(vertex[i].z() < minBound.z())
		{
			minBound.setZ(vertex[i].z());
		}	
	}
}
void Triangle3D::UpdateNormalFromGeom()
{
    normal = QVector3D::crossProduct(vertex[1] - vertex[0], vertex[2] - vertex[0]);
    normal.normalize();
}

bool Triangle3D::IsBad()
{
	double d = Distance3D(maxBound,minBound);
	if(IsZero(d,0.00001))//for possible double error.
	{	
		return true;
	}
	return false;
}

bool Triangle3D::IntersectsXYPlane(double realAltitude)
{
	if(IsBad() || ParallelXYPlane())
	{	
		return false;
	}
	if(maxBound.z() > realAltitude && minBound.z() <= realAltitude)
	{
		return true;
	}

	//the triangle is not in bounds at all:
	return false;
}
bool Triangle3D::IntersectsXZPlane(double realAltitude)
{
    if(IsBad() || ParallelXZPlane())
    {
        return false;
    }
    if(maxBound.y() > realAltitude && minBound.y() <= realAltitude)
    {
        return true;
    }

    //the triangle is not in bounds at all:
    return false;
}

bool Triangle3D::IntersectsYZPlane(double realAltitude)
{
    if(IsBad() || ParallelYZPlane())
    {
        return false;
    }
    if(maxBound.x() > realAltitude && minBound.x() <= realAltitude)
    {
        return true;
    }

    //the triangle is not in bounds at all:
    return false;
}

bool Triangle3D::ParallelXYPlane()
{
	if((vertex[0].z() == vertex[1].z())&&(vertex[0].z() == vertex[2].z()))
	{
		return true;
	}
	return false;
}


bool Triangle3D::ParallelXZPlane()
{
    if((vertex[0].y() == vertex[1].y())&&(vertex[0].y() == vertex[2].y()))
    {
        return true;
    }
    return false;
}

bool Triangle3D::ParallelYZPlane()
{
    if((vertex[0].x() == vertex[1].x())&&(vertex[0].x() == vertex[2].x()))
    {
        return true;
    }
    return false;
}


float Triangle3D::GetArea()//获取面积
{
    QVector3D temp = QVector3D::crossProduct(vertex[1] - vertex[0], vertex[2] - vertex[0]);
    return temp.length()/2.0f;
}

bool Triangle3D::collideToCylinder(QVector3D botcenter,QVector3D topcenter,float R)
{    
    if(minBound.x()>botcenter.x()+R&&minBound.x()>topcenter.x()+R)return false;
    if(minBound.y()>botcenter.y()+R&&minBound.y()>topcenter.y()+R)return false;

    if(maxBound.x()<botcenter.x()-R&&maxBound.x()<topcenter.x()-R)return false;
    if(maxBound.y()<botcenter.y()-R&&maxBound.y()<topcenter.y()-R)return false;

    double LR=R;//*sqrt(3.0)/2.0;
    double dis=0;
    for(int i=0;i<3;i++)
    {
        int j=(i+1)%3;
         dis = dist3D_Segment_to_Segment(botcenter,topcenter,vertex[i],vertex[j]);
       if(dis<LR)
             return true;
    }
    QVector3D I;
    if(intersect3D_RayTriangle(topcenter, botcenter ,  &I )==1)
        return true;

    return false;
}

// dist3D_Segment_to_Segment(): get the 3D minimum distance between 2 segments
//    Input:  two 3D line segments S1 and S2
//    Return: the shortest distance between S1 and S2
float Triangle3D::dist3D_Segment_to_Segment( QVector3D S1P0,QVector3D S1P1,QVector3D S2P0,QVector3D S2P1)
{
    QVector3D   u = S1P1 - S1P0;
    QVector3D   v = S2P1 - S2P0;
    QVector3D   w = S1P0 - S2P0;
    float    a = QVector3D::dotProduct(u,u);         // always >= 0
    float    b = QVector3D::dotProduct(u,v);
    float    c = QVector3D::dotProduct(v,v);         // always >= 0
    float    d = QVector3D::dotProduct(u,w);
    float    e = QVector3D::dotProduct(v,w);
    float    D = a*c - b*b;        // always >= 0
    float    sc, sN, sD = D;       // sc = sN / sD, default sD = D >= 0
    float    tc, tN, tD = D;       // tc = tN / tD, default tD = D >= 0

    // compute the line parameters of the two closest points
    if (D < SMALL_NUM) { // the lines are almost parallel
        sN = 0.0;         // force using point P0 on segment S1
        sD = 1.0;         // to prevent possible division by 0.0 later
        tN = e;
        tD = c;
    }
    else {                 // get the closest points on the infinite lines
        sN = (b*e - c*d);
        tN = (a*e - b*d);
        if (sN < 0.0) {        // sc < 0 => the s=0 edge is visible
            sN = 0.0;
            tN = e;
            tD = c;
        }
        else if (sN > sD) {  // sc > 1  => the s=1 edge is visible
            sN = sD;
            tN = e + b;
            tD = c;
        }
    }

    if (tN < 0.0) {            // tc < 0 => the t=0 edge is visible
        tN = 0.0;
        // recompute sc for this edge
        if (-d < 0.0)
            sN = 0.0;
        else if (-d > a)
            sN = sD;
        else {
            sN = -d;
            sD = a;
        }
    }
    else if (tN > tD) {      // tc > 1  => the t=1 edge is visible
        tN = tD;
        // recompute sc for this edge
        if ((-d + b) < 0.0)
            sN = 0;
        else if ((-d + b) > a)
            sN = sD;
        else {
            sN = (-d +  b);
            sD = a;
        }
    }
    // finally do the division to get sc and tc
    sc = (fabs(sN) < SMALL_NUM ? 0.0 : sN / sD);
    tc = (fabs(tN) < SMALL_NUM ? 0.0 : tN / tD);

    // get the difference of the two closest points
    QVector3D   dP = w + (sc * u) - (tc * v);  // =  S1(sc) - S2(tc)

    return dP.length();   // return the closest distance
}
//===================================================================
// intersect3D_RayTriangle(): find the 3D intersection of a ray with a triangle
// Input:  a ray R, and a triangle T
// Output: *I = intersection point (when it exists)
// Return: -1 = triangle is degenerate (a segment or point)
//             0 =  disjoint (no intersect)
//             1 =  intersect in unique point I1
//             2 =  are in the same plane
int Triangle3D::intersect3D_RayTriangle( QVector3D RP0,  QVector3D RP1,  QVector3D* I )
{
    QVector3D    u, v, n;              // triangle vectors
    QVector3D    dir, w0, w;           // ray vectors
    float     r, a, b;              // params to calc ray-plane intersect

    // get triangle edge vectors and plane normal
    u = vertex[1] - vertex[0];
    v = vertex[2] - vertex[0];
    n = QVector3D::crossProduct(u ,v);              // cross product
    if (n==QVector3D(0,0,0))             // triangle is degenerate
        return -1;                  // do not deal with this case

    dir = RP1 - RP0;              // ray direction vector
    w0 = RP0 - vertex[0];
    a = -QVector3D::dotProduct(n,w0);
    b = QVector3D::dotProduct(n,dir);
    if (fabs(b) < SMALL_NUM)     // ray is  parallel to triangle plane
    {
        if (a==0)                 // ray lies in triangle plane
            return 2;
        else return 0;              // ray disjoint from plane
    }

    // get intersect point of ray with triangle plane
    r = a / b;
    if (r < 0.0)                    // ray goes away from triangle
        return 0;                   // => no intersect

     if (r > 1.0)   // for a segment, also test if (r > 1.0)
         return 0; //=> no intersect

    *I = RP0 + r * dir;            // intersect point of ray and plane

    // is I inside T?
    float    uu, uv, vv, wu, wv, D;
    uu = QVector3D::dotProduct(u,u);
    uv = QVector3D::dotProduct(u,v);
    vv = QVector3D::dotProduct(v,v);
    w = *I - vertex[0];
    wu = QVector3D::dotProduct(w,u);
    wv = QVector3D::dotProduct(w,v);
    D = uv*uv -uu *vv ;

    // get and test parametric coords
    float s, t;
    s = ((uv * wv) - (vv* wu)) / D;
    if (s < 0.0 || s > 1.0)         // I is outside T
        return 0;

    t = ((uv* wu) -(uu* wv)) / D;
    if (t < 0.0 || (s + t) > 1.0)  // I is outside T
        return 0;

    return 1;                       // I is in T
}
