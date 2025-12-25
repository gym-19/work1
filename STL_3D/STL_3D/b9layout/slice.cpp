// 包含切片功能相关的头文件
#include "slice.h"
// 包含数学运算相关头文件（用于计算平面交点等）
#include "math.h"
// 包含Qt调试输出相关头文件（可用于打印调试信息）
#include <QtDebug>
// 包含几何函数相关头文件（提供三角形相交等几何计算）
#include "geometricfunctions.h"
// 包含Qt OpenGL相关头文件（用于OpenGL渲染指令）
#include <QtOpenGL>

// Slice类构造函数：初始化切片的Z轴和X轴位置（单位：毫米）
// 参数alt：切片在Z/X轴上的位置值
Slice::Slice(double alt)
{
    // 初始化切片在Z轴方向的实际位置（毫米）
    realZmm = alt;
    // 初始化切片在X轴方向的实际位置（毫米）
    realXmm = alt;
}

// Slice类析构函数：释放动态分配的Segment内存，防止内存泄漏
Slice::~Slice()
{
    // 定义无符号整型变量s，用于遍历segmentList
    unsigned int s;
    // 遍历所有存储的Segment指针
	for(s=0;s<segmentList.size();s++)
	{
        // 释放单个Segment对象的堆内存
		delete segmentList[s];
	}
    // 清空存储Segment指针的容器（释放后清空容器，避免野指针）
	segmentList.clear();
}

// 向当前切片添加一个Segment对象（线段）
// 参数pSeg：指向待添加的Segment对象的指针
void Slice::AddSegment(Segment* pSeg)
{
    // 将Segment指针添加到segmentList容器末尾（emplace_back比push_back更高效）
	segmentList.emplace_back(pSeg);
}

// 生成Z轴方向的切片线段：计算模型在指定Z平面上的相交线段
// 参数inputInstance：指向B9ModelInstance对象的指针，包含模型的三角形数据
// 返回值：生成的Segment线段数量
int Slice::GenerateZSegments(B9ModelInstance* inputInstance)
{
    // ===== SAFETY CHECKS (avoid c0000005) =====
    if (!inputInstance) return 0;

    // 清理旧 segment（避免越积越多，顺便防止使用旧指针）
    for (auto* s : segmentList) delete s;
    segmentList.clear();




    // 无符号整型变量t，用于遍历三角形列表
    unsigned int t;
    // 整型变量v1/v2，用于遍历三角形的3个顶点
	int v1;
	int v2;
    // 计数变量：记录找到的平面交点数量（0或1，对应线段的两个端点）
	int cmpcount = 0;

    // 指向QVector3D的指针，临时存储当前遍历的顶点（快速访问顶点数据）
	QVector3D* thisvert = NULL;
    // 指向QVector3D的指针，临时存储对比的顶点
	QVector3D* thatvert = NULL;

    // 指向存储Triangle3D指针的vector容器的指针：存储指定Z轴附近的三角形
    std::vector<Triangle3D*>* rangedTriangles;

    // 浮点型变量：存储两个顶点在X/Y/Z轴上的位移差
	double xdisp;
	double ydisp;
	double zdisp;
    // 浮点型变量：平面交点在两个顶点连线上的比例（0~1）
	double planefraction;

    // 整型变量：记录与切片平面相交的三角形数量
	int intersections = 0;

	// 三角形分割逻辑开始：
    // 获取指定Z轴位置附近的三角形容器（优化性能，避免遍历所有三角形）
    rangedTriangles = inputInstance->GetTrianglesAroundZ(realZmm);
    if (!rangedTriangles)
    {
        qDebug() << "[Slice] ERROR: GetTrianglesAroundZ returned nullptr, z=" << realZmm;
        return 0;
    }

    // 遍历所有指定Z轴附近的三角形
    for(t = 0; t < rangedTriangles->size(); t++)
	{
        // 获取当前遍历的三角形指针（简化代码书写）
        Triangle3D* pTransTri = rangedTriangles->at(t);
        if (!pTransTri) continue;
        // 检测当前三角形是否与Z轴切片平面（XY平面）相交
        // 若不相交则跳过当前三角形，继续遍历下一个
		if(!pTransTri->IntersectsXYPlane(realZmm))
		{
            continue;
		}
			
        // 相交三角形计数+1
		intersections++;
        // 重置交点计数（每个三角形重新计算交点）
		cmpcount = 0;
		
        // 为当前相交三角形创建一个新的Segment对象（存储相交线段）
		Segment* seg1 = new Segment;
        // 存储相交线段的两个端点（2D坐标，Z轴固定为切片位置）
		QVector2D points[2];
        
        // 遍历三角形的3个顶点（寻找在切片平面上方的顶点）
		for(v1=0;v1<3;v1++)
		{
            // 获取当前顶点的指针
			thisvert = &pTransTri->vertex[v1];
            // 仅处理切片平面上方的顶点（约定：z > realZmm 为上方，等于则跳过）
            if(thisvert->z() <= realZmm)
			{
				continue;
			}
            
            // 遍历三角形的另一个顶点（与当前顶点对比，寻找跨平面的边）
			for(v2=0; v2<3; v2++)
			{
                // 跳过与当前顶点相同的顶点（避免自己和自己对比）
				if(v2 == v1)
				{continue;}

                // 获取对比顶点的指针
				thatvert = &pTransTri->vertex[v2];

                // 检测两个顶点是否在切片平面同侧（都在上方则无交点，跳过）
                if((thatvert->z() > realZmm))
				{
					continue;
				}
					
                // 找到跨平面的边，交点计数+1
				cmpcount++;
				
                // 计算两个顶点在X/Y/Z轴上的位移差（thatvert - thisvert）
				xdisp = thatvert->x() - thisvert->x();
				ydisp = thatvert->y() - thisvert->y();
				zdisp = thatvert->z() - thisvert->z();

                // 计算切片平面在两个顶点Z轴连线上的比例
                // 公式含义：(当前顶点Z - 切片Z) / 两个顶点Z轴距离的绝对值 → 交点在连线上的位置比例（0~1）
                planefraction = (thisvert->z() - realZmm)/fabs(zdisp);

                // 计算交点的X坐标：当前顶点X + X轴位移 * 比例
				points[cmpcount-1].setX(thisvert->x() + xdisp*planefraction);
                // 计算交点的Y坐标：当前顶点Y + Y轴位移 * 比例
				points[cmpcount-1].setY(thisvert->y() + ydisp*planefraction);
			}
		}
	
        // 初始化Segment对象的属性（赋值法向量和端点）
        // 设置线段的法向量（取三角形法向量的X/Y分量，Z轴切片平面法向量为Z轴）
		seg1->normal.setX(pTransTri->normal.x());
		seg1->normal.setY(pTransTri->normal.y());

        // 设置线段第一个端点的X/Y坐标
		seg1->p1.setX(points[0].x());
		seg1->p1.setY(points[0].y());

        // 设置线段第二个端点的X/Y坐标
		seg1->p2.setX(points[1].x());
		seg1->p2.setY(points[1].y());

        // 归一化法向量（确保法向量长度为1，符合向量运算规范）
		seg1->normal.normalize();

        // 修正线段端点的顺序（确保端点顺序与法向量约定一致，保证渲染/计算方向正确）
		seg1->CorrectPointOrder();
			
        // 将当前生成的Segment添加到切片的线段列表中
		AddSegment(seg1);
	}
    
    // 返回当前切片中存储的Segment总数
	return segmentList.size();
}

