#ifndef B9ModelStructure_H
#define B9ModelStructure_H
//模型内部拓扑（顶点、三角面片、法向等）。
#include <vector>
#include <QVector3D>
#include <QVector2D>
#include <QList>
#include "triangle3d.h"
#include "b9AttachmentData.h"

// 常量：角度比值
#define SUPPORT_MID_PRINTABLE_ANGLE_RATIO   0.4//(vertical_difference/mid_length) = 0.4
// 静态颜色 ID
static unsigned char sColorID[3] = {0,0,0};
// 常量：最大尺寸缩放基准
#define maxsize 200.0f

// 定义类：支撑/附件结构
class B9ModelStructure
{
public: //enums and static vars
    // 全局附件库：读入 STL 后缓存
    static std::vector<B9AttachmentData> AttachmentDataList; /*关联的模型链表*/
    // 扫描目录并导入 Model_* STL
    static void ImportAttachmentDataFromStls();/*从模型文件读取到显示链表*/
    static void FreeAttachmentData(){}// 释放附件库（目前空实现）

public:
    B9ModelStructure();
    ~B9ModelStructure();

    //设置关联的形状
    void SetAttachShape(QString shapeName);// 通过名字在 AttachmentDataList 里找并绑定 AttachShape

    //设置支撑点和方向
    void SetposPoint(QVector3D cord);// 设置支撑顶点/中心点位置 posPoint

    //设置参数
    void SetRotate(double the,QVector3D axis = QVector3D(0,0,1));// 设置旋转角 Theta 与轴 RotateAxis（默认 Z）
    void SetType(int t);// 设置类型：决定 RenderGL/Bake 的缩放/旋转分支
    void SetRadius(double rad);// 设置半径（影响缩放）
    void SetAngle(double rad);// 设置角度 Angle（部分 type 会用到）
    void SetLength(double l);// 设置长度 length（部分 type 会用到）
    void ForceUpdate();//updates all values from source values..
    // 强制更新（目前空实现，预留接口）

    //rendering    渲染相关
    void RenderGL();// 用 OpenGL 矩阵变换 + AttachShape->Render() 画出来
    void DebugRender();// 调试渲染：画线/点（当前实际上画了“零长度线”）


    //Baking    烘焙：把实例变换“固化”为真实三角面
    unsigned int BakeToInstanceGeometry();// 把 AttachShape 三角面变换后放进 triList，并返回新增数量
    bool ExportToSTL(QString filename); // 导出：bake 后写 STL 文件


    //all vectors and values are defined to be in millimeters.单位说明：毫米
    //they are also defined as being local to the Model Data!.坐标系：局部坐标
    //Saved and Source Vars下面这些可能会被保存/序列化
    QVector3D posPoint;//ie the "top" of the support    // 支撑位置
    double Radius;// 半径参数
    double length;//overall length of support // 总长度
    double Angle;// 角度参数
private:
    B9AttachmentData* AttachShape; // 当前绑定的附件几何（指向静态 AttachmentDataList 内元素）
    int type=-1;// 类型编号（默认 -1，RenderGL/Bake switch 用）

    double Theta;// 旋转角（RenderGL 会 glRotatef，Bake 会 GLRotateVector）
    QVector3D RotateAxis; // 旋转轴（默认 Z）

    QList<Triangle3D*> triList;// bake 后的三角面指针列表（用于导出 STL）
};
#endif // B9ModelStructure_H
