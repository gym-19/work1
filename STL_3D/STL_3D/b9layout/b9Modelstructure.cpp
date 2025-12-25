#include "b9Modelstructure.h"                    // 引入本类声明
#include "b9modelloader.h"                       // STL/模型加载器：用于读取三角面
#include "b9modelinstance.h"                     // （本文件未直接用到）可能与实例化模型有关
#include "OS_Wrapper_Functions.h"                // 跨平台目录获取等 OS 封装函数
#include "b9layout/geometricfunctions.h"         // 几何工具：GLRotateVector 等
#include "b9layout/b9modelwriter.h"              // STL 写入器：B9ModelWriter
#include "b9layout/filedefine.h"                 // 文件/路径相关定义（可能含 Model_DIR 等）
#include <QtOpenGL>                              // OpenGL + Qt 封装
#include <qglobal.h>                             // Qt 全局宏/调试支持


//B9ModelStructure                                  // 分隔注释：类实现开始
//////////////////////////////////////////////////////////////////////////

//Instantiate static members    // 定义并初始化静态成员（全局附件库）
std::vector<B9AttachmentData>
    B9ModelStructure::AttachmentDataList = std::vector<B9AttachmentData>();// 初始为空 vector


//Public	`11111              // 分隔注释：公有部分
////////////////////////////////////////////////////////
B9ModelStructure::B9ModelStructure()
{
    type=-1;                                      // 默认类型 -1（RenderGL switch 会走 default）
        AttachShape = NULL;                           // 默认未绑定任何附件几何
        //these are "very loose defaults"              // 作者说明：这些默认值比较“宽松”
        Radius = 0.5;                                 // 默认半径 0.5
        posPoint = QVector3D(0,0,0);                  // 默认位置在原点
        length = 1.0;                                 // 默认长度 1.0
        Angle=0;                                      // 默认角度 0
        Theta=0;                                      // 默认旋转角 0
        RotateAxis = QVector3D(0,0,1);                // 默认绕 Z 轴旋转

        SetAttachShape("Type0");                      // 默认选择名为 Type0 的附件几何
        ForceUpdate();                                // 触发更新（当前空实现）
}

B9ModelStructure::~B9ModelStructure()
{

}

//Public Static Functions           // 分隔：静态函数区
////////////////////////////////////////////////////////////////////

//Imports               // 导入附件 STL 到静态库
void B9ModelStructure::ImportAttachmentDataFromStls()/*从模型文件读取到显示链表*/
{
    int i;                                        // 循环索引
    bool s;                                       // 加载器成功标志（由 B9ModelLoader 返回）
    bool triangleError;                           // 单个三角面读取错误标志
    STLTri* pLoadedTri = NULL;                    // 指向加载出来的 STL 三角面（原始数据结构）
    Triangle3D newtri;                            // 转换后的三角面（项目内部 Triangle3D）
    QDir appdir(CROSS_OS_GetDirectoryFromLocationTag("Model_DIR")); // 获取模型目录并用 QDir 包装
    QStringList filters;                          // 文件过滤器列表
    B9AttachmentData importedData;                // 暂存：某一个 STL 文件导入得到的附件数据

    qDebug() << "B9ModelStructure: Importing Stl Attachments...";

    //Import All Stl in the application directory begining with "SUPPORT"
    // 注释：导入目录里某类文件（实际是 Model_*）
    filters << "Model_*";                               // 只匹配文件名以 Model_ 开头的文件
    appdir.setNameFilters(filters);                     // 设置 QDir 的过滤规则
    QFileInfoList stlFiles = appdir.entryInfoList();    // 列出匹配到的文件列表
    for(i = 0; i < stlFiles.size(); i++)                // 逐个文件导入
    {
        B9ModelLoader stlLoader(stlFiles[i].filePath(),s);// 创建加载器，并通过 s 返回是否打开成功
        if(s)
        {
            while(stlLoader.LoadNextTri(pLoadedTri,triangleError))// 逐个读取 STL 三角面
            {
                if(triangleError)// 如果读取/解析当前三角面出错
                {
                    qDebug() << "B9ModelStructure: ErrorLoading triangle";
                    return;
                }
                newtri.normal.setX(pLoadedTri->nx);// 拷贝法向量 x
                newtri.normal.setY(pLoadedTri->ny);// 拷贝法向量 y
                newtri.normal.setZ(pLoadedTri->nz);// 拷贝法向量 z

                newtri.vertex[0].setX(pLoadedTri->x0);// 顶点0 xyz
                newtri.vertex[0].setY(pLoadedTri->y0);
                newtri.vertex[0].setZ(pLoadedTri->z0);

                newtri.vertex[1].setX(pLoadedTri->x1);// 顶点1 xyz
                newtri.vertex[1].setY(pLoadedTri->y1);
                newtri.vertex[1].setZ(pLoadedTri->z1);

                newtri.vertex[2].setX(pLoadedTri->x2);// 顶点2 xyz
                newtri.vertex[2].setY(pLoadedTri->y2);
                newtri.vertex[2].setZ(pLoadedTri->z2);

                delete pLoadedTri;// 释放 loader 分配的 STLTri（避免内存泄漏）
                newtri.UpdateBounds();// 更新三角形包围盒/边界（用于加速/可见性等）

                importedData.GetTriangles()->emplace_back(newtri);// 把三角面追加进附件数据的三角面列表
            }

            //save the data into the Static List    // 一个文件读完：保存进静态全局库
            QString newname = stlFiles[i].baseName();// 取文件名（不含扩展名）
            importedData.SetName(newname.remove("Model_"));// 去掉 "Model_" 前缀作为附件名
            importedData.CenterGeometry();//center the triangles around 0,0,0// 将几何中心化到原点
            B9ModelStructure::AttachmentDataList.emplace_back(importedData);// 存入静态 vector（拷贝一份）
            //clear out importedData    // 清空临时对象（避免下次复用残留）
            importedData = B9AttachmentData();// 重新构造一个空的附件数据
        }
        else
        {
            qDebug() << "B9ModelStructure: Error Loading: " << stlFiles[i].fileName();// 打印文件加载错误
        }
    }
}

