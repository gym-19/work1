#ifndef UTILS_POLYGON_H
#define UTILS_POLYGON_H

#include <vector>
#include <assert.h>
#include <float.h>
using std::vector;
#include <support/libs/clipper/clipper.hpp>
#include <algorithm>    // std::reverse, fill_n array
#include <cmath> // fabs
#include <limits> // int64_t.min
#include "intpoint.h"
#include "support/utils/linearAlg2D.h" // pointLiesOnTheRightOfLine

//#define CHECK_POLY_ACCESS
#ifdef CHECK_POLY_ACCESS
#define POLY_ASSERT(e) assert(e)
#else
#define POLY_ASSERT(e) do {} while(0)
#endif

namespace cura {

const static int clipper_init = (0);
#define NO_INDEX (std::numeric_limits<unsigned int>::max())

class PolygonRef
{
    ClipperLib::Path* polygon;

    PolygonRef()
    : polygon(nullptr)
    {}
public:
    PolygonRef(ClipperLib::Path& polygon)
    : polygon(&polygon)
    {}

    unsigned int size() const
    {
        return polygon->size();
    }

    Point& operator[] (unsigned int index) const
    {
        POLY_ASSERT(index < size());
        return (*polygon)[index];
    }

    void* data()
    {
        return polygon->data();
    }

    void add(const Point p)
    {
        polygon->emplace_back(p);
    }

    void remove(unsigned int index)
    {
        POLY_ASSERT(index < size());
        polygon->erase(polygon->begin() + index);
    }

    void clear()
    {
        polygon->clear();
    }

    bool orientation() const
    {
        return ClipperLib::Orientation(*polygon);
    }

    void reverse()
    {
        ClipperLib::ReversePath(*polygon);
    }

    int64_t polygonLength() const
    {
        int64_t length = 0;
        Point p0 = (*polygon)[polygon->size()-1];
        for(unsigned int n=0; n<polygon->size(); n++)
        {
            Point p1 = (*polygon)[n];
            length += vSize(p0 - p1);
            p0 = p1;
        }
        return length;
    }
	int64_t openpolygonLength() const
	{
		int64_t length = 0;
		Point p0 = (*polygon)[0];
		for (unsigned int n = 1; n < polygon->size(); n++)
		{
			Point p1 = (*polygon)[n];
			length += vSize(p0 - p1);
			p0 = p1;
		}
		return length;
	}

    double area() const
    {
        return ClipperLib::Area(*polygon);
    }

    Point centerOfMass() const
    {
        double x = 0, y = 0;
        Point p0 = (*polygon)[polygon->size()-1];
        for(unsigned int n=0; n<polygon->size(); n++)
        {
            Point p1 = (*polygon)[n];
            double second_factor = (p0.X * p1.Y) - (p1.X * p0.Y);

            x += double(p0.X + p1.X) * second_factor;
            y += double(p0.Y + p1.Y) * second_factor;
            p0 = p1;
        }

        double area = Area(*polygon);
        x = x / 6 / area;
        y = y / 6 / area;

        if (x < 0)
        {
            x = -x;
            y = -y;
        }
        return Point(x, y);
    }

	Point centerOfMass2() const
	{
		double x = 0, y = 0;
		Point p0 = (*polygon)[polygon->size() - 1];
		for (unsigned int n = 0; n<polygon->size(); n++)
		{
			Point p1 = (*polygon)[n];
			double second_factor = (p0.X * p1.Y) - (p1.X * p0.Y);

			x += double(p0.X + p1.X) * second_factor;
			y += double(p0.Y + p1.Y) * second_factor;
			p0 = p1;
		}

		double area = Area(*polygon);
		x = x / 6 / area;
		y = y / 6 / area;

		return Point(x, y);
	}

    Point closestPointTo(Point p)
    {
        Point ret = p;
        float bestDist = FLT_MAX;
        for(unsigned int n=0; n<polygon->size(); n++)
        {
            float dist = vSize2f(p - (*polygon)[n]);
            if (dist < bestDist)
            {
                ret = (*polygon)[n];
                bestDist = dist;
            }
        }
        return ret;
    }
    
