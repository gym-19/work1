//切片算法用的线段、层片、三角面元结构。
#ifndef SEGMENT_H
#define SEGMENT_H
#include <QVector2D>
#include <QVector3D>

//for use with slices!
class Segment
{
public:
    QVector2D p1;//起点
    QVector2D p2;//终点

	QVector2D normal;

	//neighbors
	Segment* trailingSeg; //defined as the segment touching point 1
	Segment* leadingSeg; //defined as the segment touching point 2

	bool CorrectPointOrder();//swaps endpoints to match the normal vector convention

	Segment();
	Segment(QVector2D point1, QVector2D point2);

	void FormNormal();
	bool chucked;

    //for sorting
    static bool lessthanX(Segment* i,Segment* j)
    {
        return (i->p1.x() < j->p1.x());
    }
private:
};

class Segment3D
{
public:
    QVector3D p1;//起点
    QVector3D p2;//终点

    QVector3D normal;

    //neighbors
    Segment3D* trailingSeg; //defined as the segment touching point 1
    Segment3D* leadingSeg; //defined as the segment touching point 2

    bool CorrectPointOrder();//swaps endpoints to match the normal vector convention

    Segment3D();
    Segment3D(QVector3D point1, QVector3D point2);

    void FormNormal();
    bool chucked;

    //for sorting
    static bool lessthanX(Segment3D* i,Segment3D* j)
    {
        return (i->p1.x() < j->p1.x());
    }
private:
};

#endif