//Public Member Functions
////////////////////////////////////////////////////////////////////
void B9ModelStructure::SetAttachShape(QString shapeName)    // 通过名字绑定 AttachShape
{
    unsigned int i;// 循环索引
    this->AttachShape = NULL;// 先置空（找不到就保持 NULL）
    for(i = 0; i < B9ModelStructure::AttachmentDataList.size(); i++)// 遍历静态附件库
    {
        if(shapeName == B9ModelStructure::AttachmentDataList[i].GetName())
        {
            this->AttachShape = &B9ModelStructure::AttachmentDataList[i];// 绑定指针（指向静态库元素）
            if(!AttachShape->HasDisplayList())  // 如果还没有 OpenGL display list
                AttachShape->FormDisplayList(); // 生成 display list（加速渲染）
            return;                             // 找到后直接返回
        }
    }
}

void B9ModelStructure::SetposPoint(QVector3D cord) // 设置位置
{
    posPoint = cord;                              // 更新位置
    ForceUpdate();                                // 通知更新（目前空）
}
void B9ModelStructure::SetType(int t)             // 设置类型
{
    type=t;                                       // 写入 type
    ForceUpdate();                                // 通知更新（目前空）
}
void B9ModelStructure::SetRadius(double rad)      // 设置半径
{
    Radius = rad;                                 // 写入 Radius
    ForceUpdate();                                // 通知更新（目前空）
}
void B9ModelStructure::SetLength(double l)        // 设置长度
{
    this->length = l;                             // 写入 length
    ForceUpdate();                                // 通知更新（目前空）
}

void B9ModelStructure::SetAngle(double rad)       // 设置角度 Angle
{
    Angle = rad;                                  // 写入 Angle
    ForceUpdate();                                // 通知更新（目前空）
}
void B9ModelStructure::SetRotate(double the,QVector3D axis) // 设置旋转（角度+轴）
{
    Theta = the;                                  // 写入旋转角
    RotateAxis = axis;                            // 写入旋转轴
    ForceUpdate();                                // 通知更新（目前空）
}

