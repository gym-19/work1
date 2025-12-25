#include <QMenu>
#include <QCursor>

#include <QFileDialog>
#include <QMessageBox>
#include <QVector3D>
#include <QGLWidget>
#include <QDebug>
#include <QSettings>
#include <QTranslator>
#include <QtMath>
#include <QString>

#include "b9layout.h"          // 当前类的头文件
#include "b9layoutprojectdata.h"// 工程数据类头文件
#include "slice.h"             // 切片处理类头文件
#include "b9modelinstance.h"   // 模型实例类头文件
#include "OS_Wrapper_Functions.h"// 操作系统包装函数头文件
#include "b9modelwriter.h"     // 模型写入类头文件
#include "filedefine.h"        // 文件定义头文件
#include "geometricfunctions.h"// 几何函数头文件
#include "gcodegenerator.h"
//////////////////////////////////////////////////////
//Public
//////////////////////////////////////////////////////
B9Layout::B9Layout(QWidget *parent, Qt::WindowFlags flags) : QMainWindow(parent, flags)// B9Layout类构造函数，初始化窗口和成员变量
{
    ui.setupUi(this); // ← 主窗口构造函数
    ui.lineEditLayerwidth->setText("1");  // 默认层高 1mm
    ui.horizontalSlider_layer->setVisible(false);
    ui.label_LAYER_COUNT->setVisible(false); // 隐藏标签
    //Initialize project data   初始化工程数据
    project = new B9LayoutProjectData();    // 创建工程数据实例
    project->pMain = this;          // 设置工程数据的主窗口指针

    about_dialog = new Abouot();    // 创建关于对话框实例
    about_dialog->getVersion();     // 获取版本信息
    about_dialog->getPublishDate(); // 获取发布日期

    loadbar = new LoadingBar(0,100,false);	// 创建进度条（范围0-100，不自动重置）
    keyboard_Process = new QProcess(this);  // 创建进程对象，用于处理外部程序调用
    connect(keyboard_Process, SIGNAL(readyRead()), this, SLOT(readoutput()));// 连接进程信号与槽：读取进程输出
    connect(keyboard_Process, SIGNAL(stateChanged(QProcess::ProcessState)), this, SLOT(processState(QProcess::ProcessState)));// 连接进程状态变化信号
    connect(keyboard_Process,SIGNAL(finished(int,QProcess::ExitStatus)),this,SLOT(processFinished(int,QProcess::ExitStatus)));// 连接进程结束信号
    connect(this, SIGNAL(progressadd1()),loadbar,SLOT(setValue()));// 连接进度条更新信号
    isBusy = false;// 初始化忙碌状态为false
    CurrentState = FREEMODE;// 设置当前状态为自由模式

    this->setWindowTitle(tr("Richopto 3D"));    // 设置窗口标题
    //Create the worldview and attach it to the window
    // 创建3D视图并添加到界面
    pWorldView = new WorldView(NULL,this);// 创建世界视图（3D渲染窗口）
    ui.WorldViewContext->addWidget(pWorldView);// 将3D视图添加到UI容器中
    pWorldView->show(); // 显示3D视图

    SetToolModelSelect();//start off with pointer tool  // 初始工具设置为选择工具

    // 支撑编辑相关初始化
    currInstanceInSupportMode = NULL;   // 支撑模式下的当前实例为空
    useContourAid = true;               // 启用轮廓辅助
    useZdirVision = false;              // 禁用Z方向视图
    xRayPercentage = 0.5;               // X射线视图透明度为50%
    current_x = 0;                      // 当前X坐标初始化为0
    //模型视图参数
    tx = 1.0f;                 // X轴缩放比例
    ty = 1.0f;                 // Y轴缩放比例
    tz = 1.0f;                 // Z轴缩放比例
    ui.scalex->setText(QString::number(tx));  // 设置X缩放输入框显示
    ui.scaley->setText(QString::number(ty));  // 设置Y缩放输入框显示
    ui.scalez->setText(QString::number(tz));  // 设置Z缩放输入框显示
    // 切片相关初始化
    cancelslicing = false;// 取消切片标志设为false


    // 初始构建界面（与更新界面不同）
    //build the interface initially - different than update interface..
    BuildInterface();

    //such ad the New()


    // 清空所有实例（初始化状态）
    RemoveAllInstances(); //remove instances.
    project->SetDirtied(false);// 标记工程为未修改（避免更新界面时误判）
    pWorldView->TopView();          // 设置3D视图为顶视图
    UpdateInterface();              // 更新界面状态
    ui.TabWidget->setCurrentIndex(0); //模型列表  // 默认显示模型列表标签页
    SetSupportMode(false);          // 禁用支撑模式

	/*读取配置文件*/
    QSettings psetting("./Config/current"+CONFIG_TYPE, QSettings::IniFormat);// 加载配置文件
	QStringList a;
    psetting.beginGroup("machinetype");// 读取"machinetype"配置组
        a=psetting.allKeys();// 获取所有可用打印机型号
	psetting.endGroup();
    ui.machinetype->clear();        // 清空打印机型号下拉框
    ui.machinetype->addItems(a);    // 添加可用型号到下拉框

    psetting.beginGroup("slice");   // 读取"slice"配置组
        QString dev = psetting.value("current_dev").toString(); //获取当前设备型号
        QString languages = psetting.value("language").toString();  //设置语言
    psetting.endGroup();
    ui.machinetype->setCurrentText(dev); //设置当前选中的机器型号

    //国际语言
    QTranslator *m_ens = new QTranslator();// 创建翻译器
    if(languages=="en")     // 如果配置为英文
    {
        ui.actionE_2->setChecked(true); // 勾选英文菜单
        ui.actionChinese->setChecked(false); // 取消勾选中文菜单
        m_ens->load(":/Language/c_en.qm");     // 加载英文翻译文件
    }
    else if(languages=="zh")// 如果配置为中文
    {
        m_ens->load(":/Language/c_zh.qm");// 加载中文翻译文件
        ui.actionE_2->setChecked(false);
        ui.actionChinese->setChecked(true);
    }
    qApp->installTranslator(m_ens);// 安装翻译器
    ui.retranslateUi(this);         // 重新翻译UI
    about_dialog->setLanguage();     // 设置关于对话框语言

    ui.actionHelp->setVisible(false);// 隐藏帮助菜单

    ui.TabWidget->blockSignals(true);// 阻塞标签页信号（避免切换事件触发）
    ui.TabWidget->setTabEnabled(1, false);// 禁用第二个标签页
    ui.TabWidget->blockSignals(false);     // 恢复信号

    typechanged(0);     // 触发类型变更事件（初始类型0）
    // 设置参数输入框初始值
    ui.lineEdit_center_X->setText(QString::number(type_center_x,'f',3));
    ui.lineEdit_center_Y->setText(QString::number(type_center_y,'f',3));
    ui.lineEdit_rotate->setText(QString::number(type_rotate,'f',3));
    ui.lineEdit_r->setText(QString::number(type_r,'f',3));
    ui.lineEdit_h->setText(QString::number(type_center_z+pWorldView->buildsizez,'f',3));
    ui.lineEdit_xiejiao->setText(QString::number(type_xiejiao,'f',3));
}
// 获取当前选中的模型实例列表
B9Layout::~B9Layout()
{
    unsigned int m;
    // 释放所有模型数据
    for(m=0;m<ModelDataList.size();m++)
    {
        delete ModelDataList[m];
    }
    delete project;// 释放工程数据
    delete pWorldView;// 释放3D视图
    keyboard_Process->deleteLater();// 延迟释放进程对象
	keyboard_Process = NULL;
}

// 获取当前选中的模型实例列表
//returns a list of the currently selected instances
std::vector<B9ModelInstance*> B9Layout::GetSelectedInstances()
{
    std::vector<B9ModelInstance*> insts;
    int i;
    // 遍历选中的列表项，添加对应的实例
    for(i=0;i<ui.ModelList->selectedItems().size();i++)
    {
        insts.emplace_back(FindInstance(ui.ModelList->selectedItems()[i]));
    }
    return insts;
}
// 获取所有模型实例列表
std::vector<B9ModelInstance*> B9Layout::GetAllInstances()
{
    unsigned int d, i;
    std::vector<B9ModelInstance*> allInsts;
    // 遍历所有模型数据及其实例
    for(d = 0; d < ModelDataList.size(); d++)
    {
        for(i = 0; i < ModelDataList[d]->instList.size(); i++)
        {
            allInsts.emplace_back(ModelDataList[d]->instList[i]);
        }
    }

    return allInsts;
}

//////////////////////////////////////////////////////
//Public Slots
//////////////////////////////////////////////////////

// 文件操作：新建工程
int B9Layout::New()
{
    int ret=-1;
    // 如果当前工程有修改且存在模型，询问是否保存
    //if the layout is dirty - ask the user if they want to save.
    if(project->IsDirtied()&& ui.ModelList->count() > 0)
    {
        QMessageBox msgBox;
        msgBox.setText(tr("Have loaded model")); //已装载模型。
        msgBox.setInformativeText(tr("Save current project?"));//是否保存当前工程？
        msgBox.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        msgBox.setDefaultButton(QMessageBox::Save);
        msgBox.button(QMessageBox::Save)->setText(tr("Save")); // 保存按钮文本
        msgBox.button(QMessageBox::Discard)->setText(tr("Discard"));//忽略按钮文本
        msgBox.button(QMessageBox::Cancel)->setText(tr("Cancel"));//取消按钮文本
        ret = msgBox.exec();


        switch (ret)
        {
        case QMessageBox::Save:
            SaveAs();
            break;
        case QMessageBox::Discard:
            //nothing
            break;
        case QMessageBox::Cancel:
            return QMessageBox::Cancel;
            break;
        default:
            break;
        }
    }

    //when we close the window - we want to make a new project.关闭窗口时，我们需要创建一个新项目
    //because we might open the window again and we want a fresh start.因为可能会再次打开窗口，希望有一个全新的开始
    // 关闭窗口时创建新工程（确保下次打开是全新状态）
    SetSupportMode(false);// 禁用支撑模式
    RemoveAllInstances(); //remove instances.
    // 移除所有实例
    project->New();// 新建工程
    project->SetDirtied(false);//because UpdatingBuildSpaceUI dirties things in a round about way.因为更新构建空间界面（UpdatingBuildSpaceUI）会以间接的方式导致内容混乱
    // 标记为未修改
    pWorldView->TopView();
    // 重置为顶视图
    UpdateInterface();// 更新界面
    return ret;

}

// 文件操作：打开工程（withoutVisuals：是否无需视觉渲染）
QString B9Layout::Open(bool withoutVisuals)
{
    bool success;

    QSettings settings;
    // 检查是否需要先保存当前工程
    if(project->IsDirtied()&& ui.ModelList->count() > 0)
    {
        QMessageBox msgBox;
        msgBox.setText(tr("Save project"));//当前工程被修改
        msgBox.setInformativeText(tr("Save current project?")); //载入新工程前是否保存当前工程?
        msgBox.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        msgBox.setDefaultButton(QMessageBox::Save);
        msgBox.button(QMessageBox::Save)->setText(tr("Save"));//保存
        msgBox.button(QMessageBox::Discard)->setText(tr("Discard"));//忽略
        msgBox.button(QMessageBox::Cancel)->setText(tr("Cancel"));//取消
        int ret = msgBox.exec();

        switch (ret)
        {
        case QMessageBox::Save:
            SaveAs();
            break;
        case QMessageBox::Discard:
            //do nothing
            break;
        case QMessageBox::Cancel:
            return "";
            break;
        default:
            break;
        }
    }
    // 打开文件对话框选择工程文件
    QString filename = QFileDialog::getOpenFileName(this,
                                                    tr("Open Richopto3D job"), 
		                                            settings.value("WorkingDir").toString(), 
		                                            tr("Richopto3D (*.ro)"));

    if(filename.isEmpty())// 用户取消选择
    {return "";}

    QApplication::setOverrideCursor(Qt::WaitCursor);// 显示等待光标

    SetSupportMode(false);// 禁用支撑模式
    RemoveAllInstances(); //remove instances.// 移除所有实例

    success = project->Open(filename,withoutVisuals); //打开工程文件

    //lets update some of the UI stuff to match what we just loaded.更新部分UI内容，使其与刚加载的内容保持一致
    pWorldView->UpdatePlasmaFence();

    QApplication::restoreOverrideCursor(); // 恢复光标
    if(!success)
    {
        QMessageBox::warning(this, tr("Richopto3D"), tr("Unable To Open job---"),QMessageBox::Ok);
        return "";
    }

    CleanModelData();// now delete unneeded model data  // 删除不需要的模型数据
    // 更新最近工作目录
    //set recent directory.
    settings.setValue("WorkingDir", QFileInfo(filename).absolutePath());
    return filename;

}

// 文件操作：保存工程
void B9Layout::Save()
{
    if(project->GetFileName() == "untitled")// 如果是未命名工程，调用另存为
    {
        SaveAs();
    }
    else    // 否则直接保存到当前文件
    {
        project->Save(project->GetFileName());
    }
}

// 文件操作：另存为
void B9Layout::SaveAs()
{
    bool success;
    QSettings settings;
    // 弹出一个跨平台的保存文件对话框，让用户选路径，并把路径返回到 filename
    QString filename = CROSS_OS_GetSaveFileName(this, tr("Save Richopto3D job"),
                                                                                  settings.value("WorkingDir").toString(),
                                                                                   tr("Richopto3D (*.ro)"),QStringList("ro"));
    if(filename.isEmpty()) // 用户取消
    {
        return;
    }

    success = project->Save(filename);// 保存工程
    if(!success)// 保存失败
    {
        QMessageBox::warning(this, tr("Richopto3D"), tr("Unable To Save Project"),QMessageBox::Ok);
        return;
    }
    // 更新最近工作目录
    settings.setValue("WorkingDir",QFileInfo(filename).absolutePath());
}

//interface

// 界面操作：标签页切换事件
void B9Layout::OnChangeTab(int idx)
{
    //    QGLFormat he();
    if(idx == 0)// 切换到模型列表标签页
    {
        OnToggleZDir(false);// 禁用Z方向视图
        SetSupportMode(false);// 禁用支撑模式
    }
    if (idx == 1)// 切换到支撑标签页
	{
        SetModelApha(false); // 禁用模型透明度
        ui.checkBox_Apha->setChecked(false);// 取消透明度勾选
        SetSupportMode(true);// 启用支撑模式
        pWorldView->TopView();// 切换到顶视图
	}
}

/*更新工作台尺寸*/
void B9Layout::UpdateExtentsUI()
{
    // 设置工作台X/Y/Z尺寸显示
    ui.Print_Extents_X->setText(QString::number(ProjectData()->GetBuildSpace().x(),'g',4));
    ui.Print_Extents_Y->setText(QString::number(ProjectData()->GetBuildSpace().y(),'g',4));
    ui.Print_Extents_Z->setText(QString::number(ProjectData()->GetBuildSpace().z(),'g',4));
}