    //Check if we are inside the polygon. We do this by tracing from the point towards the negative X direction,
    //  every line we cross increments the crossings counter. If we have an even number of crossings then we are not inside the polygon.
    bool inside(Point p)
    {
        if (polygon->size() < 1)
            return false;
        
        int crossings = 0;
        Point p0 = (*polygon)[polygon->size()-1];
        for(unsigned int n=0; n<polygon->size(); n++)
        {
            Point p1 = (*polygon)[n];
            
            if ((p0.Y >= p.Y && p1.Y < p.Y) || (p1.Y > p.Y && p0.Y <= p.Y))
            {
                int64_t x = p0.X + (p1.X - p0.X) * (p.Y - p0.Y) / (p1.Y - p0.Y);
                if (x >= p.X)
                    crossings ++;
            }
            p0 = p1;
        }
        return (crossings % 2) == 1;
    }

	void simplifyForOpen(int smallest_line_segment_squared, int allowed_error_distance_squared){
		PolygonRef& thiss = *this;
		
		int delSize = 1;
		if (size() <= delSize)
		{
			clear();
			return; 
		}
		
		{ // remove segments smaller than allowed_error_distance
		// this is neccesary in order to avoid the case where a long segment is followed by a lot of small segments would get simplified to a long segment going to the wrong end point
		//  .......                _                 _______
		// |                      /                 |
		// |     would become    /    instead of    |
		// |                    /                   |
			Point* last = &thiss[0];

			unsigned int writing_idx = 1;
			for (unsigned int poly_idx = 1; poly_idx < size(); poly_idx++)
			{
				Point& here = thiss[poly_idx];
				if (vSize2(*last - here) < smallest_line_segment_squared)
				{
					// don't add the point
				}
				else 
				{
					thiss[writing_idx] = here;
					writing_idx++;
					last = &here;
				}
			}
			polygon->erase(polygon->begin() + writing_idx , polygon->end());
		}
		if (size() <= delSize)
		{
			clear();
			return;
		}	
		Point* last = &thiss[0];
		unsigned int writing_idx = 1;
		for (unsigned int poly_idx = 1; poly_idx < (int)size()-1; poly_idx++)
		{
			Point& here = thiss[poly_idx];
			if ( vSize2(here-*last) < allowed_error_distance_squared )
			{
				// don't add the point to the result
				continue;
			}
			Point& next = thiss[poly_idx+1];
			char here_is_beyond_line = 0;
			int64_t error2 = LinearAlg2D::getDist2FromLineSegment(*last, here, next, &here_is_beyond_line);
			if (here_is_beyond_line == 0 && error2 < allowed_error_distance_squared)
			{// don't add the point to the result
			} else 
			{
				thiss[writing_idx] = here;
				writing_idx++;
				last = &here;
			}
		}
		thiss[writing_idx] = thiss[size()-1];
		writing_idx++;
		polygon->erase(polygon->begin() + writing_idx , polygon->end());
		
				
		if (size() <= delSize)
		{
			clear();
			return;
		}
	}
    
    ClipperLib::Path::reference back() const
    {
        return polygon->back();
    }
    ClipperLib::Path::iterator begin()
    {
        return polygon->begin();
    }

    ClipperLib::Path::iterator end()
    {
        return polygon->end();
    }

    ClipperLib::Path::const_iterator begin() const
    {
        return polygon->begin();
    }

    ClipperLib::Path::const_iterator end() const
    {
        return polygon->end();
    }
	void  extend_end(double distance)
	{
		// relocate last point by extending the last segment by the specified length	
		(*polygon)[(*polygon).size() - 1] = point_at(distance, (*polygon)[polygon->size() - 2], (*polygon)[polygon->size() - 1]);
		return;
	}

	void  extend_start(double distance)
	{
		// relocate first point by extending the first segment by the specified length
		(*polygon)[0] = point_at(distance, (*polygon)[1], (*polygon)[0]);;
		return;
	}

