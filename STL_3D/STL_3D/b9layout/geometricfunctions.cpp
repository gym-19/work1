
#include "geometricfunctions.h"
#include "math.h"
#include <algorithm>
#include "qmath.h"
#include "segment.h"
#include <QVector2D>
#include <QVector3D>
#include <QDebug>

//Utility Function implementation
bool IsZero(double number, double tolerance)
{
	if(fabs(number) <= tolerance)
	{
		return true;
	}
	return false;
}

bool PointsShare(QVector2D point1, QVector2D point2, double tolerance)
{
    if(IsZero(point2.x() - point1.x(),tolerance) &&
       IsZero(point2.y() - point1.y(),tolerance))
	{
		return true;
	}
	return false;
}

bool PointsShare(QVector3D point1, QVector3D point2, double tolerance)
{
    if(IsZero(point2.x() - point1.x(),tolerance) &&
       IsZero(point2.y() - point1.y(),tolerance) &&
       IsZero(point2.z() - point1.z(),tolerance))
    {
        return true;
    }
    return false;
}
//returns 1 if point is on right, -1 if point is on left
int PointLineCompare(QVector2D pointm, QVector2D dir, QVector2D quarrypoint)
{
	double position = (dir.x()*(quarrypoint.y() - pointm.y())) - (dir.y()*(quarrypoint.x() - pointm.x()));
	return -int(ceil(position));
}
int PointLineCompare(QVector3D pointm, QVector3D dir, QVector3D quarrypoint)
{
    double position = (dir.x()*(quarrypoint.y() - pointm.y())) - (dir.y()*(quarrypoint.x() - pointm.x()));
    return -int(ceil(position));
}


bool SegmentIntersection(QVector2D &result, QVector2D seg11, QVector2D seg12, QVector2D seg21, QVector2D seg22)
{
	// Store the values for fast access and easy
	// equations-to-code conversion
	double x1 = seg11.x(), x2 = seg12.x(), x3 = seg21.x(), x4 = seg22.x();
	double y1 = seg11.y(), y2 = seg12.y(), y3 = seg21.y(), y4 = seg22.y();
 
	double d = (x1 - x2) * (y3 - y4) - (y1 - y2) * (x3 - x4);
	// If d is zero, there is no intersection
	if (d == 0) return NULL;

	// Get the x and y
	double pre = (x1*y2 - y1*x2), post = (x3*y4 - y3*x4);
	double x = ( pre * (x3 - x4) - (x1 - x2) * post ) / d;
	double y = ( pre * (y3 - y4) - (y1 - y2) * post ) / d;
 
	// Check if the x and y coordinates are within both lines
	if ( x < std::min(x1, x2) || x > std::max(x1, x2) ||
	x < std::min(x3, x4) || x > std::max(x3, x4) ) return false;
	if ( y < std::min(y1, y2) || y > std::max(y1, y2) ||
	y < std::min(y3, y4) || y > std::max(y3, y4) ) return false;
 
	// Return the point of intersection
	result.setX(x);
	result.setY(y);
	return true;
}

bool SegmentsAffiliated(Segment* seg1, Segment* seg2, double epsilon)
{
    if(Distance2D(seg1->p2,seg2->p1) < epsilon ||
       Distance2D(seg1->p1,seg2->p1) < epsilon ||
       Distance2D(seg1->p2,seg2->p2) < epsilon ||
       Distance2D(seg1->p1,seg2->p2) < epsilon)
			return true;

	return false;
}
bool SegmentsAffiliated(Segment3D* seg1, Segment3D* seg2, double epsilon)
{
    if(Distance3D(seg1->p2,seg2->p1) < epsilon ||
       Distance3D(seg1->p1,seg2->p1) < epsilon ||
       Distance3D(seg1->p2,seg2->p2) < epsilon ||
       Distance3D(seg1->p1,seg2->p2) < epsilon)
            return true;

    return false;
}

double Distance2D(QVector2D point1, QVector2D point2)
{
	return sqrt( pow((point2.x()-point1.x()),2) + pow((point2.y()-point1.y()),2));
}

double Distance3D(QVector3D point1, QVector3D point2)
{
	return sqrt( pow((point2.x()-point1.x()),2) + pow((point2.y()-point1.y()),2) + pow((point2.z()-point1.z()),2));
}

bool VectorComponentsEqual(QVector3D &vec)
{
    if((vec.x() == vec.y()) && vec.x() == vec.z())
        return true;

    return false;
}