// 构建界面（初始化UI元素和信号连接）
void B9Layout::BuildInterface()
{
    unsigned int i, indx;

    /*工具条*//*工具条添加动作*/
    ui.modelModifierToolBar->addAction(ui.actionDrop_To_Floor);// 添加"落到地面"动作
    ui.modelModifierToolBar->addAction(ui.action_center);// 添加"居中"动作
    ui.modelModifierToolBar->addAction(ui.actionTop);// 添加"置顶"动作
    ui.modelModifierToolBar->addAction(ui.actionDuplicate);// 添加"复制"动作
    ui.modelModifierToolBar->addAction(ui.actionReset_Rotation);// 添加"重置旋转"动作

    // 视图工具条添加视图切换动作
        ui.viewToolBar->addAction(ui.actionCenter_View);
        ui.viewToolBar->addAction(ui.actionFront_View);
        ui.viewToolBar->addAction(ui.actionBack_View);
        ui.viewToolBar->addAction(ui.actionLeft_View);
        ui.viewToolBar->addAction(ui.actionRight_View);
        ui.viewToolBar->addAction(ui.actionTop_View);
        ui.viewToolBar->addAction(ui.actionBottom_View);

        // 模型工具条添加模型操作动作
        ui.modelToolBar->addAction(ui.actionSelection);
        ui.modelToolBar->addAction(ui.actionMove);
        ui.modelToolBar->addAction(ui.actionSpin);
        ui.modelToolBar->addAction(ui.actionOrientate);
        ui.modelToolBar->addAction(ui.actionScale);

        // 创建X射线视图滑块并添加到工具条
        pXRaySlider = new QSlider(ui.viewToolBar);
        pXRaySlider->setOrientation(Qt::Horizontal);  // 水平方向
        pXRaySlider->setMaximum(1000);  // 最大值1000（对应100%）
        pXRaySlider->setMinimum(0);     // 最小值0
        pXRaySlider->setValue(500);     // 默认值500（50%）
        pXRaySlider->setEnabled(false); // 初始禁用
        ui.xRayToolBar->addAction(ui.actionZ_dir_Vision);  // 添加Z方向视图动作
        ui.xRayToolBar->addWidget(pXRaySlider);  // 添加滑块到工具条

        ui.verticalScrollBar_type->setRange(0,6);  // 设置类型滚动条范围
        // 信号与槽连接
            QObject::connect(ui.actionExit, SIGNAL(triggered()), this, SLOT(Exit()));// 退出程序
            QObject::connect(project,SIGNAL(DirtChanged(bool)),this,SLOT(UpdateInterface()));// 工程修改状态变化时更新界面
            QObject::connect(ui.actionCenter_View,SIGNAL(triggered()),pWorldView,SLOT(CenterView()));// 中心视图
            QObject::connect(ui.actionTop_View,SIGNAL(triggered()),pWorldView,SLOT(TopView()));// 顶视图
            QObject::connect(ui.actionRight_View,SIGNAL(triggered()),pWorldView,SLOT(RightView()));// 右视图
            QObject::connect(ui.actionFront_View,SIGNAL(triggered()),pWorldView,SLOT(FrontView()));// 前视图
            QObject::connect(ui.actionBack_View,SIGNAL(triggered()),pWorldView,SLOT(BackView()));// 后视图
            QObject::connect(ui.actionLeft_View,SIGNAL(triggered()),pWorldView,SLOT(LeftView()));// 左视图
            QObject::connect(ui.actionBottom_View,SIGNAL(triggered()),pWorldView,SLOT(BottomView()));// 底视图
            QObject::connect(ui.TabWidget,SIGNAL(currentChanged(int)),this,SLOT(OnChangeTab(int)));// 标签页切换

            QObject::connect(ui.actionReset_Rotation, SIGNAL(triggered()), this, SLOT(ResetSelectionRotation()));// 重置旋转
            QObject::connect(ui.actionAbout,SIGNAL(triggered()),this,SLOT(VersionAbout()));// 关于对话框
            QObject::connect(ui.actionPerspective,SIGNAL(toggled(bool)),pWorldView,SLOT(SetPerpective(bool)));// 透视模式切换
            QObject::connect(ui.ModelList,SIGNAL(itemSelectionChanged()),this,SLOT(RefreshSelectionsFromList()));// 模型列表选择变化

            QObject::connect(ui.action_display_spTRi, SIGNAL(triggered(bool)),this, SLOT(SetTriColor(bool)));// 显示支撑三角形
            QObject::connect(ui.actionContour_Aid_2, SIGNAL(toggled(bool)), this, SLOT(OnToggleContourAid(bool)));// 轮廓辅助切换

            QObject::connect(ui.pushButton_ResetRot, SIGNAL(clicked()), this, SLOT(ResetSelectionRotation()));// 重置旋转按钮
            QObject::connect(ui.checkBox_Apha, SIGNAL(clicked()), this, SLOT(UpdateInterface()));// 透明度勾选框
            QObject::connect(ui.scalelock, SIGNAL(clicked()), this, SLOT(UpdateInterface()));// 缩放锁定

            QObject::connect(pXRaySlider, SIGNAL(valueChanged(int)), this, SLOT(OnXRayChange(int)));// X射线滑块变化
            QObject::connect(ui.actionZ_dir_Vision, SIGNAL(triggered(bool)), this, SLOT(OnToggleZDir(bool)));// Z方向视图切换

            QObject::connect(ui.pushButton_To_Floor, SIGNAL(clicked()), this, SLOT(Translate_to_Floor()));// 落到地面按钮
            QObject::connect(ui.pushButton_To_center, SIGNAL(clicked()), this, SLOT(Translate_to_Center()));// 居中按钮
            QObject::connect(ui.pushButton_To_Top, SIGNAL(clicked()), this, SLOT(Translate_to_Top()));// 置顶按钮

            QObject::connect(ui.pushButton_apply, SIGNAL(clicked()), this, SLOT(Apply_TypeChange()));// 应用类型变更
            QObject::connect(ui.pushButton_addlinedata, SIGNAL(clicked()), this, SLOT(AddPrintData()));// 添加打印数据
            QObject::connect(ui.pushButton_clearlinedata, SIGNAL(clicked()), this, SLOT(ClearPrintData()));// 清空打印数据
            QObject::connect(ui.pushButton_compute, SIGNAL(clicked()), this, SLOT(Compute3DPrintData()));// 计算3D打印数据

            QObject::connect(ui.pushButtonslice, SIGNAL(clicked()), this, SLOT(OnClickSliceButton()));
            QObject::connect(ui.horizontalSlider_layer, SIGNAL(valueChanged(int)), this, SLOT(OnLayerSliderChanged(int)));


            QObject::connect(ui.pushButton_export, SIGNAL(clicked()), this, SLOT(Export3DPrintData()));// 导出打印数据
            QObject::connect(ui.action_center, SIGNAL(triggered()), this, SLOT(DropSelectionToCenter()));// 选中模型居中
            QObject::connect(ui.actionTop, SIGNAL(triggered()), this, SLOT(DropSelectionToTop()));// 选中模型置顶
            QObject::connect(ui.actionSave_STL, SIGNAL(triggered()), this, SLOT(DlgExportToSTL()));// 导出STL

            QObject::connect(ui.pushButton_export, SIGNAL(clicked()), this, SLOT(Export3DPrintData()));

            QObject::connect(ui.verticalScrollBar_type, SIGNAL(valueChanged(int)), this, SLOT(typechanged(int)));// 类型滚动条变化
            ui.radioButton_project->setChecked(true);  // 默认选中工程单选按钮
            ui.savelayout->hide(); /*隐藏布局保存按钮*/
}

/*鼠标右键菜单*/
void B9Layout::contextMenuEvent(QContextMenuEvent *event)
{
    if (pWorldView->RightMouseEnabled())  // 如果右键菜单可用
    {
        QMenu menu(this);  // 创建菜单
        if (ui.TabWidget->currentIndex() == 0) // 模型界面
        {
            menu.addAction(ui.actionAdd_Model);  // 添加模型
            menu.addAction(ui.actionDuplicate);  // 复制
            menu.addAction(ui.actionDelete_Model);  // 删除模型
            menu.addSeparator();  // 分隔线
            menu.addAction(ui.actionMove);  // 移动
            menu.addAction(ui.actionScale);  // 缩放
            menu.addAction(ui.actionDrop_To_Floor);  // 落到地面
        }
        else if (ui.TabWidget->currentIndex() == 1) // 支撑界面
        {
            menu.addAction(ui.actionContour_Aid_2);  // 轮廓辅助
            menu.addAction(ui.action_display_spTRi);  // 显示支撑三角形
        }
        menu.exec(event->globalPos());  // 在鼠标位置显示菜单
        pWorldView->rightmouseable = false;  // 禁用右键菜单（等待下次触发）
    }
}
// 检查模型透明度是否启用
bool B9Layout::ModelAphaEnabled()
{
	return useApha;
}
// 设置模型透明度
void B9Layout::SetModelApha(bool a)
{
	useApha = a;
}
// 更新界面状态（根据选择和模式动态调整UI元素）
void B9Layout::UpdateInterface()
{
    qDebug()<<"UpdateInterface begin";
    if (ui.checkBox_Apha->isChecked())// 如果启用透明度
	{
        SetModelApha(ui.checkBox_Apha->isChecked());
        QSettings* psetting = new QSettings("./config/current"+CONFIG_TYPE, QSettings::IniFormat);
		psetting->beginGroup("slice");
        model_apha = psetting->value("model_apha").toInt() / 100.0;// 从配置读取透明度值
        pWorldView->model_apha = model_apha;// 设置3D视图的模型透明度
		psetting->endGroup();
	}
    else// 不启用透明度
	{
        SetModelApha(ui.checkBox_Apha->isChecked());
        pWorldView->model_apha = 1.0; // 完全不透明
	}

    if (ui.ModelList->count() > 0)// 如果模型列表有内容
	{

	}
    else// 模型列表为空
	{
        ui.modelToolBar->hide();// 隐藏模型工具条
        ui.menuModelTools->setEnabled(false);// 禁用模型工具菜单
	}

    if(ui.ModelList->selectedItems().size() <= 0 )//no items selected.// 没有选中项
    {
        ui.modelModifierToolBar->hide();// 隐藏模型修改工具条
        ui.menuModelModifiers->setEnabled(false);/*模型编辑*/  /*禁用模型编辑菜单*/

        //ui.duplicateButton->setEnabled(false);
        ui.savelayout->setEnabled(false); // 禁用布局保存
        ui.RemoveButton->setEnabled(false); // 禁用删除按钮
        ui.actionDelete_Model->setEnabled(false); // 禁用删除模型动作
    }
    else//1 or more items selected// 有1个或多个选中项
    {
        if(!SupportModeInst()) /*非支撑模式*/
        {
            ui.modelToolBar->show();// 显示模型工具条
            ui.menuModelTools->setEnabled(true);// 启用模型工具菜单

            ui.menuModelModifiers->setEnabled(true);// 启用模型修改菜单
            ui.modelModifierToolBar->show();// 显示模型修改工具条
        }
        //ui.duplicateButton->setEnabled(true);
        ui.savelayout->setEnabled(true);// 启用布局保存
        ui.RemoveButton->setEnabled(true);// 启用删除按钮
        ui.actionDelete_Model->setEnabled(true);// 启用删除模型动作
    }
    if(ui.ModelList->selectedItems().size() <= 0 ||
       ui.ModelList->selectedItems().size() > 1)
        // 没有选中项或多个选中项
    {

        ui.ModelTranslationBox->hide(); // 隐藏模型平移设置框
    }
    else // 恰好一个选中项
    {
        ui.ModelTranslationBox->show();// 显示模型平移设置框

        B9ModelInstance* inst = FindInstance(ui.ModelList->selectedItems()[0]);// 获取选中的实例
         // 更新位置、旋转、缩放等输入框显示
        ui.posx->setText(QString().number(inst->GetPos().x(),'f',2));
        ui.posy->setText(QString().number(inst->GetPos().y(),'f',2));
        ui.posz->setText(QString().number(inst->GetMinBound().z(),'f',2));

        ui.rotz->setText(QString().number(inst->GetRot().z()));
        ui.rotx->setText(QString().number(inst->GetRot().x()));
        ui.roty->setText(QString().number(inst->GetRot().y()));

        ui.Model_Spin_horizontalSlider->blockSignals(true);
        ui.Model_Spin_horizontalSlider->setValue(inst->GetRot().z());
        ui.Model_Spin_horizontalSlider->blockSignals(false);

        ui.scalex->setText(QString().number(inst->GetScale().x()));// 阻塞信号
        ui.scaley->setText(QString().number(inst->GetScale().y()));// 设置旋转滑块
        ui.scalez->setText(QString().number(inst->GetScale().z()));// 恢复信号
         if(ui.scalelock->isChecked()){     // 如果锁定缩放比例
             ui.scaley->setEnabled(false);  // 禁用Y缩放输入
             ui.scalez->setEnabled(false);  // 禁用Z缩放输入
         }else {
             ui.scaley->setEnabled(true);
             ui.scalez->setEnabled(true);
         }
        qDebug()<<QObject::tr("scalys -y = %1").arg(inst->GetScale().y());
    // 更新模型尺寸显示
        //        ui.flipx->setChecked(inst->GetFlipped());
        ui.modelsizex->setText(QString().number(inst->GetMaxBound().x() - inst->GetMinBound().x()));
        ui.modelsizey->setText(QString().number(inst->GetMaxBound().y() - inst->GetMinBound().y()));
        ui.modelsizez->setText(QString().number(inst->GetMaxBound().z() - inst->GetMinBound().z()));
    }
    // 刷新支撑结构标签页状态
    //refresh support structure tab as well.
    if(SupportModeInst() != NULL)// 处于支撑模式
    {
        ui.action_display_spTRi->setEnabled(true);  // 启用显示支撑三角形
        ui.action_display_spTRi->setCheckable(true);
        ui.menuModelModifiers->setEnabled(false);  // 禁用模型修改菜单
        ui.menuModelTools->setEnabled(false);  // 禁用模型工具菜单
        ui.actionContour_Aid_2->setEnabled(true);  // 启用轮廓辅助
        ui.modelModifierToolBar->hide();  // 隐藏模型修改工具条
        ui.modelToolBar->hide();  // 隐藏模型工具条
        ui.xRayToolBar->show();  // 显示X射线工具条
        ui.actionX_Ray_Vision->setEnabled(true);  // 启用X射线视图
        ui.actionZ_dir_Vision->setEnabled(true);  // 启用Z方向视图
    }
    else// 非支撑模式
    {	
        ui.action_display_spTRi->setEnabled(false);// 禁用显示支撑三角形
		if (ui.action_display_spTRi->isChecked()) 
		{
            SetTriColor(false);// 关闭三角形显示
			ui.action_display_spTRi->setCheckable(false);			
		}
        ui.actionContour_Aid_2->setEnabled(false);// 禁用轮廓辅助
        ui.xRayToolBar->hide();// 隐藏X射线工具条
        ui.actionX_Ray_Vision->setEnabled(false);// 禁用X射线视图
        ui.actionZ_dir_Vision->setEnabled(false);// 禁用Z方向视图
        UpdateExtentsUI();  // 更新工作台尺寸显示
    }
    qDebug()<<"UpdateInterface end";
}
// 应用模型变换（位置、旋转、缩放）
void B9Layout::PushTranslations()
{
    QString scalex;
    QString scaley;
    QString scalez;
    if(ui.scalelock->isChecked())// 如果锁定缩放比例
    {
        scalex = ui.scalex->text();
        scaley = ui.scalex->text();// Y缩放与X一致
        scalez = ui.scalex->text();// Z缩放与X一致

        ui.scaley->blockSignals(true);//暂时屏蔽 scaley 的 textChanged() / valueChanged() 等信号
        ui.scaley->setText(scalex);// 更新Y缩放输入框
        ui.scaley->blockSignals(false);//重新允许 Y 发出信号，恢复 normal 状态

        ui.scalez->blockSignals(true);
        ui.scalez->setText(scalex);
        ui.scalez->blockSignals(true);//？
    }
    else// 不锁定缩放比例
    {
        scalex = ui.scalex->text();
        scaley = ui.scaley->text();
        scalez = ui.scalez->text();
    }
    if(ui.ModelList->selectedItems().size()>1)// 多个模型被选中
    {
        for(int mp=0;mp<ui.ModelList->selectedItems().size();mp++)
        {
            B9ModelInstance* inst = FindInstance(ui.ModelList->selectedItems()[mp]);
            Select(inst);// 选中当前实例
            // 设置旋转
            SetSelectionRot(QVector3D(ui.rotx->text().toDouble(),
                                                        ui.roty->text().toDouble(),
                                                        ui.rotz->text().toDouble()));
            // 设置缩放
            SetSelectionScale(scalex.toDouble(),0,0,1);
            SetSelectionScale(0,scaley.toDouble(),0,2);
            SetSelectionScale(0,0,scalez.toDouble(),3);
            MakeOrder(inst); // 排列模型位置（避免重叠）
            for(unsigned int i = 0; i < GetSelectedInstances().size(); i++) // 更新所有选中实例的边界
            {
                GetSelectedInstances()[i]->UpdateBounds();
            }
        }
    }
    else// 单个模型被选中
    {
        // 设置位置
        SetSelectionPos(ui.posx->text().toDouble(),0,0,1);
        SetSelectionPos(0,ui.posy->text().toDouble(),0,2);
        SetSelectionPos(0,0,ui.posz->text().toDouble(),3);
        // 把界面上填的 X/Y/Z 三个旋转角度（单位：度）一次性设给当前选中的所有模型实例。
        SetSelectionRot(QVector3D(ui.rotx->text().toDouble(),
                                  ui.roty->text().toDouble(),
                                  ui.rotz->text().toDouble()));
        // 设置缩放
        SetSelectionScale(scalex.toDouble(),0,0,1);
        SetSelectionScale(0,scaley.toDouble(),0,2);
        SetSelectionScale(0,0,scalez.toDouble(),3);
        // 更新边界
        for(unsigned int i = 0; i < GetSelectedInstances().size(); i++)
        {
            GetSelectedInstances()[i]->UpdateBounds();
        }
    }
    UpdateInterface();  // 更新界面
  
}
// 模型旋转滑块值变化时触发（用户操作）
//when the spin slider changes value by the user.
void B9Layout::OnModelSpinSliderChanged(int val)
{
    // 设置选中模型的旋转    只改 Z 旋转，XY 保持界面原值
    SetSelectionRot(QVector3D(ui.rotx->text().toDouble(),
                              ui.roty->text().toDouble(),
                              val));

    ui.rotz->setText(QString::number(val));// 更新旋转输入框
}

// 模型旋转滑块释放时触发
void B9Layout::OnModelSpinSliderReleased()
{
    // 更新所有选中实例的边界
    for(unsigned int i = 0; i < GetSelectedInstances().size(); i++)
    {
        GetSelectedInstances()[i]->UpdateBounds();
        //对每个实例调 UpdateBounds()：重新计算世界坐标系的 AABB 包围盒（用于后续碰撞检测、视图缩放、切片范围）。
    }
    UpdateInterface();// 更新界面
}
//一键锁等比缩放
void B9Layout::LockScale(bool lock)
{
    if(lock)
    {
        //三行分别把 X、Y、Z 缩放全部强制写成 X 框里的值。
        SetSelectionScale(ui.scalex->text().toDouble(),0,0,1);
        SetSelectionScale(0,ui.scalex->text().toDouble(),0,2);
        SetSelectionScale(0,0,ui.scalex->text().toDouble(),3);
        UpdateInterface();
    }
}


//tools interface 工具模式总入口
void B9Layout::SetTool(TOOL toolname)
{
    if(toolname == MODELSELECT)
        SetToolModelSelect();
    else if(toolname == MODELMOVE)
        SetToolModelMove();
    else if(toolname == MODELSPIN)
        SetToolModelSpin();
    else if(toolname == MODELORIENTATE)
        SetToolModelOrientate();
    else if(toolname == MODELSCALE)
        SetToolModelScale();
}
//进入“选择工具”
void B9Layout::SetToolModelSelect()
{
    pWorldView->SetTool(MODELSELECT);//告诉 3D 渲染窗口 把当前工具切成 选择模式。内部会改变鼠标光标（箭头 → 手形）、关闭轴操纵器、开启拾取逻辑。
    ui.actionSelection->setChecked(true);//只有“选择”按钮被按下（高亮），其余全部弹起。
    ui.actionMove->setChecked(false);
    ui.actionOrientate->setChecked(false);
    ui.actionSpin->setChecked(false);
    ui.actionScale->setChecked(false);
}
//进入“移动工具”
void B9Layout::SetToolModelMove()
{
    pWorldView->SetTool(MODELMOVE);//3D 视图切换到 平移操纵器（出现 X/Y/Z 箭头或圆盘）
    ui.actionMove->setChecked(true);
    ui.actionSelection->setChecked(false);
    ui.actionOrientate->setChecked(false);
    ui.actionSpin->setChecked(false);
    ui.actionScale->setChecked(false);
}
//进入“旋转工具”save
void B9Layout::SetToolModelSpin()
{
    pWorldView->SetTool(MODELSPIN);//视图出现 弧形旋转操纵器（轨迹球或三圆环）
    ui.actionOrientate->setChecked(false);
    ui.actionSpin->setChecked(true);
    ui.actionMove->setChecked(false);
    ui.actionSelection->setChecked(false);
    ui.actionScale->setChecked(false);
}
//进入“定向工具”
void B9Layout::SetToolModelOrientate()
{
    pWorldView->FrontView();//先强制把摄像机切到正视图（+Y 方向俯视），方便用户“摆正”模型。

    pWorldView->SetTool(MODELORIENTATE);//出现 面贴附操纵器：可以把模型的某个面快速贴到平台上。通常配合“点击面 → 自动旋转到最朝下”逻辑。
    ui.actionOrientate->setChecked(true);
    ui.actionSpin->setChecked(false);
    ui.actionMove->setChecked(false);
    ui.actionSelection->setChecked(false);
    ui.actionScale->setChecked(false);
}
//进入“缩放工具”
void B9Layout::SetToolModelScale()
{
    pWorldView->SetTool(MODELSCALE);//出现 统一缩放操纵器（中心立方体或圆环）。
    ui.actionScale->setChecked(true);
    ui.actionMove->setChecked(false);
    ui.actionSelection->setChecked(false);
    ui.actionOrientate->setChecked(false);
    ui.actionSpin->setChecked(false);
}
//退出当前工具
void B9Layout::ExitToolAction()
{
    pWorldView->ExitToolAction();//把当前操纵器隐藏、鼠标模式恢复为默认箭头。
}


