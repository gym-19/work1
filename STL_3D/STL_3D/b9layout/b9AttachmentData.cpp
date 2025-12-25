
#include "b9AttachmentData.h"
#include "OS_Wrapper_Functions.h"
#include "geometricfunctions.h"
#include <QtOpenGL>


//B9AttachmentData
////////////////////////////////////////////////////////////////////////
//Public
/////////////////////////////
B9AttachmentData::B9AttachmentData()
{
    name = "Default";   // 默认名字
    dispListIndx = 0;   // 0 表示当前还没有 display list
    triList.clear();    // 清空三角面列表（vector 默认也是空，这里显式清）
}
B9AttachmentData::~B9AttachmentData()
{
    if(dispListIndx != 0)// 如果 display list 已经创建过
    {
        glDeleteLists(dispListIndx,1);// 删除 1 个 display list（从 dispListIndx 开始）
        dispListIndx=0;// 清零，避免悬挂编号
    }
}

void B9AttachmentData::CenterGeometry()// （意图）把模型几何居中到 (0,0,0)
{
    unsigned int t,v;                      // t：三角面索引；v：顶点索引（虽然 v 现在没用到）
    Triangle3D* cTri = NULL;               // 当前三角形指针
    QVector3D MinBound(999999,999999,999999);   // 初始化一个非常大的最小边界（用于取 min）
    QVector3D MaxBound(-999999,-9999999,-999999); // 初始化一个非常小的最大边界（用于取 max）
    QVector3D Center;      // 目标中心（后续用于平移所有点）

    for(t = 0; t < triList.size(); t++)    // 遍历所有三角面
        {
            cTri = &triList[t];                // 取当前三角面地址

            if(cTri->maxBound.x() > MaxBound.x()) // 更新整体 MaxBound.x
                MaxBound.setX(cTri->maxBound.x());
            if(cTri->maxBound.y() > MaxBound.y()) // 更新整体 MaxBound.y
                MaxBound.setY(cTri->maxBound.y());
            if(cTri->maxBound.z() > MaxBound.z()) // 更新整体 MaxBound.z
                MaxBound.setZ(cTri->maxBound.z());

            if(cTri->minBound.x() < MinBound.x()) // 更新整体 MinBound.x
                MinBound.setX(cTri->minBound.x());
            if(cTri->minBound.y() < MinBound.y()) // 更新整体 MinBound.y
                MinBound.setY(cTri->minBound.y());
            if(cTri->minBound.z() < MinBound.z()) // 更新整体 MinBound.z
                MinBound.setZ(cTri->minBound.z());
        }

//    Center = (MaxBound + MinBound)*0.5;   //中心点 = (max+min)/2

//    //now we need to move all the triangles...// 把所有三角形平移，使其围绕原点居中
//    for(t = 0; t < triList.size(); t++)   // 遍历每个三角形
//    {
//        for(v=0;v<3;v++)              // 遍历三角形的三个顶点
//        {
//            triList[t].vertex[v] -= Center;   // 顶点整体减去 Center，相当于平移到原点
//        }
//        triList[t].UpdateBounds(); // since we are moving every triangle, we need to update their bounds too.// 更新三角形包围盒（因为顶点移动了）
//    }
}

void B9AttachmentData::FormDisplayList(bool clean)// 生成（或清理）OpenGL display list
{
    unsigned int t;             // 三角面索引
    if(dispListIndx != 0)    // 如果之前已经有 display list
    {
        glDeleteLists(dispListIndx,1);// 先删掉旧的
        qDebug()<<"FormDisplayList glDeleteLists"<<dispListIndx<<clean;// 打印调试信息
        dispListIndx=0; // 清零
    }

    if(clean)           // 如果调用者只是想清理（clean=true）
        return;
    dispListIndx = glGenLists(1);// 申请 1 个新的 display list id
    if(dispListIndx == 0)// 申请失败（0 表示失败）
    {
        qDebug() << "B9AttachmentData: Error Creating display list";
        return;
    }

    glNewList(dispListIndx,GL_COMPILE);// 开始录制 display list（编译模式）
    glBegin(GL_TRIANGLES);              // 以三角形方式提交顶点（每三个顶点=一个三角形）

    for(t = 0; t < triList.size(); t++)//for each triangle  // 遍历 triList 的每个三角形
    {
        glNormal3f( triList[t].normal.x(),triList[t].normal.y(),triList[t].normal.z());//normals// 设置当前三角形的法向量（用于光照）

        glVertex3f( triList[t].vertex[0].x(), triList[t].vertex[0].y(), triList[t].vertex[0].z()); // 顶点0
        glVertex3f( triList[t].vertex[1].x(), triList[t].vertex[1].y(), triList[t].vertex[1].z()); // 顶点1
        glVertex3f( triList[t].vertex[2].x(), triList[t].vertex[2].y(), triList[t].vertex[2].z()); // 顶点2
    }
    glEnd();            // 结束三角形提交
    glEndList();        // 结束 display list 录制
}

void B9AttachmentData::Render() // 渲染：调用 display list
{
    if(dispListIndx != 0)                   // 如果存在 display list
           glCallList(dispListIndx);           // 执行 display list（等价于重新跑一遍 glBegin/glVertex...）
}

