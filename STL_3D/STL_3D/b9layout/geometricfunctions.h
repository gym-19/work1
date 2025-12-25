//几何算法合集（求交、投影、布尔等）。
#ifndef GEOMETRICFUNCTIONS_H
#define GEOMETRICFUNCTIONS_H

#include "math.h"
#include "qmath.h"
#include <QVector2D>
#include <QVector3D>
#include <QList>
#include "support/utils/polygon.h"


#define TO_RAD 0.01745329251994329
#define SIMPLIFY_THRESH 0.001
#define GLROTATEMINI0   0.000001

class QVector2D;
class QVector3D;
class Segment;
class Segment3D;

//Utility Prototypes
bool IsZero(double number, double tolerance);
bool PointsShare(QVector2D point1, QVector2D point2, double tolerance);
bool PointsShare(QVector3D point1, QVector3D point2, double tolerance);
int PointLineCompare(QVector2D pointm, QVector2D dir, QVector2D quarrypoint);//return -1,0,1 for one side of line, one line, and other side of line.
int PointLineCompare(QVector3D pointm, QVector3D dir, QVector3D quarrypoint);//return -1,0,1 for one side of line, one line, and other side of line.

double Distance2D(QVector2D point1, QVector2D point2);
double Distance3D(QVector3D point1, QVector3D point2);
inline QVector3D RotateVector(QVector3D &vec, double angledeg, QVector3D axis)//choose 1 axis of rotation at a time..
{
    double prevx;
    double prevy;
    double prevz;
    double cosval = qCos( angledeg * TO_RAD );
    double sinval = qSin( angledeg * TO_RAD );

    if(axis.x())
    {
        prevx = vec.x();
        prevy = vec.y();
        prevz = vec.z();
        vec.setY( prevy * cosval - prevz * sinval);
        vec.setZ( prevy * sinval + prevz * cosval);
    }

    if(axis.y())
    {
        prevx = vec.x();
        prevy = vec.y();
        prevz = vec.z();
        vec.setZ( prevz * cosval - prevx * sinval);
        vec.setX( prevz * sinval + prevx * cosval);
    }

    if(axis.z())
    {
        prevx = vec.x();
        prevy = vec.y();
        prevz = vec.z();
        vec.setX( prevx * cosval - prevy * sinval);
        vec.setY( prevx * sinval + prevy * cosval);
    }
    return vec;
}
inline QVector3D GLRotateVector(QVector3D &vec, double angledeg, QVector3D axis)//choose 1 axis of rotation at a time..
{
    if(fabs(angledeg)<GLROTATEMINI0||axis.length()<GLROTATEMINI0)
        return vec;
    vec = vec*qCos(angledeg* TO_RAD)+
          QVector3D::crossProduct(axis,vec)*qSin(angledeg* TO_RAD)+
          axis*(QVector3D::dotProduct(axis,vec)*(1-qCos(angledeg* TO_RAD)));
    return vec;
}

bool VectorComponentsEqual(QVector3D &vec);
double VectorMaxComponentLength(QVector3D vec);
bool SegmentIntersection(QVector2D &result, QVector2D seg11, QVector2D seg12, QVector2D seg21, QVector2D seg22) ;
bool SegmentsAffiliated(Segment* seg1, Segment* seg2, double epsilon);
double MinAngleBetweenVectors(QVector3D a, QVector3D b);
int get_line_intersection(
    float p0_x, float p0_y, float p1_x, float p1_y,
    float p2_x, float p2_y, float p3_x, float p3_y,
    float *i_x, float *i_y);
int pointAndLine(QVector2D pt1,QVector2D pt2,QVector2D pt);
QVector2D shadowPointOfPointToLine(QVector2D A,QVector2D StartP,QVector2D EndP);

QVector3D Type0_Comp_Point(QVector3D StartP,QVector3D EndP,float r, QVector2D A,bool iscover,int type);
bool Type0_Comp(QVector3D StartP,QVector3D EndP,float r, cura::PolygonRef poly,QList<QVector3D> *result3D,bool iscover,int type);

QVector3D Type2_Comp_Point(QVector3D CenterP,float r, QVector2D A,bool iscover,int type);
bool Type2_Comp(QVector3D CenterP,float r, cura::PolygonRef poly,QList<QVector3D> *result3D,bool iscover,int type);

QVector3D Type4_Comp_Point(QVector3D CenterP,float Angle,float rotate, QVector2D A,bool iscover);
bool Type4_Comp(QVector3D CenterP,float Angle,float rotate, cura::PolygonRef poly,QList<QVector3D> *result3D,bool iscover);

QVector3D Type5_Comp_Point(QVector3D StartP,QVector3D EndP,float r,float Angle ,QVector2D A,bool iscover);
bool Type5_Comp(QVector3D StartP,QVector3D EndP,float r,float Angle ,cura::PolygonRef poly,QList<QVector3D> *result3D,bool iscover);

#endif