	Point point_at(double distance, Point startpoint, Point endpoint)
	{
		double len = sqrt((startpoint.X - endpoint.X)*(startpoint.X - endpoint.X) + (startpoint.Y - endpoint.Y)*(startpoint.Y - endpoint.Y));
		if (endpoint.X != startpoint.X)
			endpoint.X = (endpoint.X + (endpoint.X - startpoint.X) * distance / len);
		if (endpoint.Y != startpoint.Y)
			endpoint.Y = (endpoint.Y + (endpoint.Y - startpoint.Y) * distance / len);
		return endpoint;
	}
    friend class Polygons;
    friend class Polygon;
};

class Polygon : public PolygonRef
{
    ClipperLib::Path poly;
public:
    Polygon()
    : PolygonRef(poly)
    {
    }

    Polygon(const PolygonRef& other)
    : PolygonRef(poly)
    {
        poly = *other.polygon;
    }
};

class Polygons
{
protected:
    ClipperLib::Paths polygons;
public:
    unsigned int size() const
    {
        return polygons.size();
    }

    Polygons operator+ (Point p)
	{
		Polygons polys;
	    for(unsigned int i=0; i<polygons.size(); i++)
        {
			PolygonRef poly = polys.newPoly();
            for(unsigned int n=0; n<polygons[i].size(); n++)
            {
                poly.add(polygons[i][n] + p);
            }
        }
		return polys;
	}
    PolygonRef operator[] (unsigned int index)
    {
        POLY_ASSERT(index < size());
        return PolygonRef(polygons[index]);
    }

    // 1) 支持 const 下的 operator[]
    PolygonRef operator[](unsigned int index) const
    {
        POLY_ASSERT(index < size());
        // PolygonRef 是 view，这里不严格保证 const 语义，但能让编译通过
        return PolygonRef(const_cast<ClipperLib::Path&>(polygons[index]));
    }

    // 2) 支持 range-based for
    ClipperLib::Paths::iterator begin() { return polygons.begin(); }
    ClipperLib::Paths::iterator end()   { return polygons.end(); }
    ClipperLib::Paths::const_iterator begin() const { return polygons.begin(); }
    ClipperLib::Paths::const_iterator end()   const { return polygons.end(); }
    ClipperLib::Paths::const_iterator cbegin() const { return polygons.cbegin(); }
    ClipperLib::Paths::const_iterator cend()   const { return polygons.cend(); }


    void remove(unsigned int index)
    {
        POLY_ASSERT(index < size());
        polygons.erase(polygons.begin() + index);
    }
    void clear()
    {
        polygons.clear();
    }
    void add(const PolygonRef& poly)
    {
        polygons.emplace_back(*poly.polygon);
    }
    void add(const Polygons& other)
    {
        for(unsigned int n=0; n<other.polygons.size(); n++)
            polygons.emplace_back(other.polygons[n]);
    }
    PolygonRef newPoly()
    {
        polygons.emplace_back(ClipperLib::Path());
        return PolygonRef(polygons[polygons.size()-1]);
    }

    Polygons() {}
    Polygons(const Polygons& other) { polygons = other.polygons; }
    Polygons& operator=(const Polygons& other) { polygons = other.polygons; return *this; }
    Polygons difference(const Polygons& other, bool isClosed=true) const
    {
        Polygons ret;
        ClipperLib::Clipper clipper(clipper_init);
        clipper.AddPaths(polygons, ClipperLib::ptSubject, isClosed);
        clipper.AddPaths(other.polygons, ClipperLib::ptClip, true);
		if(isClosed)
		{
			clipper.Execute(ClipperLib::ctDifference, ret.polygons);
		}else
		{
			vector<Polygons> vRet;
			ClipperLib::PolyTree resultPolyTree;
			clipper.Execute(ClipperLib::ctDifference, resultPolyTree);
			_processPolyTreeNode(&resultPolyTree, vRet);
			for(int i = 0; i < vRet.size(); i++)
			{
				ret.add(vRet[i]);
			}
		}
        return ret;
    }
    Polygons unionPolygons(const Polygons& other) const
    {
        Polygons ret;
        ClipperLib::Clipper clipper(clipper_init);
        clipper.AddPaths(polygons, ClipperLib::ptSubject, true);
        clipper.AddPaths(other.polygons, ClipperLib::ptSubject, true);
        clipper.Execute(ClipperLib::ctUnion, ret.polygons, ClipperLib::pftNonZero, ClipperLib::pftNonZero);
        return ret;
    }
    Polygons intersection(const Polygons& other, bool isClosed=true) const
    {
        Polygons ret;
        vector<Polygons> vRet;
        ClipperLib::Clipper clipper(clipper_init);
        ClipperLib::PolyTree resultPolyTree;
        clipper.AddPaths(polygons, ClipperLib::ptSubject, isClosed);
		clipper.AddPaths(other.polygons, ClipperLib::ptClip, true);
		if(isClosed)
		{
			clipper.Execute(ClipperLib::ctIntersection, ret.polygons);
		}else
		{
			clipper.Execute(ClipperLib::ctIntersection, resultPolyTree);
			_processPolyTreeNode(&resultPolyTree, vRet);
			for(int i = 0; i < vRet.size(); i++)
			{
				ret.add(vRet[i]);
			}
		}
        return ret;
    }
    Polygons offset(int distance) const
    {
        Polygons ret;
        ClipperLib::ClipperOffset clipper;
        clipper.AddPaths(polygons, ClipperLib::jtMiter, ClipperLib::etClosedPolygon);
        clipper.MiterLimit = 2.0;
        clipper.Execute(ret.polygons, distance);
        return ret;
    }