//returns the length of the largest compent in the vector.
double VectorMaxComponentLength(QVector3D vec)
{
    double max = -1.0;

    if(abs(vec.x()) > max)
        max = abs(vec.x());
    if(abs(vec.y()) > max)
        max = abs(vec.y());
    if(abs(vec.z()) > max)
        max = abs(vec.z());
    return max;
}

//returns the angle between 2 3dimentional vectors.
double MinAngleBetweenVectors(QVector3D a, QVector3D b)
{
    double dot = QVector3D::dotProduct(a,b);
    if(dot > 1)
        dot = 1;
    if(dot < -1)
        dot = -1;

    return acos(dot);
}
/*     ߶  󽻵 */
int get_line_intersection(
    float p0_x, float p0_y, float p1_x, float p1_y,
    float p2_x, float p2_y, float p3_x, float p3_y,
    float *i_x, float *i_y)
{
    float s02_x, s02_y, s10_x, s10_y, s32_x, s32_y, s_numer, t_numer, denom, t;
    s10_x = p1_x - p0_x;
    s10_y = p1_y - p0_y;
    s32_x = p3_x - p2_x;
    s32_y = p3_y - p2_y;

    denom = s10_x * s32_y - s32_x * s10_y;
    if (denom == 0)//ƽ л   
        return 0; // Collinear
    bool denomPositive = denom > 0;

    s02_x = p0_x - p2_x;
    s02_y = p0_y - p2_y;
    s_numer = s10_x * s02_y - s10_y * s02_x;
    if ((s_numer < 0) == denomPositive)//     Ǵ  ڵ   0  С ڵ   1 ģ    ӷ ĸ    ͬ   ҷ   С ڵ  ڷ ĸ
        return 0; // No collision

    t_numer = s32_x * s02_y - s32_y * s02_x;
    if ((t_numer < 0) == denomPositive)
        return 0; // No collision

    if (fabs(s_numer) > fabs(denom) || fabs(t_numer) > fabs(denom))
        return 0; // No collision
    // Collision detected
    t = t_numer / denom;
    if (i_x != NULL)
        *i_x = p0_x + (t * s10_x);
    if (i_y != NULL)
        *i_y = p0_y + (t * s10_y);

    return 1;
}
/* жϵ       λ ù ϵ*/
int pointAndLine(QVector2D pt1,QVector2D pt2,QVector2D pt)
{
    double temp=(pt1.y()-pt2.y())*pt.x()
            +(pt2.x()-pt1.x())*pt.y()
            +pt1.x()*pt2.y()-pt2.x()*pt1.y();
    if(temp>0)
    {
        return 1; //"    ʸ     "
    }
    else if(temp<0)
    {
        return -1;//"    ʸ   ұ "
    }
    else
    {
        return 0;
    }
}
//    ֱ   ϵ ͶӰ
/*
        A
       /|\A_
      / | \
     /  |  \
    /   |   \
  B --------- C
        D
BA  BC ϵ ͶӰ    BA    BC ķ       
*/
QVector2D shadowPointOfPointToLine(QVector2D A,QVector2D StartP,QVector2D EndP)
{
    QVector2D B = StartP;
    QVector2D C = EndP;

    QVector2D BC = C - B;
    QVector2D BA = A - B;
    BC.normalize();
    QVector2D BD = QVector2D::dotProduct(BA,BC) * BC;
    QVector2D D = B + BD;
    return D;
}
QVector3D Type0_Comp_Point(QVector3D StartP,QVector3D EndP,float r, QVector2D A,bool iscover,int type)
{
    QVector2D B = StartP.toVector2D();
    QVector2D C = EndP.toVector2D();

    QVector2D BC  = C - B;
    QVector2D BA  = A - B;

    BC.normalize();
    QVector2D BD  = QVector2D::dotProduct(BA,BC) * BC;/*           ϵ ͶӰ*/

    QVector2D DA  = BA - BD;
    if(iscover)
    {
        QVector2D DA_ = DA.normalized()*r*fabs(sin(DA.length()/r));
        QVector2D BA_ = DA_+BD;
        QVector3D A_;
        A_.setX((B+BA_).x());
        A_.setY((B+BA_).y());
        if(type==0)
            A_.setZ( r*cos(DA.length()/r)+StartP.z());
        else
            A_.setZ(-r*cos(DA.length()/r)+StartP.z());
        return A_;
    }
    else
    {
        QVector3D A_;
        A_.setX(A.x());
        A_.setY(A.y());
        if(DA.length()>r)
            A_.setZ(0);
        else
        {
            if(type==0)
                A_.setZ( r*sin(acos(DA.length()/r))+StartP.z());
            else
                A_.setZ(-r*sin(acos(DA.length()/r))+StartP.z());
        }
        return A_;
    }
}
QVector3D Type2_Comp_Point(QVector3D CenterP,float r, QVector2D A,bool iscover,int type)
{
    QVector2D B = CenterP.toVector2D();

    QVector2D BA  = A - B;

    if(iscover)
    {
        QVector2D BA_ = BA.normalized()*r*fabs(sin(BA.length()/r));

        QVector3D A_;
        A_.setX((B+BA_).x());
        A_.setY((B+BA_).y());
        if(type==2)
            A_.setZ( r*cos(BA.length()/r)+CenterP.z());
        else
            A_.setZ(-r*cos(BA.length()/r)+CenterP.z());
        return A_;
    }
    else
    {
        QVector3D A_;
        A_.setX(A.x());
        A_.setY(A.y());
        if(BA.length()>r)
            A_.setZ(0);
        else
        {
            if(type==2)
                A_.setZ( r*sin(acos(BA.length()/r))+CenterP.z());
            else
                A_.setZ(-r*sin(acos(BA.length()/r))+CenterP.z());
        }
        return A_;
    }
}

