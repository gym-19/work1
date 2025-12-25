// 包含布局项目数据相关头文件（定义B9LayoutProjectData类）
#include "b9layoutprojectdata.h"
// 包含模型数据相关头文件（存储3D模型基础信息）
#include "modeldata.h"
// 包含模型实例相关头文件（管理模型的位置、旋转、缩放等实例属性）
#include "b9modelinstance.h"
// 包含操作系统封装函数头文件（如光标控制、文件操作等）
#include "OS_Wrapper_Functions.h"
// 包含Qt调试输出头文件（用于打印调试信息）
#include <QDebug>
// 包含Qt文件操作头文件（用于读写布局文件）
#include <QFile>
// 包含Qt文件对话框头文件（用于手动选择丢失的模型文件）
#include <QFileDialog>
// 包含Qt消息框头文件（用于弹出提示/警告对话框）
#include <QMessageBox>
// 包含文件定义头文件（如布局文件版本号、配置文件后缀等常量）
#include "filedefine.h"

//////////////////////////////////
// 公共成员函数区
//////////////////////////////////

// 构造函数/析构函数
// B9LayoutProjectData类构造函数：继承QObject，初始化时创建新的空项目
B9LayoutProjectData::B9LayoutProjectData() : QObject()
{
    // 调用New函数初始化项目为默认空状态
    New();
}

// B9LayoutProjectData类析构函数：暂无自定义释放逻辑（父类QObject析构会处理信号槽等）
B9LayoutProjectData::~B9LayoutProjectData()
{

}

// 文件访问相关函数：
// 新建项目：清空内部项目数据，恢复为默认初始状态
void B9LayoutProjectData::New()
{
    // 加载默认配置（如打印尺寸、默认文件名等）
    LoadDefaults();
    // 设置项目为"未修改"状态（dirtied=false）
    SetDirtied(false);
}