//轮廓辅助线开关
//contour aid
void B9Layout::OnToggleContourAid(bool tog)
{
    useContourAid = tog;//纯布尔翻转；不立即刷新视图。在绘制或切片时才会读取 useContourAid，决定是否画每层轮廓辅助线（帮助观察悬空/缺失支撑）。
}
//供渲染循环或切片模块查询开关状态。
bool B9Layout::ContourAidEnabled()
{
    return useContourAid;
}

//xray vision
// 当X射线视图滑块值变化时触发，更新X射线透明度比例
// 参数val为滑块当前值（范围0-1000），转换为0.0-1.0的比例值
void B9Layout::OnXRayChange(int val)
{
    xRayPercentage = float(val)/1000.0;// 将滑块值转换为百分比（例如500→0.5表示50%透明度）
}
// 获取当前X射线视图的透明度比例
// 返回值为0.0-1.0的浮点值，表示模型的透明程度
float B9Layout::XRayPercentage()
{
    return xRayPercentage;// 返回当前X射线透明度比例
}
// 获取当前X轴位置（用于X射线视图或切片查看）
// 返回值为当前查看的X坐标位置
float B9Layout::getCurrentX()
{
    return current_x;// 返回当前X轴位置
}
// 切换Z方向视图模式（启用/禁用）
// 参数tog为true时启用Z方向视图，false时禁用
void B9Layout::OnToggleZDir(bool tog)
{
    if (tog)// 启用Z方向视图
	{
        pXRaySlider->setEnabled(true);  // 启用X射线滑块（允许调整透明度）
        useZdirVision = true;  // 标记Z方向视图为启用状态
        ui.actionX_Ray_Vision->setChecked(false);  // 取消X射线视图的勾选状态
	}
	else
	{
        ui.actionZ_dir_Vision->setChecked(false);  // 取消Z方向视图的勾选状态
        useZdirVision = false;  // 标记Z方向视图为禁用状态
        if(!useZdirVision)pXRaySlider->setEnabled(false);  // 禁用X射线滑块（Z方向视图关闭时无需调整）
	}
}

// 检查Z方向视图是否启用
// 返回值为true表示启用，false表示禁用
bool B9Layout::ZDirEnabled()
{
    return useZdirVision; // 返回Z方向视图的启用状态
}
// 自动排列模型实例，避免在工作台内重叠
// 参数target为需要排列的目标模型实例
void B9Layout::MakeOrder(B9ModelInstance* target)
{
    //    B9ModelInstance* newinst;
    B9ModelInstance* compareinst;  // 用于比较的其他模型实例
    bool good = true;  // 标记当前位置是否可用（不重叠）
    double x;  // 遍历的X坐标
    double y;  // 遍历的Y坐标
    double xkeep;  // 最终确定的X坐标
    double ykeep;  // 最终确定的Y坐标
    B9ModelInstance* inst = target;  // 目标模型实例
    // 计算目标模型在X和Y方向上的尺寸（最大边界-最小边界）
    double xsize = inst->GetMaxBound().x() - inst->GetMinBound().x();
    double ysize = inst->GetMaxBound().y() - inst->GetMinBound().y();
    // 输出调试信息：工作台X/Y尺寸
    qDebug()<<tr("xsize=%1,ysize=%2").arg(project->GetBuildSpace().x()).arg(project->GetBuildSpace().y());
    xkeep = 0;  // 初始化X坐标
    ykeep = 0;  // 初始化Y坐标

    // 在工作台X范围内遍历可能的位置（从左到右，步长为模型X尺寸+1mm）
    for(x = -project->GetBuildSpace().x()*0.5 + xsize/2; x <= project->GetBuildSpace().x()*0.5 - xsize/2; x += xsize + 1)
    {
         // 在工作台Y范围内遍历可能的位置（从下到上，步长为模型Y尺寸+1mm）
        for(y = -project->GetBuildSpace().y()*0.5 + ysize/2; y <= project->GetBuildSpace().y()*0.5 - ysize/2; y += ysize + 1)
        {
            good = true;// 假设当前位置可用
            for(unsigned int d=0;d<ModelDataList.size();d++)
            {
                for(unsigned int n=0;n<ModelDataList[d]->instList.size();n++)
                {
                    compareinst = ModelDataList[d]->instList[n];// 获取比较实例
                    // 检测当前位置（x,y）与比较实例的边界是否重叠
                    if(((x - xsize/2) < compareinst->GetMaxBound().x()) && ((x + xsize/2) > compareinst->GetMinBound().x()) && ((y - ysize/2) < compareinst->GetMaxBound().y()) && ((y + ysize/2) > compareinst->GetMinBound().y()))
                    {
                        good = false;// 标记为重叠，位置不可用
                    }
                }
            }
            if(good)// 如果当前位置不与任何实例重叠
            {
                xkeep = x;// 记录可用X坐标
                ykeep = y;// 记录可用Y坐标
            }
        }
    }
    // 设置模型到找到的位置
    inst->SetPos(QVector3D(xkeep,ykeep,inst->GetPos().z()));
    inst->SetRot(inst->GetRot());
    inst->SetScale(inst->GetScale());
    inst->SetFlipped(inst->GetFlipped());
    inst->SetBounds(inst->GetMaxBound() + (inst->GetPos() - inst->GetPos()),inst->GetMinBound() + (inst->GetPos() - inst->GetPos()));

    //    SelectOnly(inst);
}


// 添加模型（从文件路径加载）
//model
B9ModelInstance* B9Layout::AddModel(QString filepath, bool bypassVisuals)
{
    QSettings settings;

    //注释掉for，不能实现多选模式
    //多选获取的文件夹应该在调用本函数的地方使用
    //    for(int num = 0;num<filepaths.size();num++)
    //    {
    //        QString filepath = filepaths.at(num);
    if(filepath.isEmpty()) // 如果文件路径为空，打开文件对话框选择
    {
        filepath = QFileDialog::getOpenFileName(this,
                                                tr("Open Model"), settings.value("WorkingDir").toString(), tr("Models (*.stl)"));

        //cancel button
        if(filepath.isEmpty())// 用户取消选择
            return NULL;
    }
    //到这一步我们应该已经获取到了有效的文件路径，如果没有的话——终止流程。
    if(!QFileInfo(filepath).exists())// 检查文件是否存在
    {
        return NULL;
    }

    // 检查模型是否已加载（避免重复加载，直接创建新实例）
    for(unsigned int i = 0; i < ModelDataList.size(); i++)
    {
        if(ModelDataList[i]->GetFilePath() == filepath) //相同的文件路径
        {
            return ModelDataList[i]->AddInstance();//创建新实例
        }
    }
    // 加载新模型数据
    ModelData* pNewModel = new ModelData(this,bypassVisuals);

    bool success = pNewModel->LoadIn(filepath);// 加载模型文件
    if(!success) // 加载失败
    {
        delete pNewModel;
        return NULL;
    }

    //update registry // 更新最近工作目录
    settings.setValue("WorkingDir",QFileInfo(filepath).absolutePath());

    //add to the list   // 添加到模型数据列表
    ModelDataList.emplace_back(pNewModel);

    //make an Instance of the model!    // 创建模型实例
    B9ModelInstance* pNewInst = pNewModel->AddInstance();

//    if(ModelDataList.size()>1)
//            MakeOrder(pNewInst);
    //select it too
    // 选中新添加的实例
    SelectOnly(pNewInst);

    pWorldView->UpdateTick(); // 更新3D视图
    pWorldView->updateGL();// 刷新OpenGL渲染

    SaveScreenToImg(pNewInst); // 保存截图（推测函数）
    return pNewInst;
}
// 添加本地模型（从已有路径加载，逻辑类似AddModel）
B9ModelInstance* B9Layout::AddLocal(QString filepath)
{
    for(unsigned int i = 0; i < ModelDataList.size(); i++)// 检查模型是否已加载
    {
        if(ModelDataList[i]->GetFilePath() == filepath)
        {
            return ModelDataList[i]->AddInstance();// 创建新实例
        }
    }
    // 加载新模型数据
    ModelData* pNewModel = new ModelData(this,false);

    bool success = pNewModel->LoadIn(filepath);// 加载模型
    if(!success)
    {
        delete pNewModel;
        return NULL;
    }

    //update registry


    //add to the list   // 添加到模型数据列表
    ModelDataList.emplace_back(pNewModel);

    //make an Instance of the model!    // 创建实例并排列位置
    B9ModelInstance* pNewInst = pNewModel->AddInstance();

    MakeOrder(pNewInst);// 自动排列位置

    //select it too  // 选中新实例
    SelectOnly(pNewInst);
}
// 移除所有模型实例
void B9Layout::RemoveAllInstances()
{
    unsigned int m;
    unsigned int i;

    std::vector<B9ModelInstance*> allinstlist;
    // 收集所有实例
    for(m=0;m<this->ModelDataList.size();m++)
    {
        ModelDataList[m]->loadedcount = 0;//also reset the index counter for instances! // 重置实例计数器
        for(i=0;i<ModelDataList[m]->instList.size();i++)
        {
            allinstlist.emplace_back(ModelDataList[m]->instList[i]);
        }
    }
    // 释放所有实例
    for(i=0;i<allinstlist.size();i++)
    {
        delete allinstlist[i];
    }

    CleanModelData();   // 清理模型数据（移除无实例的模型）
}
// 清理模型数据（移除没有实例的模型数据）
void B9Layout::CleanModelData()
{
    unsigned int m;
    std::vector<ModelData*> templist;
    // 保留有实例的模型数据
    for(m=0;m<ModelDataList.size();m++)
    {
        if(ModelDataList[m]->instList.size() > 0)// 有实例
        {
            templist.emplace_back(ModelDataList[m]);
        }
        else// 无实例，释放
        {
            delete ModelDataList[m];
        }
    }
    ModelDataList.clear();
    if(templist.size()>0) ModelDataList = templist;// 更新模型数据列表
    ui.verticalScrollBar_type->setRange(0,5+ui.ModelList->count());// 更新滚动条范围
}
// 向模型列表添加项
void B9Layout::AddTagToModelList(QListWidgetItem* item)
{
    ui.ModelList->addItem(item);// 添加项到列表
    ui.verticalScrollBar_type->setRange(0,5+ui.ModelList->count());// 更新滚动条范围
}
// 根据列表项查找对应的模型实例
B9ModelInstance* B9Layout::FindInstance(QListWidgetItem* item)
{
    unsigned int d;
    unsigned int i;
    // 遍历所有模型数据和实例
    for(d=0;d<ModelDataList.size();d++)
    {
        for(i=0;i<ModelDataList[d]->instList.size();i++)
        {
            if(ModelDataList[d]->instList[i]->listItem == item)// 匹配列表项
            {
                return ModelDataList[d]->instList[i];
            }
        }
    }
    return NULL;// 未找到
}


//selection 选择相关：从列表刷新选择状态
void B9Layout::RefreshSelectionsFromList()
{
    int i;
    // 遍历所有列表项
    for(i=0;i<ui.ModelList->count();i++)
    {
        B9ModelInstance* inst = FindInstance(ui.ModelList->item(i));
        if(inst == NULL)
            return;
        // 根据列表项选择状态更新实例选择状态
        if(!ui.ModelList->item(i)->isSelected()&&ui.TabWidget->currentIndex()==0)
        {
            DeSelect(FindInstance(ui.ModelList->item(i))); // 取消选择
        }
        else if(ui.ModelList->item(i)->isSelected())
        {
            Select(FindInstance(ui.ModelList->item(i)));    // 选中
        }
    }
}
// 选中指定实例
void B9Layout::Select(B9ModelInstance* inst)
{
    //qDebug() << inst << "added to selection";
    inst->SetSelected(true); // 标记实例为选中
    UpdateInterface();  // 更新界面
}
// 取消选中指定实例
void B9Layout::DeSelect(B9ModelInstance* inst)
{
    //qDebug() << inst << "removed from selection";
    inst->SetSelected(false);// 标记实例为未选中
    UpdateInterface();  // 更新界面
}
// 只选中指定实例（取消其他所有选择）
void B9Layout::SelectOnly(B9ModelInstance* inst)
{
    DeSelectAll();  // 取消所有选择
    Select(inst);   // 选中当前实例
}
// 取消所有选择
void B9Layout::DeSelectAll()
{
    unsigned int m;
    unsigned int i;
    // 遍历所有实例并取消选择
    for(m=0;m<ModelDataList.size();m++)
    {
        for(i=0;i<ModelDataList[m]->instList.size();i++)
        {
            DeSelect(ModelDataList[m]->instList[i]);
        }
    }
}
// 设置选中实例的位置
void B9Layout::SetSelectionPos(double x, double y, double z, int axis)
{
    int i;
    // 遍历所有选中项
    for(i=0;i<ui.ModelList->selectedItems().size();i++)
    {
        B9ModelInstance* inst = FindInstance(ui.ModelList->selectedItems()[i]);
        // 根据轴参数设置位置（0:全轴，1:X轴，2:Y轴，3:Z轴）
        if(axis==0)
            inst->SetPos(QVector3D(x,y,z));
        else if(axis==1)
            inst->SetPos(QVector3D(x,inst->GetPos().y(),inst->GetPos().z()));
        else if(axis==2)
            inst->SetPos(QVector3D(inst->GetPos().x(),y,inst->GetPos().z()));
        else if(axis==3)
            inst->SetPos(QVector3D(inst->GetPos().x(),inst->GetPos().y(),z + inst->GetPos().z() - inst->GetMinBound().z()));
    }
}
// 设置选中实例的旋转
void B9Layout::SetSelectionRot(QVector3D newRot)
{
    int i;
    // 遍历所有选中项并设置旋转
    for(i=0;i<ui.ModelList->selectedItems().size();i++)
    {
        B9ModelInstance* inst = FindInstance(ui.ModelList->selectedItems()[i]);

        inst->SetRot(newRot);
    }
}
void B9Layout::SetSelectionScale(double x, double y, double z, int axis)
{
    int i;
    for(i=0;i<ui.ModelList->selectedItems().size();i++)
    {
        B9ModelInstance* inst = FindInstance(ui.ModelList->selectedItems()[i]);
        // 根据轴参数设置缩放（0:全轴，1:X轴，2:Y轴，3:Z轴）
        if(axis==0)
            inst->SetScale(QVector3D(x,y,z));
        else if(axis==1)
            inst->SetScale(QVector3D(x,inst->GetScale().y(),inst->GetScale().z()));
        else if(axis==2)
            inst->SetScale(QVector3D(inst->GetScale().x(),y,inst->GetScale().z()));
        else if(axis==3)
            inst->SetScale(QVector3D(inst->GetScale().x(),inst->GetScale().y(),z));
    }
}
// 设置选中实例的缩放
// 设置选中实例的翻转状态
void B9Layout::SetSelectionFlipped(bool flipped)
{
    unsigned int i;
    //把当前所有被选中的模型实例指针，一次性拷贝到一个局部变量 instList 里，方便后面循环使用，而不用每次都调函数重新拿。
    std::vector<B9ModelInstance*> instList = GetSelectedInstances();
    // 遍历所有选中实例并设置翻转状态
    for(i=0; i < instList.size(); i++)
    {
        instList[i]->SetFlipped(flipped);
    }
}
// 将模型移动到地面
void B9Layout::Translate_to_Floor()
{
    switch (print_type)// 根据打印类型设置Z轴中心位置
    {
    case 0://
        type_center_z = selfmodel.Radius;
        break;
    case 1:
        type_center_z = selfmodel.Radius;
        break;
    case 2:
        type_center_z = selfmodel.Radius;
        break;
    case 3:
        type_center_z = selfmodel.Radius;
        break;
    case 4:
        type_center_z = 0;
        break;
    case 5:
        type_center_z = selfmodel.Radius;
        break;
    }
    // 更新高度输入框显示
    ui.lineEdit_h->setText(QString::number(pWorldView->buildsizez-type_center_z,'f',3));
    // 设置模型位置
    selfmodel.SetposPoint(QVector3D(type_center_x,type_center_y,type_center_z));
}
// 将模型移动到中心
void B9Layout::Translate_to_Center()
{
    type_center_z = 0;// Z轴中心设为0
    ui.lineEdit_h->setText(QString::number(pWorldView->buildsizez-type_center_z,'f',3));// 更新高度显示
    selfmodel.SetposPoint(QVector3D(type_center_x,type_center_y,type_center_z));// 设置位置
}
// 将模型移动到顶部
void B9Layout::Translate_to_Top()// 把模型“顶”到平台最上层
{   //让模型几何中心下沉，使得最顶端正好位于平台底面（Z=0），从而“置顶”。
    switch (print_type)
    {
    case 0://
        type_center_z = -selfmodel.Radius;
        break;
    case 1:
        type_center_z = -selfmodel.Radius;
        break;
    case 2:
        type_center_z = -selfmodel.Radius;
        break;
    case 3:
        type_center_z = -selfmodel.Radius;
        break;
    case 4:
        type_center_z = 0;
        break;
    case 5:
        type_center_z = -selfmodel.Radius;
        break;
    }
    //把结果写到界面“高度”输入框，让用户一眼看出占用了多少空间。
    ui.lineEdit_h->setText(QString::number(pWorldView->buildsizez-type_center_z,'f',3));
    //把模型几何中心直接放到 (x, y, -半径)，整模型上移，实现“顶面贴平台”。
    selfmodel.SetposPoint(QVector3D(type_center_x,type_center_y,type_center_z));
}
//把选中模型“落”到平台
void B9Layout::DropSelectionToFloor()
{
    pWorldView->UpdateSelectedBounds();//先刷新一次包围盒，防止用户刚旋转/缩放，缓存还没更新。

    /*对每个选中的实例调 RestBottomToBuildSpace()：
    计算实例的 AABB 最小 Z 值，然后把模型整体平移，让 最小 Z = 0（平台表面）。
    → 用户肉眼看到：模型“啪”地掉到平台，底面紧贴，不留空隙。*/
    unsigned int i;
    for(i = 0; i < GetSelectedInstances().size(); i++)
    {
        GetSelectedInstances().at(i)->RestBottomToBuildSpace();
    }
    UpdateInterface();//刷新属性面板里的 Z 位置数值、高度统计 等，保证显示一致。
}
//选中模型“水平居中”
void B9Layout::DropSelectionToCenter()
{
    pWorldView->UpdateSelectedBounds();
    unsigned int i;
    for(i = 0; i < GetSelectedInstances().size(); i++)
    {
        GetSelectedInstances()[i]->Center();
    }
    UpdateInterface();
}
//让选中模型“头顶”紧贴平台底面
void B9Layout::DropSelectionToTop()
{
    pWorldView->UpdateSelectedBounds();
    unsigned int i;
    for(i = 0; i < GetSelectedInstances().size(); i++)
    {
        GetSelectedInstances()[i]->ResetTopToBuileSpace();
    }
    UpdateInterface();
}
//一键“回正”
void B9Layout::ResetSelectionRotation()
{
    unsigned int i;
    for(i = 0; i < GetSelectedInstances().size(); i++)
    {
        GetSelectedInstances()[i]->SetRot(QVector3D(0,0,0));//直接把实例的 欧拉角写回 0,0,0（与世界坐标系对齐）。

        GetSelectedInstances()[i]->UpdateBounds();
    }
    UpdateInterface();
}
//   获取当前选中的所有模型实例
void B9Layout::DuplicateSelection()
{
    unsigned int i;
    B9ModelInstance* inst;
    B9ModelInstance* newinst;
    B9ModelInstance* compareinst;
    B9SupportStructure* newSup;
    bool good = true;
    double x;
    double y;
    double xkeep;
    double ykeep;
    std::vector<B9ModelInstance*> sellist = GetSelectedInstances();
    for(i=0;i<sellist.size();i++)
    {
        inst = sellist[i];

        double xsize = inst->GetMaxBound().x() - inst->GetMinBound().x();
        double ysize = inst->GetMaxBound().y() - inst->GetMinBound().y();

        xkeep = 0;
        ykeep = 0;
        for(x = -project->GetBuildSpace().x()*0.5 + xsize/2; x <= project->GetBuildSpace().x()*0.5 - xsize/2; x += xsize + 1)
        {
            for(y = -project->GetBuildSpace().y()*0.5 + ysize/2; y <= project->GetBuildSpace().y()*0.5 - ysize/2; y += ysize + 1)
            {
                good = true;
                for(unsigned int d=0;d<ModelDataList.size();d++)
                {
                    for(unsigned int n=0;n<ModelDataList[d]->instList.size();n++)
                    {
                        compareinst = ModelDataList[d]->instList[n];

                        if(((x - xsize/2) < compareinst->GetMaxBound().x()) && ((x + xsize/2) > compareinst->GetMinBound().x()) && ((y - ysize/2) < compareinst->GetMaxBound().y()) && ((y + ysize/2) > compareinst->GetMinBound().y()))
                        {
                            good = false;
                        }
                    }
                }
                if(good)
                {
                    xkeep = x;
                    ykeep = y;
                }

            }
        }

        newinst = inst->pData->AddInstance();
        newinst->SetPos(QVector3D(xkeep,ykeep,inst->GetPos().z()));
        newinst->SetRot(inst->GetRot());
        newinst->SetScale(inst->GetScale());
        newinst->SetFlipped(inst->GetFlipped());
        newinst->SetBounds(inst->GetMaxBound() + (newinst->GetPos() - inst->GetPos()),inst->GetMinBound() + (newinst->GetPos() - inst->GetPos()));
    }
}