// 生成X轴方向的切片线段：计算模型在指定X平面上的相交线段
// 参数inputInstance：指向B9ModelInstance对象的指针，包含模型的三角形数据
// 返回值：生成的Segment线段数量
int Slice::GenerateXSegments(B9ModelInstance* inputInstance)
{
    // 无符号整型变量t，用于遍历三角形列表
    unsigned int t;
    // 整型变量v1/v2，用于遍历三角形的3个顶点
    int v1;
    int v2;
    // 计数变量：记录找到的平面交点数量（0或1，对应线段的两个端点）
    int cmpcount = 0;

    // 指向QVector3D的指针，临时存储当前遍历的顶点（快速访问顶点数据）
    QVector3D* thisvert = NULL;
    // 指向QVector3D的指针，临时存储对比的顶点
    QVector3D* thatvert = NULL;

    // 指向存储Triangle3D指针的vector容器的指针：存储指定X轴附近的三角形
    std::vector<Triangle3D*>* rangedTriangles;

    // 浮点型变量：存储两个顶点在X/Y/Z轴上的位移差
    double xdisp;
    double ydisp;
    double zdisp;
    // 浮点型变量：平面交点在两个顶点连线上的比例（0~1）
    double planefraction;

    // 整型变量：记录与切片平面相交的三角形数量
    int intersections = 0;

    // 三角形分割逻辑开始：
    // 获取指定X轴位置附近的三角形容器（优化性能，避免遍历所有三角形）
    rangedTriangles = inputInstance->GetTrianglesAroundX(realXmm);

    // 遍历所有指定X轴附近的三角形
    for(t = 0; t < rangedTriangles->size(); t++)
    {
        // 获取当前遍历的三角形指针（简化代码书写）
        Triangle3D* pTransTri = rangedTriangles->at(t);

        // 检测当前三角形是否与X轴切片平面（YZ平面）相交
        // 若不相交则跳过当前三角形，继续遍历下一个
        if(!pTransTri->IntersectsYZPlane(realXmm))
        {
            continue;
        }

        // 相交三角形计数+1
        intersections++;
        // 重置交点计数（每个三角形重新计算交点）
        cmpcount = 0;

        // 为当前相交三角形创建一个新的Segment对象（存储相交线段）
        Segment* seg1 = new Segment;
        // 存储相交线段的两个端点（2D坐标，X轴固定为切片位置）
        QVector2D points[2];
        
        // 遍历三角形的3个顶点（寻找在切片平面右侧的顶点）
        for(v1=0;v1<3;v1++)
        {
            // 获取当前顶点的指针
            thisvert = &pTransTri->vertex[v1];
            // 仅处理切片平面右侧的顶点（约定：x > realXmm 为右侧，等于则跳过）
            if(thisvert->x() <= realXmm)
            {
                continue;
            }
            
            // 遍历三角形的另一个顶点（与当前顶点对比，寻找跨平面的边）
            for(v2=0; v2<3; v2++)
            {
                // 跳过与当前顶点相同的顶点（避免自己和自己对比）
                if(v2 == v1)
                {continue;}

                // 获取对比顶点的指针
                thatvert = &pTransTri->vertex[v2];

                // 检测两个顶点是否在切片平面同侧（都在右侧则无交点，跳过）
                if((thatvert->x() > realXmm))
                {
                    continue;
                }

                // 找到跨平面的边，交点计数+1
                cmpcount++;
                
                // 计算两个顶点在X/Y/Z轴上的位移差（thatvert - thisvert）
                xdisp = thatvert->x() - thisvert->x();
                ydisp = thatvert->y() - thisvert->y();
                zdisp = thatvert->z() - thisvert->z();

                // 计算切片平面在两个顶点X轴连线上的比例
                // 公式含义：(当前顶点X - 切片X) / 两个顶点X轴距离的绝对值 → 交点在连线上的位置比例（0~1）
                planefraction = (thisvert->x() - realXmm)/fabs(xdisp);

                // 计算交点的Y坐标（对应渲染时的X轴）：当前顶点Y + Y轴位移 * 比例
                points[cmpcount-1].setX(thisvert->y() + ydisp*planefraction);
                // 计算交点的Z坐标（对应渲染时的Y轴）：当前顶点Z + Z轴位移 * 比例
                points[cmpcount-1].setY(thisvert->z() + zdisp*planefraction);
            }
        }

        // 初始化Segment对象的属性（赋值法向量和端点）
        // 设置线段的法向量（取三角形法向量的Y/Z分量，X轴切片平面法向量为X轴）
        seg1->normal.setX(pTransTri->normal.y());
        seg1->normal.setY(pTransTri->normal.z());

        // 设置线段第一个端点的X/Y坐标（对应渲染时的Y/Z轴）
        seg1->p1.setX(points[0].x());
        seg1->p1.setY(points[0].y());

        // 设置线段第二个端点的X/Y坐标（对应渲染时的Y/Z轴）
        seg1->p2.setX(points[1].x());
        seg1->p2.setY(points[1].y());

        // 归一化法向量（确保法向量长度为1，符合向量运算规范）
        seg1->normal.normalize();

        // 修正线段端点的顺序（确保端点顺序与法向量约定一致，保证渲染/计算方向正确）
        seg1->CorrectPointOrder();

        // 将当前生成的Segment添加到切片的线段列表中
        AddSegment(seg1);
    }
    
    // 返回当前切片中存储的Segment总数
    return segmentList.size();
}