QVector3D Type4_Comp_Point(QVector3D CenterP,float Angle,float rotate, QVector2D A,bool iscover)
{
    QVector2D B = CenterP.toVector2D();

    QVector2D BC  = QVector2D(cos(rotate*M_PI/180.0f+M_PI/2.0f),sin(rotate*M_PI/180.0f+M_PI/2.0f));

    QVector2D BA  = A - B;

    BC.normalize();
    QVector2D BD  = QVector2D::dotProduct(BA,BC) * BC;/*           ϵ ͶӰ*/

    QVector2D DA  = BA - BD;
    if(iscover)
    {
        QVector2D DA_ = DA.normalized()*DA.length()*cos(Angle*M_PI/180.0f);
        QVector2D BA_ = DA_+BD;

        QVector3D A_;
        A_.setX((B+BA_).x());
        A_.setY((B+BA_).y());
        float sign = PointLineCompare(CenterP.toVector2D(),BC,A)<0?1.0f:-1.0f;
        A_.setZ(sign*DA.length()*sin(Angle*M_PI/180.0f)+CenterP.z());

        return A_;
    }
    else
    {
        QVector3D A_;
        A_.setX(A.x());
        A_.setY(A.y());
        float sign = PointLineCompare(CenterP.toVector2D(),BC,A)<0?1.0f:-1.0f;
        A_.setZ(sign*DA.length()*tan(Angle*M_PI/180.0f)+CenterP.z());
        return A_;
    }
}

QVector3D Type5_Comp_Point(QVector3D StartP,QVector3D EndP,float r,float Angle ,QVector2D A,bool iscover)
{
    QVector2D B = QVector2D(StartP.x(),StartP.y());
    QVector2D C = QVector2D(EndP.x(),EndP.y());

    QVector2D BC  = C - B;
    QVector2D BA  = A - B;

    BC.normalize();
    QVector2D BD  = QVector2D::dotProduct(BA,BC) * BC;/*           ϵ ͶӰ*/

    QVector2D DA  = BA - BD;

    if(iscover)
    {
        QVector2D BO = 0.5f*QVector2D((EndP-StartP).x(),(EndP-StartP).y());
        QVector2D BD_ = (BD-BO)*cos(Angle*M_PI/180.0f)+BO;
        float r_=BD_.length()*tan(Angle*M_PI/180.0f);
        QVector2D DA_ = DA.normalized()*r_*fabs(sin(DA.length()/r_));
        QVector2D BA_ = DA_+BD_;
        QVector3D A_;
        A_.setX((B+BA_).x());
        A_.setY((B+BA_).y());
        A_.setZ( r_*cos(DA.length()/r_)+StartP.z());
        return A_;
    }
    else
    {        
        float r_=BD.length()*tan(Angle*M_PI/180.0f);
        QVector3D A_;
        A_.setX(A.x());
        A_.setY(A.y());
        if(DA.length()>r_)
            A_.setZ(0);
        else
        {
            A_.setZ( r_*sin(acos(DA.length()/r_))+StartP.z());
        }
        return A_;
    }
}