//Upper level del action branching  不管用户按 Delete 键、点菜单“删除”还是工具栏垃圾桶，都走到这里。
void B9Layout::DeleteSelection()//delete whatever is selected - support or instance..
{
     DeleteSelectedInstances();
}
/*删除选定的模型*/
void B9Layout::DeleteSelectedInstances()
{ 
	if(SupportModeInst())
        return;
    //如果当前正在支撑编辑模式，禁止删模型（防止误删把支撑一起带走）。
    unsigned int i;
    std::vector<B9ModelInstance*> list = GetSelectedInstances();
    //快照当前选中的实例指针，避免遍历时列表被改。
    for(i=0;i < list.size();i++)
    {
		if(list[i]!=NULL)delete list[i];
    }
    //cleanup any unnessecary modeldata
    CleanModelData();
    UpdateInterface();//刷新模型列表、属性面板、工具栏按钮状态
}

//Support Mode/////////////////////////////////支撑模式下调色（废函数）
void B9Layout::SetTriColor(bool s)
{
    if (!SupportModeInst()==NULL)//？
    {
        B9ModelInstance* Inst=SupportModeInst();
        {
            Inst->pData->m_supportAngle = 45;
            Inst->SetInSupportMode(s); //更新显示列表
        }
    }
}
//进入/退出支撑编辑模式
void B9Layout::SetSupportMode(bool tog)
{
    //进入分支 (tog == true 且当前不在支撑模式)
    if(tog && (currInstanceInSupportMode == NULL))//go into support mode
    {
        qDebug() << "Entering Support Mode";
        //make sure weve selected somthing
        if(!GetSelectedInstances().size())//必须且只能选中 1 个模型
            return;

        ui.TabWidget->blockSignals(true);//强制切换到“支撑”页签（索引 1），让用户看到支撑参数面板
        ui.TabWidget->setCurrentIndex(1);
        ui.TabWidget->blockSignals(false);

        //we can assume weve selected something...
        currInstanceInSupportMode = GetSelectedInstances()[0];
        //全局指针保存当前正在编辑的宿主实例；后续所有支撑操作都针对它。

        //实例内部标志，告诉渲染器：三角面片要按角度着色（可拾取）。
        currInstanceInSupportMode->isInSupportMode=true;
        //bake the instance in a manner similar to slice preparation but without support baking!
        currInstanceInSupportMode->BakeGeometry(); //更新三角面片数据

        currInstanceInSupportMode->SortBakedTriangles("x"); //按z轴高度重排三角面片顺序
        currInstanceInSupportMode->AllocateTriContainersX(0.1); //初始化容器设置
        currInstanceInSupportMode->FillTriContainersX(); //添加三角面片到容器
        //把整个模型沿 X 轴切成 0.1 mm 宽的“桶”， 每个桶记录落在该区间内的三角索引，鼠标拾取时只需查少数桶，O(1) 级别

        currInstanceInSupportMode->FormTriPickDispLists(); //生成三角面片选择显示列表

        oldTool = pWorldView->GetTool();//保存旧工具（例如 MODELMOVE），然后切换到 SUPPORTADD 工具：
        //鼠标变成“十字 + 加号”，后续点击模型表面 = 在该面生成支撑。

        pWorldView->SetTool(SUPPORTADD);
    }
    else if(!tog && (currInstanceInSupportMode != NULL))//退出分支 (tog == false 且当前在支撑模式)
    {
        qDebug() << "Exiting Support Mode";
        if(currInstanceInSupportMode != NULL)
        {           
			currInstanceInSupportMode->isInSupportMode = false;
            SetTriColor(false);//关闭彩色三角面标志，渲染恢复灰度。

            currInstanceInSupportMode->FreeTriPickDispLists();
            currInstanceInSupportMode->FreeTriContainers();//释放 OpenGL 显示列表 和 空间哈希桶内存，防止泄漏。
            currInstanceInSupportMode->UnBakeGeometry();//删除 baked 三角网，内存回到“只用 GPU VBO”状态。

            currInstanceInSupportMode = NULL;//清空全局指针，标志“已退出支撑模式”。
        }
        SetTool(oldTool);//恢复进入前的工具（例如 MODELMOVE），鼠标光标立刻变回箭头。
    }
    UpdateInterface();
}
//直接返回成员变量 currInstanceInSupportMode（当前正在编辑支撑的宿主实例）。
/*调用场景：
支撑生成器想知道“我在给谁加支撑”；
UI 想判断“现在是不是在支撑模式”。*/
B9ModelInstance* B9Layout::SupportModeInst()
{
    return currInstanceInSupportMode;
}
//切片线程取消标志
void B9Layout::CancelSlicing()
{
    cancelslicing = true;
}
//另存为stl文件
void B9Layout::DlgExportToSTL()
{
    if(print_type==-1)//print_type == -1 表示还没选择任何形状模板，直接返回，防止导出空文件。
        return;

    /*弹出跨平台保存对话框，默认文件名 = 工程名 + .stl，默认目录 = 上次工作路径。
    用户输入名字后点“保存”，返回绝对路径；点“取消”返回空串。*/
    QString filename;
    QSettings settings;
    filename = CROSS_OS_GetSaveFileName(this, tr("Export To STL"),
                                        settings.value("WorkingDir").toString() + "/" + ProjectData()->GetFileName(),
                                        tr("stl (*.stl)"));

    if(filename.isEmpty())//用户取消 → 直接退出，不写文件。
        return;
    /*路由判断：
    0~5 → 走内置几何模板（球、圆柱、立方体…）的 selfmodel.ExportToSTL()，实时三角化后写入。
    >5 → 走用户导入的任意 STL 的 ExportToSTL()，直接把已加载的三角网写盘，不再重新布尔运算。*/
    bool result=false;
    if(print_type>=0 && print_type<=5)
        result = selfmodel.ExportToSTL(filename);
    else if(print_type>5)
        result = ExportToSTL(filename);

    if(!result)//如果导出失败（磁盘只读、路径非法、三角网为空），弹警告框，用户点“确定”关闭。
    {
        QMessageBox msgBox;
        msgBox.setIcon(QMessageBox::Warning);
        msgBox.setText(tr("Can not generated stl file!")); //无法保存已排版的stl文件
        msgBox.exec();
    }
}