//rendering        OpenGL 渲染
void B9ModelStructure::RenderGL()
{
    glPushMatrix();                               // 保存当前矩阵（进入本对象局部空间）
        glTranslatef(posPoint.x()                 // 平移到 posPoint.x
                    ,posPoint.y()                 // 平移到 posPoint.y
                    ,posPoint.z());               // 平移到 posPoint.z
        glRotatef(Theta,RotateAxis.x(),RotateAxis.y(),RotateAxis.z()); // 绕 RotateAxis 旋转 Theta（单位：度）
        switch (type)                             // 根据类型决定缩放/额外旋转
        {
        case 0://  Б                             // 类型0：按 maxsize、Radius 缩放（x 方向拉长）
            glScalef(maxsize,Radius,Radius);      // 缩放：X=maxsize, Y/Z=Radius
            break;                                // 结束 case0
        case 1://  Б                             // 类型1：与类型0相同（可能预留不同几何）
            glScalef(maxsize,Radius,Radius);      // 同上
            break;                                // 结束 case1
        case 2://                                // 类型2：等比例缩放为球/块？
            glScalef(Radius,Radius,Radius);       // XYZ 都用 Radius
            break;                                // 结束 case2
        case 3://                                // 类型3：与类型2相同（同样可能预留）
            glScalef(Radius,Radius,Radius);       // 同上
            break;                                // 结束 case3
        case 4://                                // 类型4：先按 Angle 绕 Y 转，再进行非等比缩放
            glRotatef(Angle,0,1,0);               // 绕 Y 轴旋转 Angle（单位：度）
            glScalef(maxsize/cos(Angle*M_PI/180.0f), // X：按 cos 修正（避免旋转后投影变短）
                     maxsize/cos(Angle*M_PI/180.0f), // Y：同样按 cos 修正
                     length);                      // Z：用 length
            break;                                 // 结束 case4
        case 5://Б׶                              // 类型5：与 Angle 有关（锥/斜撑的感觉）
            if(Angle!=0)                           // 如果 Angle 非 0
                glScalef(Radius/tan(Angle*M_PI/180.0f),Radius,Radius); // X按 tan 修正，Y/Z=Radius
            else                                   // Angle 为 0：退化处理
            {
                SetAttachShape("Type0");          // 强制使用 Type0 形状（避免不合理参数）
                glScalef(maxsize,Radius,Radius);  // 用 type0 的缩放逻辑
            }
            break;                                 // 结束 case5
        default:                                   // 其它类型：不做额外缩放
            break;                                 // 结束 default
        };                                         // switch 结束

        if(AttachShape!=NULL)                      // 如果成功绑定了形状数据
            AttachShape->Render();                 // 让附件数据自己渲染（通常是 display list）
        else                                       // 如果没绑定成功
        {
            qDebug()<<"AttachShape==NULL"<<type;   // 输出错误：AttachShape 为空以及当前 type
        }
    glPopMatrix();                                 // 恢复矩阵（退出本对象局部空间）
}

void B9ModelStructure::DebugRender()               // 调试渲染：画线
{
    glPushMatrix();                                // 保存矩阵
    glDisable(GL_LIGHTING);                        // 关闭光照，避免颜色受光照影响
    //For Now just daw open gl lines               // 注释：目前只画 OpenGL 线
    glBegin(GL_LINES);                             // 开始画线段

            glColor3f(1.0f,1.0f,0.0f);             // 设置颜色：黄色
            glVertex3f(posPoint.x(),               // 线段起点 x
                       posPoint.y(),               // 线段起点 y
                       posPoint.z());              // 线段起点 z
            glVertex3f(posPoint.x(),               // 线段终点 x（注意：与起点相同，线段长度为0）
                       posPoint.y(),               // 线段终点 y
                       posPoint.z());              // 线段终点 z
    glEnd();                                       // 结束画线

    glEnable(GL_LIGHTING);                         // 重新打开光照
    glPopMatrix();                                 // 恢复矩阵
}

//Baking                                           // 分隔：烘焙（把渲染变换固化到三角面）
 //using all rotations scales positions etc, generates the list of triangles that // 注释：使用所有旋转/缩放/平移生成三角面列表
 //is represented by the rendered shapes.          // 注释：该列表对应最终渲染出来的几何
 //similar to instance baking.                     // 注释：类似模型实例的 bake
 //remember that this function needed to always reflect what render() does but inverted. // 注释：必须与 RenderGL 的变换逻辑保持一致
 //returns number of triangles added               // 注释：返回新增三角面数量