// 打开布局文件：从指定路径读取布局文件，加载模型实例及属性
// 参数filepath：布局文件路径；withoutVisuals：是否不加载模型视觉资源（仅加载数据）
// 返回值：bool - 打开成功返回true，失败返回false
bool B9LayoutProjectData::Open(QString filepath, bool withoutVisuals)
{
    // 整型变量i：通用循环变量（此处未实际使用，预留）
    int i;
    // 整型变量FileVersion：存储布局文件的版本号（用于兼容不同版本格式）
    int FileVersion;
    // 布尔变量jumpout：循环退出标记（读取到endinstancelist时置为true）
    bool jumpout = false;

    // 浮点型变量：存储模型实例的位置（x/y/z轴）
    double xp, yp, zp;
    // 浮点型变量：存储模型实例的旋转角度（x/y/z轴）
    double xr, yr, zr;
    // 浮点型变量：存储模型实例的缩放比例（x/y/z轴）
    double xs, ys, zs;
    // 布尔变量：存储模型实例是否翻转
    bool flipped = false;
    // 整型变量：存储模型实例的支撑数量（版本15+新增）
    int numSupports;
    // 整型变量：存储模型实例是否有基础支撑（版本15+新增）
    int hasFoundation;

    // QFile对象：用于操作布局文件
    QFile file(filepath);
    // QTextStream对象：用于按文本格式读取文件内容
    QTextStream in;
    // QString变量buff：临时存储文件读取的字符串（通用缓冲区）
    QString buff;
    // QString变量modelpath：存储当前要加载的模型文件路径
    QString modelpath;

    // 打开文件操作：以只读模式打开文件
    if(!file.open(QIODevice::ReadOnly))
    {
        // 打开失败则返回false
        return false;
    }
    // 检查文件扩展名：仅支持".ro"后缀的布局文件
    if(QFileInfo(filepath).completeSuffix().toLower() != "ro")
        return false;

    // 标记项目为"未修改"状态（默认读取成功后无修改）
    SetDirtied(false);

    // 将文本流关联到打开的文件，开始读取
    in.setDevice(&file);
    // 读取第一个字符串（用于判断文件版本）
    in >> buff;
    // 判断是否为1.4版本及以上的布局文件（以"ver"开头）
    if(buff == "ver")
    {
        // 读取版本号字符串并转换为整数（如"14"→14）
        in >> buff;
        FileVersion = buff.toInt();
        // 跳过所有空白字符（空格、换行等）
        in.skipWhiteSpace();
        // 读取一行作为项目名称（文件名）
        mfilename = in.readLine();
    }
    else// 处理1.3及以下的旧版本文件（无"ver"标识）
    {
        // 旧版本号设为13
        FileVersion = 13;
        // 将文件指针重置到开头（重新读取第一行）
        in.seek(0);
        // 读取第一行作为项目名称
        mfilename = in.readLine();
    }

    // 调试输出：打印布局文件版本号
    qDebug() << "Layout Version: " << FileVersion;

    // 读取一行（跳过"startinstancelist"标识行，无实际处理）
    buff = in.readLine();
    // 循环读取模型实例列表，直到遇到"endinstancelist"
    while(!jumpout)
    {
        // 跳过空白字符（避免读取空行/空格）
        in.skipWhiteSpace();
        // 读取一行内容到缓冲区
        buff = in.readLine();

        // 判断是否未到实例列表结束（不是endinstancelist）
        if(buff != "endinstancelist")
        {
            // 当前行是模型文件路径，赋值给modelpath
            modelpath = buff;

            // 检查模型文件是否存在（路径是否有效）
            if(!QFileInfo(modelpath).exists())
            {
                // 若不存在，拼接布局文件所在目录 + 模型文件名（修复相对路径）
                modelpath = QFileInfo(filepath).absolutePath() + "/" + QFileInfo(modelpath).fileName();
            }
            // 调试输出：打印当前模型路径
            qDebug()<<buff;
            // 调用主程序接口添加模型实例：传入模型路径，返回实例指针
            B9ModelInstance* pinst = pMain->AddModel(modelpath,withoutVisuals);

            // 若模型实例创建失败（文件未找到），提示用户手动查找
            if(pinst == NULL)
            {
                PromptFindLostModel(pinst,modelpath);
            }

            // 读取模型实例的位置参数（x/y/z）
            in >> xp >> yp >> zp;
            // 读取模型实例的旋转参数（x/y/z）
            in >> xr >> yr >> zr;
            // 读取模型实例的缩放参数（x/y/z）
            in >> xs >> ys >> zs;

            // 版本14及以上支持模型翻转属性
            if(FileVersion >= 14)
            {
                // 读取翻转标识字符串并转换为布尔值（1=true，0=false）
                in >> buff;
                flipped = (bool)buff.toInt();
            }
            else
                // 旧版本默认不翻转
                flipped = false;

            // 若模型实例创建成功，设置其属性
            if(pinst != NULL)
            {
                // 设置实例位置（转换为QVector3D类型）
                pinst->SetPos(QVector3D(xp,yp,zp));
                // 设置实例旋转角度
                pinst->SetRot(QVector3D(xr,yr,zr));
                // 设置实例缩放比例
                pinst->SetScale(QVector3D(xs,ys,zs));
                // 设置实例翻转状态
                pinst->SetFlipped(flipped);

                // 更新实例的边界盒（确保高度、尺寸等计算正确）
                pinst->UpdateBounds();
            }
            // 版本15及以上支持支撑结构属性
            if(FileVersion >= 15)
            {
                // 跳过空白字符
                in.skipWhiteSpace();
                // 读取并跳过"beginsupports"标识
                in >> buff;
                // 读取支撑数量
                in >> numSupports;
                // 读取是否有基础支撑
                in >> hasFoundation;
                // 读取并跳过"endsupports"标识（跳过剩余空白）
                in >> buff; in.skipWhiteSpace();
            }
        }
        else
        {
            // 读取到endinstancelist，标记退出循环
            jumpout = true;
        }
    }
    // 记录当前布局文件路径为项目文件名
    mfilename = filepath;

    // 关闭等待光标（恢复正常光标状态）
    Disable_User_Waiting_Cursor();

    // 发射信号：通知外部项目已加载完成
    emit ProjectLoaded();
    // 打开成功，返回true
    return true;
}