//导出切片的stl文件 exporting  自动导出到切片目录
void B9Layout::PromptExportToSTL()
{
    QString filename;
    filename = CROSS_OS_GetDirectoryFromLocationTag("SLICER_DIR")+"/print.stl";//硬编码路径：直接写到 “切片输出目录”
    //同 DlgExportToSTL() 的路由逻辑，只是目标文件固定
    bool result=false;

    QString slicerDir = CROSS_OS_GetDirectoryFromLocationTag("SLICER_DIR");
    QDir dir(slicerDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    qDebug().noquote() << "[STL_EXPORT] SLICER_DIR=" << slicerDir;
    qDebug().noquote() << "[STL_EXPORT] target=" << filename;

    //优先：如果场景里有实例（导入 STL 通常在 GetAllInstances 里），就直接导出所有实例
    if (GetAllInstances().size() > 0)
    {
        result = ExportToSTL(filename);
        QFileInfo fi2(filename);
        qDebug() << "[STL_EXPORT_AFTER]" << filename
                 << "result=" << result
                 << "exists=" << fi2.exists()
                 << "size=" << fi2.size();

    }
    else if (print_type >= 0 && print_type <= 5)
    {
        // 内置几何模板
        result = selfmodel.ExportToSTL(filename);
    }
    else
    {
        // 什么都没有
        result = false;
        QFile::remove(filename);          // 删除旧的 print.stl，避免残留空文件干扰
        QDir().mkpath(QFileInfo(filename).absolutePath()); // 确保目录存在

    }

    if(!result)
    {
        QMessageBox msgBox;
        msgBox.setIcon(QMessageBox::Warning);
        msgBox.setText(tr("Can not generated stl file!")); //无法保存已排版的stl文件
        msgBox.exec();
    }

    qDebug() << "[STL_EXPORT] instance count =" << GetAllInstances().size() << " print_type =" << print_type;

}
/*保存操作*/
//把当前所有实例（含支撑）写成二进制 STL
bool B9Layout::ExportToSTL(QString filename)
{
    unsigned int i;
    unsigned long int t;
    B9ModelInstance* pInst = NULL;
    Triangle3D* pTri = NULL;
    bool fileOpened;
    B9ModelWriter exporter(filename, fileOpened);
    //B9ModelWriter 是项目自封装的 STL 写入器（支持二进制/ASCII）
    if(!fileOpened)//磁盘打不开（只读、路径非法）立即返回 false，上层会弹警告框。
        return false;

    //SetSupportMode(false);
    for(i = 0; i < GetAllInstances().size(); i++)//遍历所有模型实例
    {
        pInst = GetAllInstances().at(i);
        /*只有非支撑模式的实例才重新 BakeGeometry(true)：
        → 把当前变换后的世界坐标三角网复制到 CPU 内存 triList。
        → true 表示强制重新 bake，防止缓存过期。*/
        if(!pInst->isInSupportMode)
            pInst->BakeGeometry(true);//更新三角面片信息


        /*逐三角写入 STL：
        WriteNextTri 内部 = 写 3 个顶点 (float*9) + 法线 (float*3) + 属性字 (2 byte)。
        每 20% 三角发一次 progressadd1()，进度条 +1，用户看到进度条往前走。*/
		unsigned int numtri = pInst->triList.size();
		unsigned int progress_b = numtri / 5;
        for(t = 0; t < numtri; t++)
        {
			if (t % progress_b == 0 && loadbar != NULL)
				emit progressadd1();
            pTri = pInst->triList[t];
            exporter.WriteNextTri(pTri);     
        }
        if(!pInst->isInSupportMode)//写完立即 UnBakeGeometry()：释放 CPU 侧三角网内存，防止峰值内存膨胀
            pInst->UnBakeGeometry();
    }
    /*Finalize() 做两件事：
    回写 STL 文件头（84 字节：80 字节注释 + 4 字节三角数）。
    fclose() 文件。
    返回 true 表示磁盘写入完成，上层不再弹警告。*/
    exporter.Finalize();
    return true;
}

//////////////////////////////////////////////////////
//Private
//////////////////////////////////////////////////////


///////////////////////////////////////////////////
//Events
///////////////////////////////////////////////////
/*快键*/
void B9Layout::keyPressEvent(QKeyEvent * event )
{
    switch(event->key())
    {
    case Qt::Key_1:
        if(ui.TabWidget->currentIndex()==0)SetToolModelSelect();    //选择模式
        break;
    case Qt::Key_2:
        if(ui.TabWidget->currentIndex()==0)SetToolModelMove();     //移动模式
        break;
    case Qt::Key_3:
        if(ui.TabWidget->currentIndex()==0)SetToolModelSpin();       //出现旋转操纵器
        break;
    case Qt::Key_4:
        if(ui.TabWidget->currentIndex()==0)SetToolModelOrientate();  //旋转模式
        break;
    case Qt::Key_5:
        if(ui.TabWidget->currentIndex()==0)DropSelectionToFloor(); //放置到平台
        break;
    case Qt::Key_Escape://强制跳回模型页，支撑页被关掉
        OnChangeTab(0);//
        break;
   case Qt::Key_Q:
        OnChangeTab(1); //切换到支撑模式下，如果已选模型
        break;
    }

    pWorldView->keyPressEvent(event);   //把事件继续下放给 3D 视图，让操纵器也能收到键（例如 Shift 锁轴）。
}
//快捷键释放
void B9Layout::keyReleaseEvent(QKeyEvent * event )
{
    switch(event->key())
    {
    case Qt::Key_S:
        break;
    case Qt::Key_A:
        break;
    case  Qt::Key_V:
        break;
    }
    pWorldView->keyReleaseEvent(event);
}
//鼠标事件转发
void B9Layout::mousePressEvent(QMouseEvent *event)
{
    /*自己不处理，直接把按压坐标给 3D 视图；视图里会根据当前工具做：拾取、拖动、旋转操纵器。
    accept() 告诉 Qt 事件已处理，不再向上冒泡。*/
    pWorldView->mousePressEvent(event);
    event->accept();
}
void B9Layout::mouseReleaseEvent(QMouseEvent *event)
{
    pWorldView->mouseReleaseEvent(event);
    event->accept();
}
//隐藏/显示事件
void B9Layout::hideEvent(QHideEvent *event)
{
    emit eventHiding();//发射自定义信号，让主窗口可以保存布局状态或暂停后台任务。
    pWorldView->pDrawTimer->stop();//停止 OpenGL 绘制定时器（通常 16 ms 周期），释放 GPU 占用
    event->accept();
}
//重新启动绘制定时器，3D 视图立即开始刷新（60 FPS）
void B9Layout::showEvent(QShowEvent *event)
{
    pWorldView->pDrawTimer->start();
    showMaximized();//强制最大化窗口（仅对独立子窗口有效），确保 3D 区域最大。
    event->accept();
}
/*版本*/
void B9Layout::VersionAbout()
{
    about_dialog->getVersion();
    about_dialog->getPublishDate();
    about_dialog->show(); //从 资源文件/qrc 或 编译宏 里读取版本号、发布日期，写入对话框的 QLabel。
}
/*退出事件*/
//主窗口关闭时的“保存”三选一
void B9Layout::closeEvent ( QCloseEvent * event )
{
    //when we close the window - we want to make a new project.
    //because we might open the window again and we want a fresh start.
    int ret;
    if(project->IsDirtied()&& ui.ModelList->count() > 0)//只有工程被修改过且列表里还有模型才询问；空工程直接退出。
    {
        QMessageBox msgBox;
        msgBox.setText(tr("Save current project?"));//是否保存当前工程？
        msgBox.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        msgBox.setDefaultButton(QMessageBox::Save);
        msgBox.button(QMessageBox::Save)->setText(tr("Save"));//保存
        msgBox.button(QMessageBox::Discard)->setText(tr("Discad"));//忽略
        msgBox.button(QMessageBox::Cancel)->setText(tr("Cancel"));//取消
        ret = msgBox.exec();//模态弹窗；用户必须三选一才能继续。
        switch (ret)
        {
        case QMessageBox::Save:
            SaveAs();
            break;
        case QMessageBox::Discard:
            //nothing
            break;
        case QMessageBox::Cancel:
            event->ignore();
            return;
            break;
        default:
            break;
        }
    }
    qApp->quit();//整个进程退出；所有窗口关闭，返回码 0。

}

//转到切片配置窗口
void B9Layout::SliceTab()
{

}

/* 处理  */
void B9Layout::Engine_calculation()
{	 
    isBusy = true;
    pWorldView->pDrawTimer->stop();
    setMouseTracking(false);
    QApplication::processEvents();//置忙标志 → 光标变等待；停掉 OpenGL 定时器省 GPU；先处理完所有未处理事件（让进度条立刻出现）。

    CurrentState = SLICEMODE;
    loadbar->setValue(0);
    loadbar->useCancelButton(false);
    loadbar->show();
    loadbar->setDescription(tr("Slicing..."));//进入“切片状态”，进度条 0%，禁用取消按钮（当前版本不允许中断），标题写“Slicing…”。


    QString path = CROSS_OS_GetDirectoryFromLocationTag("SLICER_DIR");
    QDir dir(path);
    if (!dir.exists())
    {
        dir.mkpath(".");
    }


    QString stlPath = path + "/print.stl";
    QString gcodePath = path + "/out.gcode";

    // 删旧文件，避免读到上一次的
    QFile::remove(stlPath);
    QFile::remove(gcodePath);

    PromptExportToSTL();//保存stl文件





    //QString stlPath = path + "/print.stl";
    qDebug().noquote() << "[Slice] SLICER_DIR =" << path;
    qDebug().noquote() << "[Slice] Expect STL =" << stlPath;

    QFileInfo fi(stlPath);
    qDebug() << "[STL]"
             << stlPath
             << "exists=" << fi.exists()
             << "size=" << fi.size();

    if (!QFileInfo::exists(stlPath) || QFileInfo(stlPath).size() == 0)
    {
        QMessageBox::warning(this, tr("Export STL failed"),
                             tr("STL not found or empty:\n%1\n\nSLICER_DIR:\n%2")
                             .arg(stlPath).arg(path));

        // 关键：恢复界面状态，否则会卡死
        loadbar->close();
        CurrentState = FREEMODE;
        isBusy = false;
        pWorldView->pDrawTimer->start(pWorldView->deltaTime);
        setMouseTracking(true);

        return;
    }

    //QString path = CROSS_OS_GetDirectoryFromLocationTag("SLICER_DIR");
    //QString stlPath = path + "/print.stl";
    //QString gcodePath = path + "/out.gcode";
    QFile::remove(gcodePath);   // 删除旧的 out.gcode，避免误读旧结果


    // 读取 UI 层高（mm）
    bool ok = false;
    double layerH = ui.lineEditLayerwidth->text().trimmed().toDouble(&ok);
    qDebug().noquote() << "[UI] lineEditLayerwidth =" << ui.lineEditLayerwidth->text()
                       << "parsed layerH =" << layerH;


    if (!ok || layerH <= 0.0) layerH = 0.2; // 默认 0.2mm（你也可以改成 1.0）

    //QString Date2dFilename=CROSS_OS_GetDirectoryFromLocationTag("SLICER_DIR")+"/input.2d";//把平台尺寸、层高、材料参数写成自定义 input.2d INI 格式，供 CuraEngine 读。
    //Save2DPrintData(Date2dFilename); //保存输入文件

    /*读取配置文件*/
    QSettings psetting("./Config/current"+CONFIG_TYPE, QSettings::IniFormat);
    psetting.beginGroup("slice");
    psetting.endGroup();//占位：未来可在这里读取“支撑角度、填充密度”等高级参数，目前只打开立即关闭。

    QString isCover ="isCover="+QString::number(ui.radioButton_cover->isChecked()?1:0);



    // 1) CuraEngine.exe 路径（先写死为你当前可运行的版本，后面再做配置化）
    QString keyboard_Program = R"(D:\work\CuraEngine\build\Release\CuraEngine.exe)";

    // 2) definitions json
    QString defJson = R"(D:\work\CURA\Cura\resources\definitions\fdmprinter.def.json)";

    // 3) 拼命令：slice -j defJson -l stl -o gcode -s layer_height=...
    QStringList arguments;
    arguments << "slice"
              << "-p"
              << "-j" << defJson

              // 全局设置：一定要放在 -l 之前
              << "-s" << QString("layer_height=%1").arg(layerH, 0, 'f', 3)
              << "-s" << QString("layer_height_0=%1").arg(layerH, 0, 'f', 3)

              // 其它你想全局生效的也放这里
              << "-s" << "center_object=true"
              << "-s" << "meshfix_keep_open_polygons=false"
              << "-s" << "machine_width=220"
              << "-s" << "machine_depth=220"
              << "-s" << "machine_height=250"

              << "-s" << "wall_line_count=2"
              << "-s" << "top_layers=4"
              << "-s" << "bottom_layers=4"
              << "-s" << "infill_sparse_density=20"
              << "-s" << "flooring_layer_count=0"
              << "-s" << "roofing_layer_count=0"

              // 最后再加载模型、指定输出
              << "-l" << stlPath
              << "-o" << gcodePath;



    //启动外部 CuraEngine 进程，标准输出/错误合并，工作目录 = 切片目录，异步启动（不阻塞 GUI）。
    keyboard_Process->setProcessChannelMode(QProcess::MergedChannels);/*不然收不到*/
    keyboard_Process->setWorkingDirectory(path);
    keyboard_Process->start(keyboard_Program, arguments);

    qDebug().noquote() << "[CuraEngine CMD]" << keyboard_Program << arguments.join(" ");


}

//拷贝文件：  万能文件拷贝函数
bool B9Layout::copyFileToPath(QString sourceDir, QString toDir, bool coverFileIfExist)
{
	toDir.replace("\\", "/");
    if (sourceDir == toDir) //路径统一用 正斜杠；源目标相同直接返回成功。
	{
		return true;
	}
    if (!QFile::exists(sourceDir))//源文件不存在立即失败。
	{
		return false;
	}
	QDir *createfile = new QDir;
	bool exist = createfile->exists(toDir);
	if (exist) 
	{
		if (coverFileIfExist) 
		{
			createfile->remove(toDir);
		}
    }//end if  //目标已存在且允许覆盖 → 先删除旧文件；否则返回失败。

    if (!QFile::copy(sourceDir, toDir))//把源目录/文件完整拷到目标路径，拷不成返回 false，拷成了返回 true。”
	{
		return false;
	}
	return true;
}

//保存排版文件，下一步，进入支撑
void B9Layout::on_savelayout_clicked()      
{
    //弹出 原生保存对话框，默认过滤器 *.stl；用户可改路径。
    QString filename = QFileDialog::getSaveFileName(this, tr("Save"),".", tr("STL (*.stl)"));//保存
    //    pWorldView->GcodeTest(file);
    //    QString filename;
    //    filename = "./print.stl";
    QMessageBox msgBox;
    msgBox.setText(tr("Save current layout")); //保存排版文件.
    msgBox.setInformativeText(tr("Save? if saved,current model's position will not be changed!"));
	//确定保存排版文件？保存后，模型相对位置将无法再更改！
    //警告用户：保存后模型相对位置将锁定，无法再移动（业务规则）。
    msgBox.setStandardButtons(QMessageBox::Save | QMessageBox::Cancel);
    msgBox.setDefaultButton(QMessageBox::Save);
    int ret = msgBox.exec();
    switch(ret)
    {
    case QMessageBox::Save:

        if(filename.isEmpty())//路径空就直接退出，避免后面 ExportToSTL("") 崩。
            return;

        if(ExportToSTL(filename))
        {
//            QMessageBox msgBox;
//            msgBox.setText(tr("Save finished !")); //保存成功！
//            msgBox.exec();
        }
        else
        {
            QMessageBox msgBox;
            msgBox.setIcon(QMessageBox::Warning);
            msgBox.setText(tr("Can't save current project to stl")); //无法保存已排版的stl文件
            msgBox.exec();
        }
        RemoveAllInstances();//清空场景 → 把刚才用户保存的 STL 当成固定底板重新载入，位置无法再编辑（实现“锁定”逻辑）。
        AddLocal("./print.stl");
        //AddModel("./print.stl");
        break;
    case QMessageBox::Cancel:
        // Cancel was clicked
        break;
    default:
        // should never be reached
        break;
    }
}

//模型透明度
void B9Layout::on_horizontalSlider_sliderMoved(int position)
{
    model_apha = position/ 100.0;
    pWorldView->model_apha = model_apha;//把 0–100 整数映射到 0.0–1.0 浮点，立即生效；下一帧 OpenGL 着色器就用新 alpha 做混合。
    QSettings* psetting = new QSettings("./config/current"+CONFIG_TYPE,QSettings::IniFormat);
    psetting->beginGroup("slice");
    psetting->setValue("model_apha",position);//实时持久化：滑块一松手就写 INI，下次启动软件记住透明度。


    psetting->endGroup();
}

//切换设备
void B9Layout::on_machinetype_currentIndexChanged(const QString &arg1)
{   
	/*打开对应机器型号文件*/
    /*根据下拉框文字（如 "B9-Edge"）动态加载对应 ini 文件；
    读取 X/Y/Z 平台尺寸、材料列表等。*/
    QSettings* machinesetting = new QSettings("./config/" + arg1 + CONFIG_TYPE, QSettings::IniFormat);
	machinesetting->beginGroup("buildsize");
        float x = machinesetting->value("buildsize_x").toFloat();
        float y = machinesetting->value("buildsize_y").toFloat();
        float z = machinesetting->value("buildsize_z").toFloat();
	machinesetting->endGroup();

	machinesetting->beginGroup("materialtype");
	QStringList a = machinesetting->allKeys();
    machinesetting->endGroup();

    //立即重置平台尺寸 → 3D 视图里的 灰色平台网格、边界框、背景标尺瞬间变大/变小。
    project->SetBuildSpaceSize(QVector3D(x,y,z)); /*设置平台尺寸*/
	pWorldView->SetBuildSize(ProjectData()->GetBuildSpace());/*更新显示*/

    QSettings* psetting = new QSettings("./config/current"+CONFIG_TYPE, QSettings::IniFormat);
	psetting->beginGroup("slice"); //设置当前
        psetting->setValue("current_dev",arg1);//把当前选中的机器名写回 current.ini，下次启动默认选中该机型。
    psetting->endGroup();
}

//镜像
void B9Layout::on_checkBox_Flip_clicked(bool checked)
{
    SetSelectionFlipped(checked);
}

void B9Layout::Exit()
{
    QFile::remove(CROSS_OS_GetDirectoryFromLocationTag("SLICER_DIR") + "/print.stl");//主动清理上次切片留下的 print.stl，防止下次误用旧数据。
    if(keyboard_Process)//如果 CuraEngine 子进程还在跑，强制终止并释放对象；避免僵尸进程
    {
      keyboard_Process->close();
      delete keyboard_Process;
      keyboard_Process = NULL;
    }
    this->close();//触发主窗口 closeEvent → 走“保存三选一”逻辑 → 最终 qApp->quit()。
}

//切换至英文界面
void B9Layout::on_actionE_2_triggered()
{
    QSettings* psetting = new QSettings("./config/current"+CONFIG_TYPE,QSettings::IniFormat);
    psetting->beginGroup("slice");
    psetting->setValue("language","en");
    psetting->endGroup();

    ui.actionE_2->setChecked(true);
    ui.actionChinese->setChecked(false);

    QTranslator *m_ens = new QTranslator();
    m_ens->load(":/Language/c_en.qm");
    qApp->installTranslator(m_ens);
    ui.retranslateUi(this);
    about_dialog->setLanguage();
}
//切换至中文界面
void B9Layout::on_actionChinese_triggered()
{
    QSettings* psetting = new QSettings("./config/current"+CONFIG_TYPE,QSettings::IniFormat);
    psetting->beginGroup("slice");
    psetting->setValue("language","zh");
    psetting->endGroup();

    ui.actionE_2->setChecked(false);
    ui.actionChinese->setChecked(true);

    QTranslator *m_ens = new QTranslator();
    m_ens->load(":/Language/c_zh.qm");
    qApp->installTranslator(m_ens);

    ui.retranslateUi(this);
    about_dialog->setLanguage();
}
//打开帮助页面
void B9Layout::on_actionHelp_triggered()
{

}

/*外部程序调用当前状态*/
 void B9Layout::processState(QProcess::ProcessState state)
 {
     switch(state)
     {
     case QProcess::NotRunning:     //  子进程完全退出（正常或崩溃都算）
         if(CurrentState != FREEMODE)//  只有正在切片时才清理垃圾
         {
             //QMessageBox::information(0,"NotRunning","NotRunning");

             QFile::remove(CROSS_OS_GetDirectoryFromLocationTag("SLICER_DIR") + "/temp.stl");
             QFile::remove(QCoreApplication::applicationDirPath() + "/Richopto3D/print.stl");
             // ↑ 删掉上次切片遗留的临时 STL，防止下次误用
         }
         break;
     case QProcess::Starting:// ← 子进程刚调用 start（），尚未 exec
         //QMessageBox::information(0,"Starting","Starting");
         break;
     case QProcess::Running:// ← 子进程已进入 exec 阶段，正在跑
         //QMessageBox::information(0,"Running","Running");
         break;
     }
 }
/*外部程序调用问题*/
 void B9Layout::processError(QProcess::ProcessError error)
 {
     switch(error)
     {
      case QProcess::FailedToStart:
        //QMessageBox::information(0,"FailedToStart","FailedToStart");
        break;
      case QProcess::Crashed:
        //QMessageBox::information(0,"Crashed","Crashed");
        break;
      case QProcess::Timedout:
        //QMessageBox::information(0,"FailedToStart","FailedToStart");
        break;
      case QProcess::WriteError:
        //QMessageBox::information(0,"Timedout","Timedout");
        break;
      case QProcess::ReadError:
        //QMessageBox::information(0,"ReadError","ReadError");
        break;
      case QProcess::UnknownError:
        //QMessageBox::information(0,"UnknownError","UnknownError");
        break;
      default:
       // QMessageBox::information(0,"default","default");
        break;
     }
 }
//引擎退出
 void B9Layout::processFinished(int exitcode, QProcess::ExitStatus state)
 {
     // 人为延迟 1 秒，让用户能看到进度条走到 100%
     QElapsedTimer t;
     t.start();
     while(t.elapsed() < 1000)
         QCoreApplication::processEvents();

     switch (state)
     {
     case QProcess::NormalExit: // 外部切片进程正常结束
     {
         if (CurrentState == SLICEMODE)
         {
             // 1. 基础状态恢复
             loadbar->setValue(100);
             loadbar->close();
             CurrentState = FREEMODE;
             isBusy = false;
             pWorldView->pDrawTimer->start(pWorldView->deltaTime);
             setMouseTracking(true);

             // 2. 获取 Gcode 路径
             QString path = CROSS_OS_GetDirectoryFromLocationTag("SLICER_DIR");
             QString gcodePath = path + "/out.gcode";

             // 3. 开始解析 Gcode 数据
             // 这里的 BuildGcodeLayerZ 解析层高度，用于设置进度条范围
             if (BuildGcodeLayerZ(gcodePath))
             {
                 // 解析具体的线条数据用于渲染
                 QVector<WorldView::GcodeLayerLines> layers;
                 if (BuildGcodePreviewLayers(gcodePath, layers))
                 {
                     // === 数据解析成功，开始切换界面 ===

                     // A. 将数据传给视图
                     pWorldView->SetGcodePreviewData(layers);

                     // B. 设置进度条范围
                     int maxLayerIndex = gcodeLayerZ.size() - 1;
                     ui.horizontalSlider_layer->setMinimum(0);
                     ui.horizontalSlider_layer->setMaximum(maxLayerIndex);

                     // 默认显示全部层（滑块在最右边），这样用户一眼能看到切片结果
                     ui.horizontalSlider_layer->setValue(maxLayerIndex);
                     ui.horizontalSlider_layer->setVisible(true); // 显示进度条

                     // 【新增】显示并更新层数标签
                     ui.label_LAYER_COUNT->setVisible(true);
                     ui.label_LAYER_COUNT->setText(QString("%1/%2").arg(maxLayerIndex).arg(maxLayerIndex));

                     // C. 切换按钮文本为“还原”
                     ui.pushButtonslice->setText(tr("还原"));

                     // D. 视图渲染切换：隐藏原始STL，显示橙色Gcode
                     pWorldView->SetRenderInstances(false);     // 隐藏 STL
                     pWorldView->SetEnableGcodePreview(true);   // 显示 Gcode

                     // E. 立即刷新一次视图，确保显示正确
                     // 调用你之前写的滑块改变槽函数，参数 true 表示累积显示
                     pWorldView->SetGcodePreviewLayer(maxLayerIndex, true);

                     // 更新 Label (如果有的话)
                     ui.label_LAYER_COUNT->setText(QString("0/%1").arg(maxLayerIndex));
                 }
                 else
                 {
                     qDebug() << "[GCODE] Failed to parse preview lines:" << gcodePath;
                 }
             }
             else
             {
                 // 解析失败的处理（文件不存在或太小）
                 qDebug() << "[GCODE] Failed to parse layer Z info:" << gcodePath;

                 QFileInfo gi(gcodePath);
                 if (!gi.exists() || gi.size() < 2000)
                 {
                     QFile f(gcodePath);
                     if (f.open(QIODevice::ReadOnly | QIODevice::Text))
                     {
                         QString txt = QString::fromUtf8(f.readAll());
                         qDebug().noquote() << "[GCODE_CONTENT]\n" << txt;
                     }
                 }
             }

             // 提示完成
             QMessageBox::information(this, tr("Slice done"), tr("G-code generated:\n%1").arg(gcodePath));
         }
     }
     break;

     case QProcess::CrashExit: // 外部切片进程崩溃退出
     {
         keyboard_Process->close();
         loadbar->setValue(100);
         loadbar->close();

         CurrentState = FREEMODE;
         isBusy = false;
         pWorldView->pDrawTimer->start(pWorldView->deltaTime);
         setMouseTracking(true);

         QMessageBox::warning(this, tr("Error"), tr("Slicing Engine Crashed!"));
     }
     break;
     }
 }






/*读取外部程序的标准输出*/
void B9Layout::readoutput()//总结：把 CuraEngine 打印到控制台的数字抠出来，当进度条用
{
 //   QApplication::processEvents();
    if (!keyboard_Process)
        return;
    QString temp = QString::fromLocal8Bit(keyboard_Process->readAll());// ← 一次性把子进程此刻**标准输出+标准错误**全部读空
    //   fromLocal8Bit → 保证中文路径/日志不乱码
    qDebug().noquote() << "[CuraEngine]" << temp;

    // 从输出里抓 0~100 的进度数字（避免整段 toInt 失败）
    QRegularExpression re(R"((\b\d{1,3}\b))");
    auto it = re.globalMatch(temp);

    int last = -1;
    while (it.hasNext())
    {
        auto m = it.next();
        int v = m.captured(1).toInt();
        if (v >= 0 && v <= 100) last = v;
    }

    if (last >= 0 && last <= 100 && loadbar->GetValue() < last)
        loadbar->setValue(last);


}

/*读取文件，并生成三维*/
void  B9Layout::ReadfromFile(int pencent)
{
    QString path = CROSS_OS_GetDirectoryFromLocationTag("SLICER_DIR").toUtf8();
    path = path + "/result.txt";

    FILE* f = fopen(path.toLocal8Bit().data(), "rt");//打开引擎生成的 result.txt（自定义文本格式），里面按层记录多边形。
	if (f == NULL)
	{
		QMessageBox::critical(NULL, tr("ERROR"),tr( " Support File Has Lost!!!"));
		return;
	}


    OPS.data3D.clear();//清空原有 3D 数据

    char buffers[1024];//存储每次读取的文件行内容，缓冲区大小 1024 字节；
    int type=-1;//标记当前解析的 3D 部件类型（初始值 - 1 表示未初始化）；
    int vectnum=0;//记录当前多边形需要读取的顶点数量；
    int num;//临时存储从文件中读取的数值（如顶点数）；
    PrintData3DPart tempPrintData3DPart;//临时存储单个 3D 部件的所有数据（包含类型、顶点集合等）；
    QList<QVector3D> tempPoly;//临时存储单个多边形的所有顶点（QVector3D 表示三维坐标）。

    //循环读取文件：fgets逐行读取文件内容到buffers，直到文件末尾，每次读取最多sizeof(buffers)
    while (fgets(buffers, sizeof(buffers), f))
	{
        QApplication::processEvents();//处理 Qt 事件循环：在文件读取循环中调用该函数，确保 UI 界面不会卡死

        if(buffers[0]=='T'||sscanf(buffers,"T%d",&type) == 1)//匹配以T开头的行（格式如T1/T2），sscanf(buffers,"T%d",&type)从行中提取数字赋值给type
        {
            tempPrintData3DPart.type = type;
            continue;//跳过当前行后续解析，进入下一行读取。
        }
        else if(buffers[0]=='E'||strcmp(buffers, "E") == 0)//匹配以E开头或整行是E的行（表示一个 3D 部件解析完成）；
        {
            OPS.data3D.push_back(tempPrintData3DPart);//将临时部件对象tempPrintData3DPart添加到全局 3D 数据容器OPS.data3D；
            tempPrintData3DPart.part3D.clear();//清空临时部件的顶点集合part3D，准备解析下一个部件；
            continue;
        }
        else if(sscanf(buffers,"P%d",&num) == 1)//解析 “多边形顶点数” 行, 匹配格式如P3/P4的行（P后接数字表示当前多边形的顶点数量）；
        {
            tempPoly.clear();//清空临时多边形顶点列表tempPoly；
            vectnum=num;//将读取的顶点数赋值给vectnum
            continue;
        }
        float x, y, z;//解析 “三维顶点坐标” 行,匹配格式如10.5,20.3,5.8的行，
        if(sscanf(buffers, "%f,%f,%f", &x, &y, &z))//sscanf提取三个浮点型坐标值x/y/z
        {
            tempPoly.push_back(QVector3D(x, y, z));//将坐标封装为QVector3D并添加到临时多边形顶点列表tempPoly；
            vectnum--;//剩余需要读取的顶点数减 1；
            if(vectnum==0)//当前多边形的所有顶点已读取完成
            {
                tempPrintData3DPart.part3D.append(tempPoly);//将临时多边形tempPoly添加到当前部件的顶点集合part3D；
                tempPoly.clear();//清空tempPoly，准备读取下一个多边形
            }
            continue;
        }
	}
    fclose(f);//关闭文件：释放文件句柄，避免资源泄漏。
    QFile::remove(CROSS_OS_GetDirectoryFromLocationTag("SLICER_DIR") + "/print.stl");
    //删除临时文件：移除切片器目录下的print.stl文件（该文件为解析过程中的临时产物，解析完成后清理）

    qDebug()<<"read file over";
    //恢复程序运行状态：
    CurrentState = FREEMODE;//将程序状态切换为 “自由编辑模式”（退出文件解析的忙碌状态）；
    isBusy = false;//标记程序不再忙碌，允许用户进行其他操作；
    pWorldView->pDrawTimer->start(pWorldView->deltaTime);//启动 3D 视图的绘制定时器，设置帧率目标 60fps，开始渲染解析后的 3D 数据；
    setMouseTracking(true);//开启鼠标跟踪，让 3D 视图可以响应鼠标移动事件；


    // 参数从 UI 读，这里先写死
    GCodeGenerator gc;
    gc.setLayerHeight(0.1);
    gc.setPrintSpeed(1200);   // mm/min
    gc.setTravelSpeed(3000);
    gc.setFilamentDiameter(1.75);
    gc.setNozzleWidth(0.4);

    for (const auto &layer : printdata)
        gc.addLayer(printdata);

    QString gcodePath = CROSS_OS_GetDirectoryFromLocationTag("SLICER_DIR") + "/output.gcode";
    if (gc.saveGCode(gcodePath))
        qDebug() << "G-code saved to" << gcodePath;
    else
        qDebug() << "Failed to save G-code";
    return;
}
// 把“模板参数”立即生效到 3D 场景
void B9Layout::Apply_TypeChange()
{
    if(!ui.checkBox_type->isChecked())// 检查「自定义打印类型」复选框是否未勾选
    {
        // 未勾选时：重置自定义模型参数为无效状态
        selfmodel.SetType(-1);          // 设置模型类型为-1（表示无自定义类型）
        selfmodel.SetAttachShape("");   // 清空模型关联的形状标识
        print_type=-1;
    }
    else
    {
        if (ui.verticalScrollBar_type->value()>=0 && ui.verticalScrollBar_type->value()<=5) // 勾选时：检查打印类型滚动条值是否在有效范围（0-5）
        {
            // 1. 记录当前选中的打印类型（滚动条值）
            print_type=ui.verticalScrollBar_type->value();

            // 2. 从界面输入框读取打印核心参数并转换为浮点型
            type_center_x = ui.lineEdit_center_X->text().toFloat();  // 打印中心X坐标
            type_center_y = ui.lineEdit_center_Y->text().toFloat();  // 打印中心Y坐标
            // 打印中心Z坐标：工作台Z尺寸 - 界面输入的高度值（坐标系转换，适配工作台底部为0）
            type_center_z = pWorldView->buildsizez-ui.lineEdit_h->text().toFloat();
            type_rotate = ui.lineEdit_rotate->text().toFloat();      // 打印旋转角度（绕Z轴）
            type_r = ui.lineEdit_r->text().toFloat();                // 打印半径（圆形打印区域）
            type_xiejiao = ui.lineEdit_xiejiao->text().toFloat();    // 打印倾斜角度

            // 3. 将参数同步到自定义模型对象selfmodel
            selfmodel.SetposPoint(QVector3D(type_center_x,type_center_y,type_center_z)); // 设置模型中心位置
            selfmodel.SetAngle(type_xiejiao);                         // 设置模型倾斜角度
            selfmodel.SetRadius(type_r);                             // 设置模型半径
            selfmodel.SetRotate(type_rotate,QVector3D(0,0,1));       // 设置绕Z轴的旋转角度

            // 4. 设置模型关联的形状标识和类型（用于后续渲染/切片识别）
            selfmodel.SetAttachShape("Type"+QString::number(print_type));
            selfmodel.SetType(ui.verticalScrollBar_type->value());
        }
        else
        {
            // 滚动条值超出0-5范围：仅记录打印类型，清空关联形状（无效类型）
            print_type=ui.verticalScrollBar_type->value();
            selfmodel.SetAttachShape("");
        }
    }
    // 5. 根据打印类型是否有效，控制标签页（TabWidget）第2个标签的启用状态
    if(print_type>-1)
    {
        ui.TabWidget->blockSignals(true);  // 阻塞标签页信号，避免切换时触发额外逻辑
        ui.TabWidget->setTabEnabled(1,true); // 启用第2个标签（如打印预览/参数页）
        ui.TabWidget->blockSignals(false); // 解除信号阻塞
    }
    else
    {
        ui.TabWidget->blockSignals(true);
        ui.TabWidget->setTabEnabled(1, false);// 禁用第2个标签
        ui.TabWidget->blockSignals(false);
    }
}

//添加打印数据
void B9Layout::AddPrintData()
{
    printdata.clear();  // 清空全局2D打印数据容器，避免旧数据干扰

    // 弹出文件选择对话框：
    // - 标题："Open File"
    // - 初始路径：空（使用系统默认）
    // - 过滤条件：仅显示.jhc格式的二进制文件
    QString fileName = QFileDialog::getOpenFileName(this,tr("Open File"),tr(""),tr("Bin File (*.jhc)"));

    // 调用解析函数，读取选中文件的2D打印数据
    readInput2DData(fileName);
}

//解析 2D 打印数据（默认测试数据 / 二进制文件）
bool B9Layout::readInput2DData(QString filename)
{
    // 场景1：用户未选择文件（取消对话框）——生成默认测试数据
    if (filename.isEmpty())
    {
        /*添加输入数据：生成一个10mm×10mm的正方形外轮廓 + 横向填充线*/
        PrintLayerPart onepart;  // 单个打印层部件（包含轮廓、填充等）
        // 创建外轮廓多边形并添加顶点（MM2INT：毫米转内部整数单位，如1mm=1000单位）
        cura::PolygonRef p = onepart.outline.newPoly();
        float l=10;  // 正方形边长的一半（10mm）
        p.add(Point(MM2INT(l),MM2INT(l)));     // 右上角
        p.add(Point(MM2INT(l),MM2INT(-l)));    // 右下角
        p.add(Point(MM2INT(-l),MM2INT(-l)));   // 左下角
        p.add(Point(MM2INT(-l),MM2INT(l)));    // 左上角
        p.add(Point(MM2INT(l),MM2INT(l)));     // 闭合轮廓（回到起点）

        // 生成横向填充线：间距0.1mm，覆盖整个正方形
        float infillgap = 0.1;  // 填充线间距
        for (float dd=-l+ infillgap/2;dd<l;dd+= infillgap)
        {
            cura::PolygonRef p1 = onepart.infilllines.newPoly();  // 新建填充线
            p1.add(Point(MM2INT(-l), MM2INT(dd)));  // 填充线起点（左）
            p1.add(Point(MM2INT(l), MM2INT(dd)));   // 填充线终点（右）
        }
        // 将测试部件添加到全局打印数据容器
        printdata.append(onepart);
        return false;  // 返回false表示使用的是默认测试数据
    }
    // 场景2：用户选择了.jhc文件——解析二进制格式的2D打印数据
    else
    {
        uint8_t version = 0; // 存储文件版本号（1字节）
        // 以二进制只读模式打开文件
        FILE* f = fopen(filename.toStdString().c_str(), "rb");
        unsigned int m_numparts = 0;  // 存储文件中打印层部件的数量

        // 文件打开成功则开始解析
        if (f != nullptr)
        {
            // 步骤1：读取文件版本号（1字节）
            fread(&version, sizeof(uint8_t), 1, f);

            // 步骤2：读取打印层部件总数
            fread(&m_numparts, sizeof(unsigned int), 1, f);
            // 遍历每个打印层部件
            for (unsigned int p=0;p<m_numparts;p++)
            {
                unsigned int outpoly = 0;
                fread(&outpoly, sizeof(unsigned int), 1, f);  // 读取外轮廓的环数（一般为1）

                unsigned int innerpolyNum = 0;
                fread(&innerpolyNum, sizeof(unsigned int), 1, f);  // 读取内轮廓的圈数（如镂空区域）

                unsigned int hasinfill = 0;
                fread(&hasinfill, sizeof(unsigned int), 1, f);  // 读取是否包含填充线（0=无，1=有）

                PrintLayerPart onepart;  // 当前解析的打印层部件
               // 步骤3：解析外轮廓数据
                for (unsigned int j = 0; j < outpoly; j++)
                {
                    unsigned int numOfVertices = 0;
                    fread(&numOfVertices, sizeof(unsigned int), 1, f);  // 读取当前外轮廓的顶点数

                    cura::PolygonRef p = onepart.outline.newPoly();  // 新建外轮廓多边形
                    // 遍历顶点数，读取每个顶点的X/Y坐标
                    for (unsigned int k = 0; k < numOfVertices; k++)
                    {
                        float v[2];  // 存储单个顶点的X/Y（浮点型，单位mm）
                        fread(v, sizeof(float) * 2, 1, f);
                        // 转换为内部单位并添加到多边形
                        p.add(Point(MM2INT(v[0]), MM2INT(v[1])));
                    }
                }

                // 步骤4：解析内轮廓数据（镂空/嵌套轮廓）
                for (unsigned int in = 0; in < innerpolyNum; in++)
                {
                    unsigned int m_numOfBoundaries = 0;
                    fread(&m_numOfBoundaries, sizeof(unsigned int), 1, f);  // 内轮廓的环数
                    cura::Polygons inset;  // 单个内轮廓集合
                    for (unsigned int j = 0; j < m_numOfBoundaries; j++)
                    {
                        unsigned int numOfVertices = 0;
                        fread(&numOfVertices, sizeof(unsigned int), 1, f);  // 内轮廓顶点数

                        cura::PolygonRef p0 = inset.newPoly();  // 新建内轮廓多边形
                        for (unsigned int k = 0; k < numOfVertices; k++)
                        {
                            float v[2];
                            fread(v, sizeof(float) * 2, 1, f);
                            p0.add(Point(MM2INT(v[0]), MM2INT(v[1])));
                        }
                    }
                    onepart.insets.append(inset);  // 将内轮廓添加到部件
                }

                // 步骤5：解析填充线数据（若存在）
                if (hasinfill)
                {
                    unsigned int m_numoflines = 0;
                    fread(&m_numoflines, sizeof(unsigned int), 1, f);  // 填充线总数
                    for (int L = 0; L < m_numoflines; L++)
                    {
                        cura::PolygonRef p1 = onepart.infilllines.newPoly();  // 新建填充线
                        // 读取填充线起点
                        float v[2];
                        fread(v, sizeof(float) * 2, 1, f);
                        p1.add(Point(MM2INT(v[0]), MM2INT(v[1])));
                        // 读取填充线终点
                        fread(v, sizeof(float) * 2, 1, f);
                        p1.add(Point(MM2INT(v[0]), MM2INT(v[1])));
                    }
                }

                // 步骤6：将解析完成的部件添加到全局打印数据容器
                printdata.push_back(onepart);
            }
        }
        fclose(f);  // 关闭文件，释放句柄
        return true;  // 返回true表示成功解析文件数据
    }
}
//3D 打印数据导出功能
// === b9layout.cpp ===

void B9Layout::Export3DPrintData()
{
    // 创建菜单
    QMenu menu(this);

    // 添加两个选项
    // 您可以根据需要调整 tr("...") 中的中文文本
    QAction* actionSTL = menu.addAction(tr("Export STL File (*.stl)"));
    QAction* actionGcode = menu.addAction(tr("Export Gcode File (*.gcode)"));

    // 在鼠标当前位置弹出菜单，并获取用户选择的动作
    QAction* selectedItem = menu.exec(QCursor::pos());

    // 判断用户选择了哪一项
    if (selectedItem == actionSTL)
    {
        // === 选项1：导出 STL ===
        // 调用原有的导出 STL 函数
        DlgExportToSTL();
    }
    else if (selectedItem == actionGcode)
    {
        // === 选项2：导出 Gcode ===

        // 1. 获取刚刚生成的 out.gcode 路径
        QString path = CROSS_OS_GetDirectoryFromLocationTag("SLICER_DIR");
        QString sourceFile = path + "/out.gcode";

        // 2. 检查文件是否存在
        QFileInfo checkFile(sourceFile);
        if (!checkFile.exists() || checkFile.size() == 0)
        {
            QMessageBox::warning(this, tr("Warning"), tr("No G-code found!\nPlease click 'Slice' first."));
            return;
        }

        // 3. 弹出文件保存对话框
        // 默认文件名使用当前工程名，后缀改为 .gcode
        QString defaultName = QFileInfo(project->GetFileName()).baseName() + ".gcode";

        QString saveFileName = QFileDialog::getSaveFileName(this,
                                    tr("Save Gcode File"),
                                    defaultName,
                                    tr("Gcode Files (*.gcode)"));

        // 4. 执行复制操作
        if (!saveFileName.isEmpty())
        {
            // 如果目标文件已存在，先删除（QFile::copy 不会覆盖）
            if (QFile::exists(saveFileName))
                QFile::remove(saveFileName);

            if (QFile::copy(sourceFile, saveFileName))
            {
                QMessageBox::information(this, tr("Success"), tr("Gcode exported successfully!"));
            }
            else
            {
                QMessageBox::critical(this, tr("Error"), tr("Failed to save Gcode file.\nCheck permissions or disk space."));
            }
        }
    }
}

//UTF8 转 Unicode（宽字符）
bool B9Layout::myUTF8ToUnicode(const char* UTF8, wchar_t* strUnicode)
{
    DWORD dwUnicodeLen;    // 存储转换后 Unicode 字符串的长度（包含结束符）
    TCHAR* pwText;         // 临时存储转换后的 Unicode 字符串的指针

    // 步骤1：计算转换为 Unicode 所需的缓冲区长度（-1 表示自动处理字符串结束符）
    // CP_UTF8：指定源字符串编码为 UTF8；0：无特殊转换标志；NULL：仅计算长度不分配内存
    dwUnicodeLen = MultiByteToWideChar(CP_UTF8,0,UTF8,-1,NULL,0);

    // 步骤2：分配内存存储转换后的 Unicode 字符串
    pwText = new TCHAR[dwUnicodeLen];
    if(!pwText)  // 内存分配失败
    {
        return false;
    }

    // 步骤3：执行 UTF8 到 Unicode 的转换
    MultiByteToWideChar(CP_UTF8,0,UTF8,-1,pwText,dwUnicodeLen);

    // 步骤4：将转换后的 Unicode 字符串复制到输出参数
    wcscpy(strUnicode, pwText);  // wcscpy：宽字符版 strcpy

    // 步骤5：释放临时内存，避免内存泄漏
    delete[] pwText;

    return true;  // 转换成功
}

//保存 2D 打印数据为二进制文件
void B9Layout::Save2DPrintData(QString filename)
{
    // 步骤1：将 Qt 字符串转换为 UTF8 编码的 C 字符串
    std::string str = filename.toStdString();
    const char* ch = str.c_str();

    // 步骤2：UTF8 转 Unicode，解决中文路径问题
    wchar_t strUnicode[200];  // 限定路径长度不超过 200 宽字符
    myUTF8ToUnicode(ch, strUnicode);

    // 步骤3：以二进制读写模式打开文件（_wfopen 支持宽字符路径）
    FILE* out = _wfopen(strUnicode, L"wb+");
    if(out==NULL)  // 文件打开失败（如路径不存在、权限不足）
    {
        return;
    }

    // 步骤4：写入文件版本号（1字节，自定义版本30）
    quint8 version = 30;  // quint8 = unsigned char
    fwrite(&version, sizeof(char), 1, out);

    // 临时变量：存储轮廓数、顶点数等
    unsigned int m_numOfBoundaries = 0;
    unsigned int numOfVertices=0;

    // 自定义结构体：存储 2D 顶点坐标（浮点型，单位mm）
    struct fpoint
    {
        float x;
        float y;
    };
    fpoint myfpoint;

    // 步骤5：选择要保存的 2D 打印数据（项目数据/覆盖数据）
    QList<PrintLayerPart>finalprintdata;
    if(ui.radioButton_project->isChecked())
    {
        finalprintdata=printdata;      // 选中「项目数据」则保存 printdata
    }
    else if(ui.radioButton_cover->isChecked())
    {
        finalprintdata=coverprintdata; // 选中「覆盖数据」则保存 coverprintdata
    }

    // 步骤6：写入打印层部件总数（当前层有多少个 PrintLayerPart）
    m_numOfBoundaries = finalprintdata.size();
    fwrite(&m_numOfBoundaries, sizeof(unsigned int), 1, out);

    // 步骤7：遍历每个打印层部件，逐字段写入数据
    for (PrintLayerPart temppart : finalprintdata)
    {
        // 7.1 写入外轮廓的环数（单个部件的外轮廓数量，一般为1）
        m_numOfBoundaries = temppart.outline.size();
        fwrite(&m_numOfBoundaries, sizeof(unsigned int), 1, out);

        // 7.2 写入内轮廓的圈数（镂空/嵌套轮廓的层数）
        unsigned int  polyNum= temppart.insets.size();
        fwrite(&polyNum, sizeof(unsigned int), 1, out);

        // 7.3 写入是否包含填充线（0=无，1=有）
        unsigned int hasinfill = 0;
        if(temppart.infilllines.size()>0)
            hasinfill =1;
        fwrite(&hasinfill, sizeof(unsigned int), 1, out);

        // 7.4 写入外轮廓数据
        for (unsigned int j = 0; j < temppart.outline.size(); j++)
        {
            // 写入当前外轮廓的顶点数
            numOfVertices = temppart.outline[j].size();
            fwrite(&numOfVertices, sizeof(unsigned int), 1, out);

            // 遍历外轮廓的每个顶点，转换单位并写入
            for (unsigned int k = 0; k < temppart.outline[j].size(); k++)
            {
                // INT2FMM：内部整数单位转毫米（如 1000 单位 = 1mm）
                myfpoint.x = INT2FMM(temppart.outline[j][k].X);
                myfpoint.y = INT2FMM(temppart.outline[j][k].Y);
                fwrite(&myfpoint, sizeof(fpoint), 1, out);
            }
        }

        // 7.5 写入内轮廓数据
        for(unsigned int in=0;in<temppart.insets.size();in++)
        {
            cura::Polygons temp = temppart.insets[in];
            // 写入当前内轮廓的环数
            m_numOfBoundaries = temp.size();
            fwrite(&m_numOfBoundaries, sizeof(unsigned int), 1, out);

            // 遍历内轮廓的每个环
            for (unsigned int j = 0; j < temp.size(); j++)
            {
                // 写入当前内轮廓环的顶点数
                numOfVertices = temp[j].size();
                fwrite(&numOfVertices, sizeof(unsigned int), 1, out);

                // 遍历内轮廓环的每个顶点，转换单位并写入
                for (unsigned int k = 0; k < temp[j].size(); k++)
                {
                    myfpoint.x = INT2FMM(temp[j][k].X);
                    myfpoint.y = INT2FMM(temp[j][k].Y);
                    fwrite(&myfpoint, sizeof(fpoint), 1, out);
                }
            }
        }

        // 7.6 写入填充线数据（若存在）
        if(temppart.infilllines.size()>0)
        {
            // 写入填充线总数
            unsigned int m_numoflines = temppart.infilllines.size();
            fwrite(&m_numoflines, sizeof(unsigned int), 1, out);

            // 遍历每条填充线（每条线仅2个顶点：起点+终点）
            for(int L=0; L<m_numoflines;L++)
            {
                // 写入填充线起点
                myfpoint.x = INT2FMM(temppart.infilllines[L][0].X);
                myfpoint.y = INT2FMM(temppart.infilllines[L][0].Y);
                fwrite(&myfpoint, sizeof(fpoint), 1, out);

                // 写入填充线终点
                myfpoint.x = INT2FMM(temppart.infilllines[L][1].X);
                myfpoint.y = INT2FMM(temppart.infilllines[L][1].Y);
                fwrite(&myfpoint, sizeof(fpoint), 1, out);
            }
        }
    }

    // 步骤8：关闭文件，释放句柄
    fclose(out);
}
//清空打印数据
void B9Layout::ClearPrintData()
{
    printdata.clear();     // 清空常规 2D 打印数据
    OPS.data3D.clear();    // 清空 3D 打印数据容器
}

//计算打印数据的投影
void B9Layout::Compute3DPrintData()
{
    // 步骤1：标记是否使用「覆盖数据」
    bool iscover = ui.radioButton_cover->isChecked();
    // 清空原有 3D 数据
    OPS.data3D.clear();

    // 步骤2：根据打印类型执行不同的投影算法
    switch (print_type)
    {
    case 0://外圆柱
    case 1://内圆柱
        {
            // 复制 2D 数据到覆盖数据容器
            coverprintdata = printdata;
            // 计算圆柱投影的起止点：
            // StartP：圆柱中心；EndP：圆柱边缘某点（根据半径+旋转角度计算）
            QVector3D StartP = QVector3D(type_center_x,type_center_y,type_center_z);
            QVector3D EndP = QVector3D(type_center_x+type_r*cos(type_rotate*M_PI/180.0f),
                                       type_center_y+type_r*sin(type_rotate*M_PI/180.0f),
                                       type_center_z);

            PrintData3DPart tempPrintData3DPart;  // 临时 3D 部件
            // 遍历所有 2D 打印层部件
            for(int i=0;i<printdata.size();i++)
            {
                // 处理外轮廓：调用 Type0_Comp 算法投影为 3D 轮廓
                for(int j=0;j<printdata[i].outline.size();j++)
                {
                    QList<QVector3D> tempPoly;
                    Type0_Comp(StartP, EndP,type_r,printdata[i].outline[j],&tempPoly,iscover,print_type);
                    if(tempPoly.size()>0)  // 投影结果有效则添加
                        tempPrintData3DPart.part3D.push_back(tempPoly);
                }
                // 处理填充线：调用 Type0_Comp 算法投影为 3D 填充线
                for(int j=0;j<printdata[i].infilllines.size();j++)
                {
                    QList<QVector3D> tempPoly;
                    Type0_Comp(StartP, EndP,type_r,printdata[i].infilllines[j],&tempPoly,iscover,print_type);
                    if(tempPoly.size()>0)
                        tempPrintData3DPart.part3D.push_back(tempPoly);
                }
            }
            // 将投影后的 3D 部件添加到全局容器
            OPS.data3D.push_back(tempPrintData3DPart);
        }
        break;

    case 2: //外圆
    case 3: //内圆
       {
            coverprintdata = printdata;
            // 圆投影的中心点（打印中心）
            QVector3D CenterP = QVector3D(type_center_x,type_center_y,type_center_z);

            PrintData3DPart tempPrintData3DPart;
            for(int i=0;i<printdata.size();i++)
            {
                // 外轮廓投影：Type2_Comp（圆投影算法）
                for(int j=0;j<printdata[i].outline.size();j++)
                {
                    QList<QVector3D> tempPoly;
                    Type2_Comp(CenterP,type_r,printdata[i].outline[j],&tempPoly,iscover,print_type);
                    if(tempPoly.size()>0)
                        tempPrintData3DPart.part3D.push_back(tempPoly);
                }
                // 填充线投影：Type2_Comp
                for(int j=0;j<printdata[i].infilllines.size();j++)
                {
                    QList<QVector3D> tempPoly;
                    Type2_Comp(CenterP,type_r,printdata[i].infilllines[j],&tempPoly,iscover,print_type);
                    if(tempPoly.size()>0)
                        tempPrintData3DPart.part3D.push_back(tempPoly);
                }
            }
            OPS.data3D.push_back(tempPrintData3DPart);
        }
        break;

    case 4: //斜面
    {
         coverprintdata = printdata;
         QVector3D CenterP = QVector3D(type_center_x,type_center_y,type_center_z);

         PrintData3DPart tempPrintData3DPart;
         for(int i=0;i<printdata.size();i++)
         {
             // 外轮廓投影：Type4_Comp（斜面投影算法，依赖倾斜角+旋转角）
             for(int j=0;j<printdata[i].outline.size();j++)
             {
                 QList<QVector3D> tempPoly;
                 Type4_Comp(CenterP,type_xiejiao,type_rotate,printdata[i].outline[j],&tempPoly,iscover);
                 if(tempPoly.size()>0)
                     tempPrintData3DPart.part3D.push_back(tempPoly);
             }
             // 填充线投影：Type4_Comp
             for(int j=0;j<printdata[i].infilllines.size();j++)
             {
                 QList<QVector3D> tempPoly;
                 Type4_Comp(CenterP,type_xiejiao,type_rotate,printdata[i].infilllines[j],&tempPoly,iscover);
                 if(tempPoly.size()>0)
                     tempPrintData3DPart.part3D.push_back(tempPoly);
             }
         }
         OPS.data3D.push_back(tempPrintData3DPart);
     }
     break;

    case 5: //圆锥
        {
            coverprintdata = printdata;
            // 计算圆锥的长度（根据半径+倾斜角）
            float length = type_r;
            if(type_xiejiao!=0)
            {
                length = 0.5f*type_r/tan(type_xiejiao*M_PI/180.0f);
                qDebug()<<"length"<<length;  // 调试输出圆锥长度
            }
            // 计算圆锥的起止点（沿旋转角方向的两端）
            QVector3D StartP = QVector3D(type_center_x-length*cos(type_rotate*M_PI/180.0f),
                                         type_center_y-length*sin(type_rotate*M_PI/180.0f),
                                         type_center_z);
            QVector3D EndP = QVector3D(type_center_x+length*cos(type_rotate*M_PI/180.0f),
                                       type_center_y+length*sin(type_rotate*M_PI/180.0f),
                                       type_center_z);

            PrintData3DPart tempPrintData3DPart;
            for(int i=0;i<printdata.size();i++)
            {
                // 外轮廓投影：Type5_Comp（圆锥投影算法，依赖半径+倾斜角）
                for(int j=0;j<printdata[i].outline.size();j++)
                {
                    QList<QVector3D> tempPoly;
                    Type5_Comp(StartP, EndP,type_r,type_xiejiao,printdata[i].outline[j],&tempPoly,iscover);
                    if(tempPoly.size()>0)
                        tempPrintData3DPart.part3D.push_back(tempPoly);
                }
                // 填充线投影：Type5_Comp
                for(int j=0;j<printdata[i].infilllines.size();j++)
                {
                    QList<QVector3D> tempPoly;
                    Type5_Comp(StartP, EndP,type_r,type_xiejiao,printdata[i].infilllines[j],&tempPoly,iscover);
                    if(tempPoly.size()>0)
                        tempPrintData3DPart.part3D.push_back(tempPoly);
                }
            }
            OPS.data3D.push_back(tempPrintData3DPart);
        }
        break;

    default:
        // 未知打印类型：使用默认引擎计算
        coverprintdata = printdata;
        Engine_calculation();
        break;
    }
}
//新增
void B9Layout::ClearLayerSlices()
{
    for (auto* s : layerSlices) delete s;
    layerSlices.clear();

    // 如果之前 PrepareForSlicing 过，要记得释放 triContainers
    if (slicePrepared && slicePreviewInst)
    {
        slicePreviewInst->FreeFromSlicing();
        qDebug() << "[Slice] FreeFromSlicing finished (from ClearLayerSlices)";
    }
    slicePrepared = false;
    slicePreviewInst = nullptr;
}

//点击“切片”按钮
void B9Layout::OnClickSliceButton()
{
    // 获取按钮当前文本
    QString btnText = ui.pushButtonslice->text();

    // 如果当前是"还原"状态，点击则恢复到编辑模式
    if (btnText == tr("还原") || btnText == "Restore")
    {
        // 1. 恢复按钮文本
        ui.pushButtonslice->setText(tr("切片"));

        // 2. 隐藏进度条
        ui.horizontalSlider_layer->setVisible(false);
        ui.label_LAYER_COUNT->setVisible(false);

        // 3. 视图设置：显示 STL，隐藏 Gcode
        pWorldView->SetRenderInstances(true);      // 显示原始模型
        pWorldView->SetEnableGcodePreview(false);  // 隐藏切片预览

        // 4. 强制刷新视图
        pWorldView->update();

        // 5. 设置状态标志（可选）
        cancelslicing = true;
        isBusy = false;
        CurrentState = FREEMODE;
    }
    // 如果当前是"切片"状态，点击则开始计算
    else
    {
        // 这里的 Engine_calculation() 会启动外部进程
        // 我们不在这里切换 UI，而是在 processFinished 里面切换
        // 这样可以防止切片失败了界面却变了
        Engine_calculation();
    }
}



//生成每层 Slice（核心：用 GetSelectedInstances）
void B9Layout::BuildLayerSlicesFromSelection()
{
    qDebug() << "========== BuildLayerSlicesFromSelection START ==========";

    // 1. 读取层高
    // 读层高（mm），没输入/非法 -> 默认 1mm
    bool ok = false;
    const QString txt = ui.lineEditLayerwidth->text().trimmed();
    double h = txt.toDouble(&ok);
    if (!ok || h <= 0.0) h = 1.0;
    layerHeightMm = h;
    qDebug() << "[Slice] layerHeightMm =" << layerHeightMm;




    // 2. 获取选中模型
    auto selected = GetSelectedInstances();
    qDebug() << "[Slice] selected size =" << (int)selected.size();

    if (selected.empty())
    {
        qDebug() << "[Slice] ERROR: no model selected";
        return;
    }

    B9ModelInstance* inst = selected.front();
    qDebug() << "[Slice] inst pointer =" << inst;

    if (!inst)
    {
        qDebug() << "[Slice] ERROR: inst is null";
        return;
    }

    // 3. 清理旧层
    ClearLayerSlices();
    qDebug() << "[Slice] old layers cleared";

    // 4. 读取模型 Z 范围
    QVector3D mn = inst->GetMinBound();
    QVector3D mx = inst->GetMaxBound();
    sliceZMinMm = mn.z();
    sliceZMaxMm = mx.z();
    slicePreviewInst = inst;


    qDebug() << "[Slice] zMin =" << mn.z() << " zMax =" << mx.z();

    if (mx.z() <= mn.z())
    {
        qDebug() << "[Slice] ERROR: invalid Z range";
        return;
    }

    int layerCount = int((mx.z() - mn.z()) / layerHeightMm) + 1;
    if (layerCount < 1) layerCount = 1;
    if (layerCount > 5000) layerCount = 5000;

    qDebug() << "[Slice] layerCount =" << layerCount;

    qDebug() << "[Slice] calling PrepareForSlicing, thickness =" << layerHeightMm;
    inst->PrepareForSlicing(layerHeightMm);
    qDebug() << "[Slice] PrepareForSlicing finished";


    // 5. 懒加载：先分配层数组（不立即全部切）
    layerSlices.resize(layerCount);
    for (int k = 0; k < layerCount; ++k) layerSlices[k] = nullptr;

    // 标记已 prepare（后续拖动滑条会继续用）
    slicePrepared = true;

    // 先切第0层，保证立刻有可视化
    const int i = 0;
    const double z = sliceZMinMm + i * layerHeightMm;

    qDebug() << "[Slice] slicing at z =" << z;

    Slice* s = new Slice(z);
    qDebug() << "[Slice] Slice object created:" << s;

    qDebug() << "[Slice] calling GenerateZSegments...";
    s->GenerateZSegments(inst);
    qDebug() << "[Slice] GenerateZSegments finished";
    // 立刻显示第0层（或当前层）切片预览
    if (pWorldView)
    {
        qDebug() << "[UI] sending slice to WorldView:" << s;
        pWorldView->SetLayerSlice(s);
        pWorldView->update();
    }
    else
    {
        qDebug() << "[UI] ERROR: pWorldView is null, cannot display slice";
    }


    layerSlices[i] = s;
    qDebug() << "[Slice] layerSlices size =" << layerSlices.size();


    // 6. 设置滑条
    ui.horizontalSlider_layer->setMinimum(0);
    ui.horizontalSlider_layer->setMaximum(layerCount - 1);
    ui.horizontalSlider_layer->setValue(0);


    ShowLayerSlice(0);

    qDebug() << "========== BuildLayerSlicesFromSelection END ==========";


}

//滑条变化 -> 切层显示
/*
 void B9Layout::OnLayerSliderChanged(int v)
{
    ShowGcodeLayer(v);
}
*/

void B9Layout::OnLayerSliderChanged(int v)
{
    // v 是当前滑块的值（层索引）

    // 更新界面上可能存在的显示层高的 Label (如果有的话)
    // ui.label_current_layer->setText(QString::number(v));

    // 调用 WorldView 更新显示的层范围
    // 参数2 true 表示 cumulative (累积显示 0 -> v 层)
    pWorldView->SetGcodePreviewLayer(v, true);
}


void B9Layout::ShowLayerSlice(int idx)
{
    if (idx < 0 || idx >= layerSlices.size()) return;
    currentLayerIndex = idx;

    ui.label_LAYER_COUNT->setText(QString("%1/%2").arg(idx).arg(layerSlices.size() - 1));

    // 让 WorldView 显示这一层
    // 懒加载：这一层还没切就现场切
    if (!layerSlices[idx])
    {
        if (!slicePrepared || !slicePreviewInst)
        {
            qDebug() << "[Slice] ERROR: slice not prepared, cannot build layer" << idx;
            return;
        }

        const double z = sliceZMinMm + idx * layerHeightMm;
        qDebug() << "[Slice] lazy slicing idx=" << idx << " z=" << z;

        Slice* s = new Slice(z);
        s->GenerateZSegments(slicePreviewInst);
        layerSlices[idx] = s;
    }

    if (pWorldView)
    {
        pWorldView->SetLayerSlice(layerSlices[idx]);

        // 逐层显示：只显示当前层及以下（mm）
        const double z = sliceZMinMm + idx * layerHeightMm;
        pWorldView->SetLayerClipZ(z, true);

        pWorldView->update();
    }


}
//xz
bool B9Layout::BuildGcodeLayerZ(const QString& gcodePath)
{
    gcodeLayerZ.clear();
    gcodeLayerReady = false;

    QFile f(gcodePath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    QTextStream in(&f);

    // 优先解析 ;LAYER:<n> + ;Z:<value>（Cura 常见）
    QRegularExpression reLayer(R"(^\s*;\s*LAYER\s*:\s*(\d+)\s*$)");
    QRegularExpression reZComment(R"(^\s*;\s*Z\s*:\s*([+-]?\d+(\.\d+)?)\s*$)");
    QRegularExpression reZMove(R"(\bZ([+-]?\d+(\.\d+)?)\b)");

    bool waitingZ = false;

    while (!in.atEnd())
    {
        const QString line = in.readLine().trimmed();

        // 看到 LAYER，开始新层
        auto mL = reLayer.match(line);
        if (mL.hasMatch())
        {
            // 先放一个占位（如果后面没找到Z，就沿用上一层Z）
            gcodeLayerZ.push_back(gcodeLayerZ.isEmpty() ? 0.0 : gcodeLayerZ.last());
            waitingZ = true;
            continue;
        }

        if (!waitingZ || gcodeLayerZ.isEmpty())
            continue;

        // 1) 优先吃 ;Z:xx
        auto mZc = reZComment.match(line);
        if (mZc.hasMatch())
        {
            gcodeLayerZ.last() = mZc.captured(1).toDouble();
            waitingZ = false;
            continue;
        }

        // 2) 兜底：找G0/G1里的 Z
        if (line.startsWith("G0") || line.startsWith("G1"))
        {
            auto mZm = reZMove.match(line);
            if (mZm.hasMatch())
            {
                gcodeLayerZ.last() = mZm.captured(1).toDouble();
                waitingZ = false;
            }
        }
    }

    if (gcodeLayerZ.isEmpty())
        return false;

    gcodeLayerReady = true;
    return true;
}

// === b9layout.cpp (添加到文件末尾或类方法区域) ===

// 解析 Gcode 并生成带颜色的预览线条
bool B9Layout::BuildGcodePreviewLayers(const QString& gcodePath, QVector<WorldView::GcodeLayerLines>& outLayers)
{
    QFile f(gcodePath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return false;

    QTextStream in(&f);
    outLayers.clear();

    // 初始化状态
    float curX = 0, curY = 0, curZ = 0;

    // 默认颜色配置
    float r = 0.5f, g = 0.5f, b = 0.5f;

    WorldView::GcodeLayerLines currentLayer;

    while (!in.atEnd())
    {
        QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;

        // 1. 识别层变化
        if (line.startsWith(";LAYER:"))
        {
            // 保存上一层数据（如果有的话）
            if (!currentLayer.vtx.isEmpty()) {
                outLayers.append(currentLayer);
                currentLayer.vtx.clear();
                currentLayer.col.clear();
            }
            continue;
        }

        // 2. 识别类型并设置颜色
        if (line.startsWith(";TYPE:"))
        {
            QString type = line.mid(6).trimmed();
            if (type == "WALL-OUTER") {
                // 外边框：红色
                r = 1.0f; g = 0.0f; b = 0.0f;
            }
            else if (type == "WALL-INNER") {
                // 内边框：绿色
                r = 0.0f; g = 1.0f; b = 0.0f;
            }
            else if (type == "FILL") {
                // 内部网格：橙色 (Orange: 1.0, 0.65, 0.0)
                r = 1.0f; g = 0.65f; b = 0.0f;
            }
            else if (type == "SKIRT" || type == "SUPPORT" || type == "RAFT") {
                // 底座/支撑：浅蓝色 (Light Blue: 0.4, 0.7, 1.0)
                r = 0.4f; g = 0.7f; b = 1.0f;
            }
            else {
                // 其他：深灰色
                r = 0.4f; g = 0.4f; b = 0.4f;
            }
            continue;
        }

        // 3. 解析移动指令 (G0/G1)
        if (line.startsWith("G1") || line.startsWith("G0"))
        {
            float newX = curX;
            float newY = curY;
            float newZ = curZ;
            bool isExtruding = false; // 是否挤出

            // 简单的解析逻辑
            QStringList parts = line.split(' ', QString::SkipEmptyParts);
            for (const QString& part : parts)
            {
                if (part.startsWith('X')) newX = part.mid(1).toFloat();
                else if (part.startsWith('Y')) newY = part.mid(1).toFloat();
                else if (part.startsWith('Z')) newZ = part.mid(1).toFloat();
                else if (part.startsWith('E')) {
                    // 简单的判断：只要有 E 值变化通常就是挤出
                    // 更严谨的做法是对比上一各 E 值，这里简化处理
                    isExtruding = true;
                }
            }

            // 如果是挤出移动 (G1 且有 E)，则添加线条
            // G0 或者是没有 E 的移动通常是空走 (Travel)，不画
            if (isExtruding && line.startsWith("G1"))
            {
                // 添加顶点坐标 (起点 -> 终点)
                currentLayer.vtx.append(curX);
                currentLayer.vtx.append(curY);
                currentLayer.vtx.append(curZ);

                currentLayer.vtx.append(newX);
                currentLayer.vtx.append(newY);
                currentLayer.vtx.append(newZ);

                // 添加颜色 (起点颜色 -> 终点颜色)
                currentLayer.col.append(r); currentLayer.col.append(g); currentLayer.col.append(b);
                currentLayer.col.append(r); currentLayer.col.append(g); currentLayer.col.append(b);
            }

            // 更新当前位置
            curX = newX;
            curY = newY;
            curZ = newZ;
        }
    }

    // 添加最后一层
    if (!currentLayer.vtx.isEmpty()) {
        outLayers.append(currentLayer);
    }

    f.close();
    return !outLayers.isEmpty();
}




void B9Layout::ShowGcodeLayer(int idx)
{
    if (!gcodeLayerReady || idx < 0 || idx >= gcodeLayerZ.size())
        return;

    // label 显示：当前层 / 总层数
    ui.label_LAYER_COUNT->setText(
        QString("%1/%2").arg(idx).arg(gcodeLayerZ.size() - 1)
    );

    // 核心：只显示到该层高度（上面不显示）
    if (pWorldView)
    {
        // 让 WorldView 画 0..idx 的 gcode 轨迹
        pWorldView->SetGcodePreviewLayer(idx, true);

        // 可选：如果你还想模型也同步裁剪，就保留；不想就删掉这两行
        // const double z = gcodeLayerZ[idx];
        // pWorldView->SetLayerClipZ(z, true);

        pWorldView->update();
    }

}



//打印类型切换时的 UI 适配
void B9Layout::typechanged(int t)
{
    // 根据打印类型索引 t 切换 UI 状态
    switch (t)
    {
    case 0:// 预设类型0（外圆柱）
        ui.groupbox_xiejiao->hide();          // 隐藏「倾斜角」参数分组框（圆柱无需倾斜角）
        ui.groupbox_r->show();                // 显示「半径」参数分组框（圆柱核心参数）
        // 设置类型预览图片：加载资源文件中对应类型的图片（type_0.png）
        ui.label_pic->setPixmap(QPixmap(":/new/prefix1/menubarImage/type_"+QString::number(t)+".png"));
        ui.label_type_stl->setText(tr("Type")+QString::number(t+1)); // 显示类型名称（Type1）
        ui.label_type_stl_info->setText("");  // 清空类型附加信息
        // 启用位置调整按钮：落底、居中、置顶（圆柱支持全位置调整）
        ui.pushButton_To_Floor->setEnabled(true);
        ui.pushButton_To_center->setEnabled(true);
        ui.pushButton_To_Top->setEnabled(true);
        break;

    case 1:// 预设类型1（内圆柱）
        ui.groupbox_xiejiao->hide();          // 隐藏倾斜角分组框
        ui.groupbox_r->show();                // 显示半径分组框
        ui.label_pic->setPixmap(QPixmap(":/new/prefix1/menubarImage/type_"+QString::number(t)+".png"));
        ui.label_type_stl->setText(tr("Type")+QString::number(t+1)); // Type2
        ui.label_type_stl_info->setText("");
        // 仅启用落底按钮（内圆柱仅支持落底，禁用居中/置顶）
        ui.pushButton_To_Floor->setEnabled(true);
        ui.pushButton_To_center->setEnabled(false);
        ui.pushButton_To_Top->setEnabled(false);
        break;

    case 2:// 预设类型2（外圆）
        ui.groupbox_xiejiao->hide();          // 隐藏倾斜角分组框
        ui.groupbox_r->show();                // 显示半径分组框
        ui.label_pic->setPixmap(QPixmap(":/new/prefix1/menubarImage/type_"+QString::number(t)+".png"));
        ui.label_type_stl->setText(tr("Type")+QString::number(t+1)); // Type3
        ui.label_type_stl_info->setText("");
        // 启用所有位置调整按钮（外圆支持全位置调整）
        ui.pushButton_To_Floor->setEnabled(true);
        ui.pushButton_To_center->setEnabled(true);
        ui.pushButton_To_Top->setEnabled(true);
        break;

    case 3:// 预设类型3（内圆）
        ui.groupbox_xiejiao->hide();          // 隐藏倾斜角分组框
        ui.groupbox_r->show();                // 显示半径分组框
        ui.label_pic->setPixmap(QPixmap(":/new/prefix1/menubarImage/type_"+QString::number(t)+".png"));
        ui.label_type_stl->setText(tr("Type")+QString::number(t+1)); // Type4
        ui.label_type_stl_info->setText("");
        // 仅启用落底按钮（内圆仅支持落底）
        ui.pushButton_To_Floor->setEnabled(true);
        ui.pushButton_To_center->setEnabled(false);
        ui.pushButton_To_Top->setEnabled(false);
        break;

    case 4:// 预设类型4（斜面）
        ui.groupbox_xiejiao->show();          // 显示倾斜角分组框（斜面核心参数）
        ui.groupbox_r->hide();                // 隐藏半径分组框（斜面无半径参数）
        ui.label_pic->setPixmap(QPixmap(":/new/prefix1/menubarImage/type_"+QString::number(t)+".png"));
        ui.label_type_stl->setText(tr("Type")+QString::number(t+1)); // Type5
        ui.label_type_stl_info->setText("");
        // 禁用所有位置调整按钮（斜面无固定位置调整逻辑）
        ui.pushButton_To_Floor->setEnabled(false);
        ui.pushButton_To_center->setEnabled(false);
        ui.pushButton_To_Top->setEnabled(false);
        break;

    case 5:// 预设类型5（圆锥）
        ui.groupbox_xiejiao->show();          // 显示倾斜角分组框（圆锥需倾斜角）
        ui.groupbox_r->show();                // 显示半径分组框（圆锥需半径）
        ui.label_pic->setPixmap(QPixmap(":/new/prefix1/menubarImage/type_"+QString::number(t)+".png"));
        ui.label_type_stl->setText(tr("Type")+QString::number(t+1)); // Type6
        ui.label_type_stl_info->setText("");
        // 仅启用居中按钮（圆锥仅支持居中调整）
        ui.pushButton_To_Floor->setEnabled(false);
        ui.pushButton_To_center->setEnabled(true);
        ui.pushButton_To_Top->setEnabled(false);
        break;

    default:// 自定义模型类型（t≥6）
        ui.groupbox_xiejiao->hide();          // 隐藏倾斜角分组框（自定义模型默认无）
        ui.groupbox_r->show();                // 显示半径分组框
        // 加载自定义模型的预览图（从模型列表中查找对应实例的 pixmap）
        ui.label_pic->setPixmap(FindInstance(ui.ModelList->item(t-6))->pixmap);
        ui.label_type_stl->setText(tr("Type")+QString::number(t+1)); // Type7+
        // 显示模型名称（截取文件名前缀，如 "model.stl" → "model"）
        ui.label_type_stl_info->setText(ui.ModelList->item(t-6)->text().split(".").at(0));
        // 禁用所有位置调整按钮（自定义模型需手动调整）
        ui.pushButton_To_Floor->setEnabled(false);
        ui.pushButton_To_center->setEnabled(false);
        ui.pushButton_To_Top->setEnabled(false);
        break;
    }
}
//截取 3D 视图并保存为模型缩略图
void B9Layout::SaveScreenToImg(B9ModelInstance* inst,int offset)
{
    // 步骤1：获取 3D 视图控件（Glviewer）的位置和尺寸
    int x, y, width, height;
    x = ui.Glviewer->pos().x();       // Glviewer 在主窗口的X坐标
    y = ui.Glviewer->pos().y();       // Glviewer 在主窗口的Y坐标
    width = ui.Glviewer->width();     // Glviewer 宽度
    height = ui.Glviewer->height();   // Glviewer 高度

    // 步骤2：获取目标预览标签（label_pic）的尺寸（缩略图最终尺寸）
    int result_width = ui.label_pic->width();
    int result_height= ui.label_pic->height();

    // 步骤3：计算视图与目标尺寸的比例，实现等比例裁剪（避免拉伸）
    // 计算 Glviewer 有效区域（扣除 offset 边距）的宽高比
    float w_h=float(width-offset)/float(height-offset);
    // 计算目标标签的宽高比
    float ratio=(float)result_width/(float)result_height;

    int delatax=0;  // X轴裁剪偏移量（左右留白）
    int delatay=0;  // Y轴裁剪偏移量（上下留白）

    // 场景1：Glviewer 宽高比 > 目标宽高比 → 左右裁剪
    if(w_h>ratio)
    {
        // 计算X轴需裁剪的宽度，均分左右（保证居中）
        delatax= (float(width)-float(height)*ratio-offset)/2.0f;
    }
    // 场景2：Glviewer 宽高比 < 目标宽高比 → 上下裁剪
    else
    {
        // 计算Y轴需裁剪的高度，均分上下（保证居中）
        delatay=(float(height)-float(width)/ratio-offset)/2.0f;
    }

    // 步骤4：截取屏幕并裁剪、缩放，保存为模型实例的缩略图
    // QPixmap::grabWindow(0)：截取整个屏幕（0为桌面窗口句柄）
    // copy(x,y,w,h)：裁剪出 Glviewer 区域（扣除偏移和留白）
    // scaled(...)：缩放到目标标签尺寸（等比例，无拉伸）
    inst->pixmap = QPixmap::grabWindow(0).copy(
        x + delatax + offset/2,    // 裁剪起始X（Glviewer X + 留白 + 边距/2）
        y + delatay + offset/2,    // 裁剪起始Y（Glviewer Y + 留白 + 边距/2）
        width - 2*delatax - offset,// 裁剪宽度（扣除左右留白和边距）
        height - 2*delatay - offset// 裁剪高度（扣除上下留白和边距）
    ).scaled(result_width, result_height); // 缩放到目标尺寸

    // 注释行：备选方案——从3D视图直接获取模型截图（而非屏幕截取）
    // inst->pixmap = QPixmap::fromImage(pWorldView->GetInstancePIC(inst).scaled(result_width,result_height));
}