// 渲染Z轴切片的轮廓线：使用OpenGL绘制所有Z轴切片线段
// 参数z：渲染时的Z轴固定值（切片平面的Z坐标）
void Slice::RenderOutlinesZ(double z)
{
    // 无符号整型变量s，用于遍历segmentList
    unsigned int s;
    // 遍历所有存储的Segment线段
    for(s = 0; s < segmentList.size();s++)
    {
        // 开始OpenGL绘制线段（GL_LINES：每两个顶点绘制一条线段）
        glBegin(GL_LINES);
            // 设置线段第一个顶点的3D坐标（X/Y取自Segment，Z为切片位置）
            glVertex3d( segmentList[s]->p1.x(), segmentList[s]->p1.y(),z);
            // 设置线段第二个顶点的3D坐标（X/Y取自Segment，Z为切片位置）
            glVertex3d( segmentList[s]->p2.x(), segmentList[s]->p2.y(),z);
        // 结束OpenGL绘制
        glEnd();
    }
}

// 渲染X轴切片的轮廓线：使用OpenGL绘制所有X轴切片线段
// 参数x：渲染时的X轴固定值（切片平面的X坐标）
void Slice::RenderOutlinesX(double x)
{
    // 无符号整型变量s，用于遍历segmentList
    unsigned int s;
    // 遍历所有存储的Segment线段
    for(s = 0; s < segmentList.size();s++)
    {
        // 开始OpenGL绘制线段（GL_LINES：每两个顶点绘制一条线段）
        glBegin(GL_LINES);
            // 设置线段第一个顶点的3D坐标（X为切片位置，Y/Z取自Segment）
            glVertex3d(x ,segmentList[s]->p1.x(), segmentList[s]->p1.y());
            // 设置线段第二个顶点的3D坐标（X为切片位置，Y/Z取自Segment）
            glVertex3d(x ,segmentList[s]->p2.x(), segmentList[s]->p2.y());
        // 结束OpenGL绘制
        glEnd();
    }
}