// 保存布局文件：将当前项目的模型实例及属性写入指定路径
// 参数filepath：保存的目标路径
// 返回值：bool - 保存成功返回true，失败返回false
bool B9LayoutProjectData::Save(QString filepath)
{
    // 无符号整型变量i/j：循环遍历模型实例和支撑（j未实际使用）
    unsigned int i,j;
    // 指向B9ModelInstance的指针：当前遍历的模型实例
    B9ModelInstance* inst;
    // 指向B9SupportStructure的指针：支撑结构（未实际使用，预留）
    B9SupportStructure* pSup;
    // 布尔变量：实例是否有基础支撑（未实际使用，预留）
    bool instHasFoundation;

    // QFile对象：用于操作保存的文件
    QFile file(filepath);

    // 打开文件：以截断（清空原有内容）+ 只写模式打开
    if(!file.open(QIODevice::Truncate | QIODevice::WriteOnly))
    {
        // 打开失败返回false
        return false;
    }

    // 创建文本输出流，关联到目标文件
    QTextStream out(&file);
    // 写入文件版本标识 + 版本号（LAYOUT_FILE_VERSION为常量）
    out << "ver " << LAYOUT_FILE_VERSION << '\n';
    // 写入项目名称（此处用文件路径代替）
    out << filepath << '\n';

    // 写入模型实例列表开始标识
    out << "startinstancelist" << '\n';

    // 遍历所有模型实例
    for(i = 0; i < pMain->GetAllInstances().size(); i++)
    {
        // 获取当前模型实例指针
        inst = pMain->GetAllInstances()[i];
        // 写入模型文件路径 + 位置参数（x/y/z）
        out << pMain->GetAllInstances()[i]->pData->GetFilePath() << '\n' << inst->GetPos().x() <<" "<< inst->GetPos().y() <<" "<< inst->GetPos().z();
        // 写入旋转参数（x/y/z）
        out <<" "<< inst->GetRot().x() << " "<< inst->GetRot().y() <<" "<< inst->GetRot().z();
        // 写入缩放参数（x/y/z）
        out <<" "<< inst->GetScale().x() << " "<< inst->GetScale().y() <<" "<< inst->GetScale().z();
        // 写入翻转状态（布尔值转整数）
        out <<" " << inst->GetFlipped() << "\n";
    }
    // 写入模型实例列表结束标识
    out << "endinstancelist" << '\n';

    // 标记项目为"未修改"状态
    SetDirtied(false);
    // 记录保存后的文件路径
    mfilename = filepath;
    // 保存成功返回true
    return true;
}

// 结构访问相关函数：
// 获取类成员（Gets）
// 判断项目是否被修改：返回dirtied状态
bool B9LayoutProjectData::IsDirtied()
{
    return dirtied;
}

// 获取项目文件名：未保存时返回"untitled"
QString B9LayoutProjectData::GetFileName()
{
    return mfilename;
}

// 获取模型文件列表：返回当前项目中所有模型的文件路径列表
QStringList B9LayoutProjectData::GetModelFileList()
{
    return modelfilelist;
}

// 获取打印空间尺寸：返回构建空间的x/y/z尺寸（打印平台大小）
QVector3D B9LayoutProjectData::GetBuildSpace()
{
    return dimentions;
}

// 获取任务名称：返回导出任务的名称
QString B9LayoutProjectData::GetJobName()
{
    return jobExportName;
}

// 获取任务描述：返回导出任务的描述信息
QString B9LayoutProjectData::GetJobDescription()
{
    return jobExportDesc;
}

// 设置类成员（Sets）
// 设置项目修改状态：dirt=true表示已修改，false表示未修改
void B9LayoutProjectData::SetDirtied(bool dirt)
{
    dirtied = dirt;
}

// 设置打印空间尺寸：更新构建空间大小，并保存到配置文件
// 参数size：新的打印尺寸（x/y/z）
void B9LayoutProjectData::SetBuildSpaceSize(QVector3D size)
{
    // 更新内存中的尺寸参数
    dimentions = size;

    // 创建QSettings对象：操作应用程序配置文件
    QSettings appSettings;
    // 进入"USERLAYOUT"配置组
    appSettings.beginGroup("USERLAYOUT");
        // 保存X轴尺寸到配置
        appSettings.setValue("DIMENTION_X",size.x());
        // 保存Y轴尺寸到配置
        appSettings.setValue("DIMENTION_Y",size.y());
        // 保存Z轴尺寸到配置
        appSettings.setValue("DIMENTION_Z",size.z());
    // 退出配置组
    appSettings.endGroup();
}