	Polygons offset2(const double delta1, const double delta2, ClipperLib::JoinType joinType = ClipperLib::jtMiter, double miterLimit = 3)
	{
		ClipperLib::Paths input;
		input = polygons;

		// prepare ClipperOffset object
		ClipperLib::ClipperOffset co;
		if (joinType == ClipperLib::jtRound)
		{
			co.ArcTolerance = miterLimit;
		}
		else
		{
			co.MiterLimit = miterLimit;
		}

		// perform first offset
		ClipperLib::Paths output1;
		co.AddPaths(input, joinType, ClipperLib::etClosedPolygon);
		co.Execute(output1, (delta1));

		// perform second offset
		ClipperLib::Paths retval;
		co.Clear();
		co.AddPaths(output1, joinType, ClipperLib::etClosedPolygon);
		co.Execute(retval, (delta2));

		Polygons pp;
		pp.polygons = retval;
		return pp;
	}

	Polygons newoffset(int distance, ClipperLib::JoinType joinType = ClipperLib::jtMiter, double miter_limit = 1.2) const
	{
		Polygons ret;
		ClipperLib::ClipperOffset clipper(miter_limit, 10.0);
		clipper.AddPaths(polygons, joinType, ClipperLib::etClosedPolygon);
		clipper.MiterLimit = miter_limit;
		clipper.Execute(ret.polygons, distance);
		return ret;
	}
    vector<Polygons> splitIntoParts(bool unionAll = false) const
    {
        vector<Polygons> ret;
        ClipperLib::Clipper clipper(clipper_init);
        ClipperLib::PolyTree resultPolyTree;
        clipper.AddPaths(polygons, ClipperLib::ptSubject, true);
        if (unionAll)
            clipper.Execute(ClipperLib::ctUnion, resultPolyTree, ClipperLib::pftNonZero, ClipperLib::pftNonZero);
        else
            clipper.Execute(ClipperLib::ctUnion, resultPolyTree);

        _processPolyTreeNode(&resultPolyTree, ret);
        return ret;
    }
private:
    void _processPolyTreeNode(ClipperLib::PolyNode* node, vector<Polygons>& ret) const
    {
        for(int n=0; n<node->ChildCount(); n++)
        {
            ClipperLib::PolyNode* child = node->Childs[n];
            Polygons polygons;
            polygons.add(child->Contour);
            for(int i=0; i<child->ChildCount(); i++)
            {
                polygons.add(child->Childs[i]->Contour);
                _processPolyTreeNode(child->Childs[i], ret);
            }
            ret.emplace_back(polygons);
        }
    }
public:

