#ifndef B9AttachmentData_H
#define B9AttachmentData_H
//存放“支撑/附件”数据结构的类。
#include <vector>
#include <QVector3D>
#include <QVector2D>
#include <QString>
#include "triangle3d.h"

class B9AttachmentData                      // 定义：附件/支撑几何数据类
{
private:                                   // 私有成员
    QString name;                           // 附件名字（例如 "Simple Cone"）
    unsigned int dispListIndx;              // OpenGL Display List 的编号（0 表示没有）
public:                                    // 公有成员（注意：这里 triList 直接 public）
    std::vector<Triangle3D> triList;        // 三角面列表：每个 Triangle3D 存一个三角形
public:                                    // 公有函数
    B9AttachmentData();                     // 构造：初始化 name/dispListIndx/triList
    ~B9AttachmentData();                    // 析构：删除 display list（如果存在）

    void CenterGeometry();                  // 计算并（理论上）居中几何（当前只计算边界）
    void FormDisplayList(bool clean=false); // 生成 display list；clean=true 时删除并直接返回
    bool HasDisplayList()                   // 是否已经有 display list
    {
        if(dispListIndx)                    // dispListIndx 非 0 即存在
            return true;                    // 返回 true
        return false;                       // 否则 false
    }
    void Render();                          // 渲染：glCallList(dispListIndx)

    //Sets                                  // setters
    void SetName(QString newName){name = newName;} // 设置附件名字

    //Gets                                  // getters
    std::vector<Triangle3D>* GetTriangles(){return &triList;} // 获取三角面列表指针
    QString GetName(){return name;}         // 获取名字

};
#endif //B9AttachmentData_H