bool Type0_Comp(QVector3D StartP,QVector3D EndP,float r,
                 cura::PolygonRef poly,QList<QVector3D> *result3D,bool iscover,int type)
{
    float step=0.1;
    for(int i=0;i<poly.size();i++)
    {
        if(i==0)
            result3D->push_back(Type0_Comp_Point(StartP,EndP,r,QVector2D(INT2MM(poly[i].X),INT2MM(poly[i].Y)),iscover,type));
        else
        {
            QVector2D prep = QVector2D(INT2MM(poly[i-1].X),INT2MM(poly[i-1].Y));
            QVector2D lastp = QVector2D(INT2MM(poly[i].X),INT2MM(poly[i].Y));
            QVector2D stepdir = (lastp-prep).normalized();
            QVector2D currp;
            for(currp = prep + stepdir*step;(currp - prep).length()<=(lastp-prep).length(); currp+= stepdir*step )
            {
                result3D->push_back(Type0_Comp_Point(StartP,EndP,r,currp,iscover,type));
            }
            if(currp!=lastp)
                result3D->push_back(Type0_Comp_Point(StartP,EndP,r,lastp,iscover,type));
        }
    }
    return false;
}

bool Type2_Comp(QVector3D CenterP,float r, cura::PolygonRef poly,QList<QVector3D> *result3D,bool iscover,int type)
{
    float step=0.1;
    for(int i=0;i<poly.size();i++)
    {
        if(i==0)
            result3D->push_back(Type2_Comp_Point(CenterP,r,QVector2D(INT2MM(poly[i].X),INT2MM(poly[i].Y)),iscover,type));
        else
        {
            QVector2D prep = QVector2D(INT2MM(poly[i-1].X),INT2MM(poly[i-1].Y));
            QVector2D lastp = QVector2D(INT2MM(poly[i].X),INT2MM(poly[i].Y));
            QVector2D stepdir = (lastp-prep).normalized();
            QVector2D currp;
            for(currp = prep + stepdir*step;(currp - prep).length()<=(lastp-prep).length(); currp+= stepdir*step )
            {
                result3D->push_back(Type2_Comp_Point(CenterP,r,currp,iscover,type));
            }
            if(currp!=lastp)
                result3D->push_back(Type2_Comp_Point(CenterP,r,lastp,iscover,type));
        }
    }
    return false;
}

bool Type4_Comp(QVector3D CenterP,float Angle,float rotate, cura::PolygonRef poly,QList<QVector3D> *result3D,bool iscover)
{
    float step=0.1;
    for(int i=0;i<poly.size();i++)
    {
        if(i==0)
            result3D->push_back(Type4_Comp_Point(CenterP,Angle,rotate,QVector2D(INT2MM(poly[i].X),INT2MM(poly[i].Y)),iscover));
        else
        {
            QVector2D prep = QVector2D(INT2MM(poly[i-1].X),INT2MM(poly[i-1].Y));
            QVector2D lastp = QVector2D(INT2MM(poly[i].X),INT2MM(poly[i].Y));
            QVector2D stepdir = (lastp-prep).normalized();
            QVector2D currp;
            for(currp = prep + stepdir*step;(currp - prep).length()<=(lastp-prep).length(); currp+= stepdir*step )
            {
                result3D->push_back(Type4_Comp_Point(CenterP,Angle,rotate,currp,iscover));
            }
            if(currp!=lastp)
                result3D->push_back(Type4_Comp_Point(CenterP,Angle,rotate,lastp,iscover));
        }
    }
    return false;
}

bool Type5_Comp(QVector3D StartP,QVector3D EndP,float r,float Angle,
                 cura::PolygonRef poly,QList<QVector3D> *result3D,bool iscover)
{
    if(Angle==0)
        Type0_Comp(StartP, EndP, r,poly,result3D,iscover,0);
    else
    {
        float step=0.1;
        for(int i=0;i<poly.size();i++)
        {
            if(i==0)
                result3D->push_back(Type5_Comp_Point(StartP,EndP,r,Angle,QVector2D(INT2MM(poly[i].X),INT2MM(poly[i].Y)),iscover));
            else
            {
                QVector2D prep = QVector2D(INT2MM(poly[i-1].X),INT2MM(poly[i-1].Y));
                QVector2D lastp = QVector2D(INT2MM(poly[i].X),INT2MM(poly[i].Y));
                QVector2D stepdir = (lastp-prep).normalized();
                QVector2D currp;
                for(currp = prep + stepdir*step;(currp - prep).length()<=(lastp-prep).length(); currp+= stepdir*step )
                {
                    result3D->push_back(Type5_Comp_Point(StartP,EndP,r,Angle,currp,iscover));
                }
                if(currp!=lastp)
                    result3D->push_back(Type5_Comp_Point(StartP,EndP,r,Angle,lastp,iscover));
            }
        }
    }
    return false;
}