// 设置任务名称：更新导出任务的名称
void B9LayoutProjectData::SetJobName(QString name)
{
    jobExportName = name;
}

// 设置任务描述：更新导出任务的描述信息
void B9LayoutProjectData::SetJobDescription(QString desc)
{
    jobExportDesc = desc;
}

//////////////////////////////////
// 私有成员函数区
//////////////////////////////////

// 加载默认配置：初始化项目默认参数（文件名、打印尺寸等）
void B9LayoutProjectData::LoadDefaults()
{
    // QSettings对象：操作应用程序全局配置
    QSettings appSettings;
    // 进入"USERLAYOUT"配置组
    appSettings.beginGroup("USERLAYOUT");
        // 默认文件名为"untitled"（未保存状态）
        mfilename = "untitled";

        // 读取当前机器配置：创建配置文件读取对象（config/current.ini）
        QSettings* psetting = new QSettings("./config/current"+CONFIG_TYPE,QSettings::IniFormat);
        // 进入"slice"配置组（切片相关配置）
        psetting->beginGroup("slice");
            // 读取当前选中的机器型号
            QString current_machinetype = psetting->value("current_dev").toString();
        // 退出"slice"配置组
        psetting->endGroup();

        // 读取对应机器型号的打印尺寸：创建机器配置文件读取对象
        QSettings* machinesetting = new QSettings("./config/"+ current_machinetype +CONFIG_TYPE, QSettings::IniFormat);
        // 进入"buildsize"配置组（构建尺寸）
        machinesetting->beginGroup("buildsize");
            // 读取X轴打印尺寸
            dimentions.setX(machinesetting->value("buildsize_x").toFloat());
            // 读取Y轴打印尺寸
            dimentions.setY(machinesetting->value("buildsize_y").toFloat());
            // 读取Z轴打印尺寸
            dimentions.setZ(machinesetting->value("buildsize_z").toFloat());
        // 退出"buildsize"配置组
        machinesetting->endGroup();

        // 将读取到的尺寸设置为当前打印空间，并保存到配置
        SetBuildSpaceSize(dimentions);
    // 退出"USERLAYOUT"配置组
    appSettings.endGroup();
}

// 提示查找丢失的模型：当模型文件路径无效时，弹出对话框让用户手动选择
// 参数pinst：模型实例指针（输出参数，找到后赋值）；modelpath：原无效路径
void B9LayoutProjectData::PromptFindLostModel(B9ModelInstance* &pinst, QString modelpath)
{
    // 若模型已找到，直接返回
    if(pinst != NULL)
        return;

    // 标记项目为已修改状态
    SetDirtied(true);

    // 以下代码为注释状态：原逻辑为弹出对话框让用户手动选择丢失的模型文件
    // 弹窗提示模型文件未找到
    //QMessageBox msgBox;
    //msgBox.setText(tr("The model: ") + QFileInfo(modelpath).baseName() +
    //         tr(" can not be located."));
    //msgBox.setInformativeText(tr("Do you want to locate it manually?"));
    //msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::Discard);
    //msgBox.setDefaultButton(QMessageBox::Yes);
    //int response = msgBox.exec();
    //if(response == QMessageBox::Yes)
    //{
    //    // 打开文件对话框让用户选择模型文件
    //    QString correctedfilepath = QFileDialog::getOpenFileName(0, QString(tr("Locate File: ") + QFileInfo(modelpath).baseName()),
    //                                                             "",QString(QFileInfo(modelpath).baseName()+"(*" + QFileInfo(modelpath).suffix() + ")"));
    //    if(!correctedfilepath.isEmpty())
    //    {
    //        // 加载用户选择的模型文件
    //        pinst = pMain->AddModel(correctedfilepath);
    //    }
    //    if(pinst == NULL)//用户未找到有效文件
    //    {
    //        QMessageBox msgBox;
    //        msgBox.setText(tr("substitute file unable to be imported."));
    //        msgBox.exec();
    //    }
    //}
}