	void removeSmallAreas(double minAreaSize)
	{
		Polygons& thiss = *this;
		for (unsigned int i = 0; i<size(); i++)
		{
			double area = INT2MM(INT2MM(fabs(thiss[i].area())));
			if (area < minAreaSize) // Only create an up/down skin if the area is large enough. So you do not create tiny blobs of "trying to fill"
			{
				remove(i);
				i -= 1;
			}
		}
	}
    Polygons processEvenOdd() const
    {
        Polygons ret;
        ClipperLib::Clipper clipper(clipper_init);
        clipper.AddPaths(polygons, ClipperLib::ptSubject, true);
        clipper.Execute(ClipperLib::ctUnion, ret.polygons);
        return ret;
    }

    int64_t polygonLength() const
    {
        int64_t length = 0;
        for(unsigned int i=0; i<polygons.size(); i++)
        {
            Point p0 = polygons[i][polygons[i].size()-1];
            for(unsigned int n=0; n<polygons[i].size(); n++)
            {
                Point p1 = polygons[i][n];
                length += vSize(p0 - p1);
                p0 = p1;
            }
        }
        return length;
    }

	double area() const
	{
		double sumarea=0;
		for (unsigned int i = 0; i < polygons.size(); i++)
		{
			sumarea += ClipperLib::Area(polygons[i]);
		}
		return sumarea;
	}

    bool inside(Point p)
    {
        if (size() < 1)
            return false;
        if (!(*this)[0].inside(p))
            return false;
        for(unsigned int n=1; n<polygons.size(); n++)
        {
            if ((*this)[n].inside(p))
                return false;
        }
        return true;
    }

    void applyMatrix(const PointMatrix& matrix)
    {
        for(unsigned int i=0; i<polygons.size(); i++)
        {
            for(unsigned int j=0; j<polygons[i].size(); j++)
            {
                polygons[i][j] = matrix.apply(polygons[i][j]);
            }
        }
    }

	void applyMove(const Point& p)
	{
		for (unsigned int i = 0; i < polygons.size(); i++)
		{
			for (unsigned int j = 0; j < polygons[i].size(); j++)
			{
				polygons[i][j] = (polygons[i][j])-p;
			}
		}
	}

    /*!
     * removes points connected to similarly oriented lines
     * 
     * \param smallest_line_segment_squared maximal squared length of removed line segments
     * \param allowed_error_distance_squared The square of the distance of the middle point to the line segment of the consecutive and previous point for which the middle point is removed
     */
    void simplifyForOpen(int smallest_line_segment = 10, int allowed_error_distance = 5) 
    {
        int allowed_error_distance_squared = allowed_error_distance * allowed_error_distance;
        int smallest_line_segment_squared = smallest_line_segment * smallest_line_segment;
        Polygons& thiss = *this;
        for (unsigned int p = 0; p < size(); p++)
        {
            thiss[p].simplifyForOpen(smallest_line_segment_squared, allowed_error_distance_squared);
            if (thiss[p].size() < 2)
            {
                remove(p);
                p--;
            }
        }
    }
};

/* Axis aligned boundary box */
class AABB
{
public:
    Point min, max;
	Point centerp;
    AABB()
    : min(POINT_MIN, POINT_MIN), max(POINT_MIN, POINT_MIN)
    {
    }
    AABB(Polygons polys)
    : min(POINT_MIN, POINT_MIN), max(POINT_MIN, POINT_MIN)
    {
        calculate(polys);
    }

    void calculate(Polygons polys)
    {
        min = Point(POINT_MAX, POINT_MAX);
        max = Point(POINT_MIN, POINT_MIN);
        for(unsigned int i=0; i<polys.size(); i++)
        {
            for(unsigned int j=0; j<polys[i].size(); j++)
            {
                if (min.X > polys[i][j].X) min.X = polys[i][j].X;
                if (min.Y > polys[i][j].Y) min.Y = polys[i][j].Y;
                if (max.X < polys[i][j].X) max.X = polys[i][j].X;
                if (max.Y < polys[i][j].Y) max.Y = polys[i][j].Y;
            }
        }

		centerp = (max + min) / 2;
    }

    bool hit(const AABB& other) const
    {
        if (max.X < other.min.X) return false;
        if (min.X > other.max.X) return false;
        if (max.Y < other.min.Y) return false;
        if (min.Y > other.max.Y) return false;
        return true;
    }


};

}//namespace cura

#endif//UTILS_POLYGON_H