unsigned int B9ModelStructure::BakeToInstanceGeometry()
{
    triList.clear();                               // 清空上一次 bake 的结果（但注意：未 delete 指针 -> 可能泄漏）
    unsigned int t;                                // 三角面索引
    unsigned short int v;                          // 顶点索引（0..2）
    unsigned int trisAdded = 0;                    // 统计新增三角面数量
    Triangle3D* pNewTri;                           // 新分配的三角面指针
    QVector3D Scale;                               // 本次 bake 的缩放向量
    QVector3D Pos;                                 // 本次 bake 的平移向量

    //bake                                         // 注释：开始 bake
    qDebug()<<"type"<<type;                        // 打印当前 type
    switch (type)                                 // 与 RenderGL 类似：先算出 Scale
    {
    case 0://  Б                                  // type0：x 方向拉到 maxsize
        Scale=QVector3D(maxsize,Radius,Radius);    // Scale=(maxsize, Radius, Radius)
        break;                                     // 结束 case0
    case 1://  Б                                  // type1：同 type0
        Scale=QVector3D(maxsize,Radius,Radius);    // 同上
        break;                                     // 结束 case1
    case 2://                                     // type2：等比缩放
        Scale=QVector3D(Radius,Radius,Radius);     // Scale=(Radius,Radius,Radius)
        break;                                     // 结束 case2
    case 3://                                     // type3：同 type2
        Scale=QVector3D(Radius,Radius,Radius);     // 同上
        break;                                     // 结束 case3
    case 4://                                     // type4：注意 RenderGL 有 cos 修正，这里没有（潜在不一致）
        Scale=QVector3D(maxsize,maxsize,length);   // Scale=(maxsize,maxsize,length)
        break;                                     // 结束 case4
    case 5://Б׶                                   // type5：Angle 决定 x 缩放
        if(Angle!=0)                               // Angle 非0
            Scale=QVector3D(Radius/tan(Angle*M_PI/180.0f),Radius,Radius); // Scale 的 x 用 tan 修正
        else                                       // Angle 为0
        {
            Scale=QVector3D(maxsize,Radius,Radius);// 退化为 type0 的缩放
        }
        break;                                     // 结束 case5
    }
    Pos = posPoint;                                // 平移向量就是 posPoint
    qDebug()<<"Scale"<<Scale;                      // 打印 Scale
    qDebug()<<"Pos"<<Pos;                          // 打印 Pos

    if(AttachShape != NULL)                        // 只有绑定了形状才 bake
    for(t = 0; t < AttachShape->GetTriangles()->size(); t++) // 遍历附件形状的每个三角面
    {
        pNewTri = new Triangle3D(AttachShape->GetTriangles()->at(t)); // 拷贝构造一个新三角面（堆分配）
        for(v=0;v<3;v++)                           // 对三角形的三个顶点做变换
        {
            //scale triangle vertices 1st          // 第一步：缩放
            pNewTri->vertex[v] *= Scale;           // 顶点坐标按 Scale 分量相乘

            //dont deal with y - not needed in rendering or baking // 注释：作者说不处理 y（但实际仍会整体旋转/平移）
            if(Theta!=0)                           // 如果有 Theta 旋转
                GLRotateVector(pNewTri->vertex[v], Theta, QVector3D(0,0,1));//z // 注意：这里固定绕 Z 轴，而不是 RotateAxis
            if(Angle!=0 && type==4)                // type4 才额外做 Angle 旋转
                GLRotateVector(pNewTri->vertex[v],Angle,QVector3D(0,1,0)); // 绕 Y 轴转 Angle
            //Translate 3rd into global space      // 第三步：平移到全局
            if(Pos!=QVector3D(0,0,0))              // 非原点才加（小优化）
                pNewTri->vertex[v] += Pos;         // 顶点加上平移向量
        }

        //Update the triangle bounds and normal    // 更新几何派生量
        pNewTri->UpdateBounds();                   // 更新包围盒
        pNewTri->UpdateNormalFromGeom();           // 根据几何重新计算法线（更可靠）

        //Add To List                              // 加入 bake 结果列表
        triList.append(pNewTri);                   // 保存指针到 triList（ExportToSTL 用）
        trisAdded++;                               // 计数 +1
    }
    return trisAdded;                              // 返回 bake 出来的三角面数
}

bool B9ModelStructure::ExportToSTL(QString filename) // 导出到 STL
{
    unsigned int i;                                // 未使用变量 i（可删除，避免告警）
    unsigned long int t;                           // 循环索引（写 STL）
    Triangle3D* pTri = NULL;                       // 当前要写出的三角面指针
    bool fileOpened;                               // 文件是否成功打开
    B9ModelWriter exporter(filename, fileOpened);  // 创建 writer，并通过 fileOpened 反馈状态

    if(!fileOpened)                                // 如果文件打开失败
        return false;                              // 导出失败

    BakeToInstanceGeometry();                      // 先 bake（把变换固化成真实三角形列表）

    unsigned int numtri = triList.size();          // 获取三角面数量
    for(t = 0; t < numtri; t++)                    // 逐个写出三角面
    {
        pTri = triList[t];                         // 取出 tri 指针
        exporter.WriteNextTri(pTri);               // 写入一个三角面到 STL
    }
    exporter.Finalize();                           // 写入 STL 尾部/刷新关闭等
    return true;                                   // 成功
}

//////////////////////////////////////////////////////////
void B9ModelStructure::ForceUpdate()               // 预留：强制更新（目前空）
{

}
