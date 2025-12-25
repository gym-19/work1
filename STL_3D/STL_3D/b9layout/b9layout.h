//主窗口类，通常继承自 QMainWindow。
#ifndef B93D_H
#define B93D_H

#include <QtGui>
#include <QThread>
#include <QList>
#include "ui_b93dmain.h"          //  QtDesigner 生成的 UI 类
#include "worldview.h"            //  3D 视图
#include "modeldata.h"            //  模型数据容器
#include "about.h"                //  关于对话框
#include "loadingbar.h"           //  进度条弹窗
#include "support/utils/polygon.h"//  Cura 内核的多边形工具
#include "b9Modelstructure.h"     //  内置支撑/圆柱等几何体
// 状态机常量
#define  FREEMODE     0x00      //  空闲
#define  SLICEMODE    0x01         //  正在切片
// 简易单位转换
#define FLOAT2PERCENT  100.0f
#define PERCENT2FLOAT 0.01f

class B9Layout;
class B9LayoutProjectData;
class WorldView;
class ModelData;
class B9ModelInstance;
class Slice;

/* --------------------  2D 单层数据  -------------------- */
class PrintLayerPart
{
public:
    PrintLayerPart(void){}
    ~PrintLayerPart(void){}

    cura::Polygons outline;         //  外轮廓
    QList<cura::Polygons> insets;   //  内轮廓（多层）
    cura::Polygons infilllines;     // 填充线
};

/* --------------------  3D 打印路径  -------------------- */
class PrintData3DPart
{
public:
    PrintData3DPart(void){}
    ~PrintData3DPart(void){}
public:
    int type;// ← 类型（圆柱/圆台/斜面等）
    QList<QList<QVector3D>> part3D;//  三维折线序列
};

class PrintData3D
{
public:
    PrintData3D(void){}
    ~PrintData3D(void){}
public:
    QList<PrintData3DPart> data3D;//  多层/多零件
};




//主窗口类
class B9Layout : public QMainWindow
{
	Q_OBJECT

public:
    B9Layout(QWidget *parent = 0, Qt::WindowFlags flags = 0);
    ~B9Layout();

    /* ----  模型实例管理  ---- */
    std::vector<B9ModelInstance*> GetAllInstances();        // 所有实例（跨 ModelData）
    std::vector<B9ModelInstance*> GetSelectedInstances();   //  仅选中的实例
    std::vector<ModelData*> GetAllModelData(){return ModelDataList;}// ← 所有 ModelData
    std::vector<ModelData*> ModelDataList;                  //  实际容器
    B9LayoutProjectData* ProjectData(){return project;}     //  访问项目数据


signals:
    void eventHiding();         //  窗口隐藏时发射
    void progressadd1();        //进度条加1

public slots:

    /* ---------------  文件菜单  --------------- */
    int New();  //新工程
    QString Open(bool withoutVisuals = false); /*打开工程文件*/
    void Save(); //保存工程
    void SaveAs();//保存工程
	void Exit(); //退出程序

    /* ---------------  界面刷新  --------------- */
    void OnChangeTab(int idx); //tab键切换
    void UpdateExtentsUI();// ← 刷新打印尺寸显示

    void BuildInterface();// ← 动态拼装工具条
    void UpdateInterface();// ← 根据选中状态刷新 UI 可用性

    /* ---------------  模型变换  --------------- */
    void PushTranslations();//更新模型的显示信息     // 把 UI 数字推给实例
    void OnModelSpinSliderChanged(int val);//当用户调整数值滑块（spin slider）的数值时
    void OnModelSpinSliderReleased();      // 滑块释放后更新包围盒
    void LockScale(bool lock);             // 锁定等比缩放
    /* ---------------  工具切换  --------------- */
    void SetTool(TOOL toolname);//调用以下函数   //  统一入口

    //模型工具接口
    void SetToolModelSelect();
    void SetToolModelMove();
    void SetToolModelSpin();
    void SetToolModelOrientate();
    void SetToolModelScale();

    //用于在鼠标按下的工具操作中紧急退出
    void ExitToolAction(); // ← 强制退出当前工具
    /* ---------------  辅助显示  --------------- */
    //轮廓辅助工具
    void OnToggleContourAid(bool tog);
    bool ContourAidEnabled();

    //xray vision   X光视觉
    void OnXRayChange(int val);
    float XRayPercentage();
	void OnToggleZDir(bool tog);
	bool ZDirEnabled();
    float getCurrentX();

	bool ModelAphaEnabled();
	void SetModelApha(bool a);
    /* ---------------  模型管理  --------------- */
	//model
    B9ModelInstance* AddModel(QString filepath = "", bool bypassVisuals = false);
    B9ModelInstance* AddLocal(QString filepath);
	void RemoveAllInstances();
    void CleanModelData();//cleans andy modeldata that does not have a instance!
	void AddTagToModelList(QListWidgetItem* item);

    B9ModelInstance* FindInstance(QListWidgetItem* item);//given a item you can find the connected instance
    /* ---------------  选择集  --------------- */
	//selection
	void RefreshSelectionsFromList();//searches through all active listitems and selects their corresponding instance;
    void Select(B9ModelInstance* inst);//selects the given instance
    void DeSelect(B9ModelInstance* inst);//de-selects the given instance
    void SelectOnly(B9ModelInstance* inst);//deselects eveything and selects only the instance
    void DeSelectAll();//de-selects all instances
	void SetSelectionPos(double x, double y, double z, int axis = 0);
    void SetSelectionRot(QVector3D newRot);
    void SetSelectionScale(double x, double y, double z, int axis = 0);
    void SetSelectionFlipped(bool flipped);
    /* ---------------  快捷放置  --------------- */
	void DropSelectionToFloor();
    void DropSelectionToTop();
    void DropSelectionToCenter();
    void ResetSelectionRotation();
    void DuplicateSelection();
    void MakeOrder(B9ModelInstance* target);    //  自动排班
    void DeleteSelection();//delete whatever is selected - support or instance..
	void DeleteSelectedInstances();
    /* ---------------  切片相关  --------------- */
    void ReadfromFile(int pencent=20);// ← 读引擎结果
    void SetTriColor(bool s);// ← 切片前临时 STL
    void SetSupportMode(bool tog);//为选中实例的编辑支持完成所有初始化。当点击标签页或菜单项时，可默认存在一个选中实例

    //若在支持模式下编辑实例，则返回一个有效的实例对象
    B9ModelInstance* SupportModeInst();

    //slicing       切片
    void CancelSlicing(); //与进度条关联，用于停止切片操作

    /* ---------------  导出  --------------- */
    void DlgExportToSTL();//另存为stl文件
    void PromptExportToSTL();//导出切片的stl文件
    bool ExportToSTL(QString filename);// ← 实际写出
    /* ---------------  事件重写  --------------- */
    //events
    void keyPressEvent(QKeyEvent * event );
    void keyReleaseEvent(QKeyEvent * event );
    void mouseReleaseEvent(QMouseEvent * event);
    void mousePressEvent(QMouseEvent * event);
private slots:
    /* ---------------  引擎进程  --------------- */
    void readoutput(); /*读取外部程序的标准输出*/
    void processError(QProcess::ProcessError error);
    void processState(QProcess::ProcessState state);
    void processFinished(int exitcode,QProcess::ExitStatus state);
    void SliceTab();//转到切片tab	

    /* ---------------  UI 控件自动槽  --------------- */
    //void on_comboBox_activated(const QString &arg1); //层厚
	void on_actionHelp_triggered(); /*帮助按钮*/
    void VersionAbout();	/*关于*/
	void on_actionE_2_triggered(); /*语言切换*/
	void on_actionChinese_triggered();

    void on_horizontalSlider_sliderMoved(int position);//改变支撑Z轴高度
	void on_checkBox_Flip_clicked(bool checked);//镜像

	void on_savelayout_clicked();	/*保存布局*/
    void on_machinetype_currentIndexChanged(const QString &arg1); //设备型号切换


    /* ---------------  内置模型页  --------------- */
    void Translate_to_Floor();
    void Translate_to_Center();
    void Translate_to_Top();
    void Apply_TypeChange();
    bool IsTypeChecked(){return print_type>-1;}//  是否启用了内置模型

    /* ---------------  2D/3D 打印数据  --------------- */
    void AddPrintData(); //添加二维打印数据
    bool readInput2DData(QString filename);
    void ClearPrintData(); //清除打印数据
    void Compute3DPrintData(); //计算三维数据         // ← 投影到圆柱/圆锥等
    void Export3DPrintData(); //导出三维打印数据

    // ===== Layer Slice Preview (Step 1) =====
    void ClearLayerSlices();
    void BuildLayerSlicesFromSelection();   // 从 GetSelectedInstances() 生成每层 Slice
    void ShowLayerSlice(int idx);           // 切换显示到 idx 层

    public slots:
    void OnClickSliceButton();              // pushButtonslice
    void OnLayerSliderChanged(int v);       // horizontalSlider_layer (或你改名后的滑条)


    void Engine_calculation();
    void typechanged(int t); // ← 内置模型类型切换
    void Save2DPrintData(QString filename);
    bool myUTF8ToUnicode(const char* UTF8, wchar_t* strUnicode);

public:
    int CurrentState; /*外部程序目前状态*/
    bool isBusy; /*是否忙碌*/
    LoadingBar* loadbar; /*进度条*/
    bool copyFileToPath(QString sourceDir, QString toDir, bool coverFileIfExist);/*文件拷贝*/
    void SaveScreenToImg(B9ModelInstance* inst,int offset=20);
    /* ---------------  打印数据  --------------- */
    QString filetype;
    QList<PrintLayerPart>printdata;     //  2D 层数据
    QList<PrintLayerPart>coverprintdata;//  覆盖模式用

    // ===== Layer Slice Preview (Step 1) =====
    QVector<Slice*> layerSlices;
    int currentLayerIndex = 0;
    double layerHeightMm = 0.10;   // mm，默认层高（会从 UI lineEditLayerwidth 读取）
    double sliceZMinMm = 0.0;
    double sliceZMaxMm = 0.0;
    B9ModelInstance* slicePreviewInst = nullptr;
    bool slicePrepared = false;

    // ===== Gcode Layer Info (Step 2) =====
    QVector<double> gcodeLayerZ;          // 每一层对应的 Z(mm)
    int gcodeLayerCount = 0;
    bool gcodeLayerReady = false;         // 是否已从 out.gcode 成功解析

    bool BuildGcodeLayerZ(const QString& gcodePath);  // 解析 out.gcode，填充 gcodeLayerZ
    bool BuildGcodePreviewLayers(const QString& gcodePath, QVector<WorldView::GcodeLayerLines>& outLayers);

    void ShowGcodeLayer(int idx);                    // slider 拖动时调用：更新 label + clipZ



    PrintData3D OPS;                    //  3D 路径结果
    /* ---------------  内置模型  --------------- */
    B9ModelStructure selfmodel;         //  圆柱/圆锥/斜面等
    int print_type=-1;                  //  当前选中的内置类型
    float type_center_x=0,type_center_y=0,type_center_z=0,type_rotate=0;
    float type_r=10,type_xiejiao=0;     //  半径、斜角参数
private:
    Ui::B9Layout ui;                      //  QtDesigner 生成的 UI 类
        WorldView* pWorldView;                //  3D 视图
        QSlider* pXRaySlider;                 //  X-Ray 滑块
        B9LayoutProjectData* project;         //  项目数据管理
        Abouot * about_dialog;                //  关于框
        QProcess* keyboard_Process;           //  CuraEngine 进程
        bool cancelslicing;                   //  用户取消标志

        QString fileSavePath;                 //  导出路径缓存

        /* ---------------  支撑模式  --------------- */
        B9ModelInstance* currInstanceInSupportMode; // 当前支撑实例
        TOOL oldTool;                         //  进入支撑前的工具
        bool useContourAid;                   //  轮廓辅助线
        float xRayPercentage;                 //  切片深度百分比
        bool useZdirVision;                   //  是否启用 X-Ray 切片
        bool useApha;                         //  模型半透明
        float tx,ty,tz;                       //  缩放缓存
        int current_x;                        //  X 偏移（未用）
        float model_apha;                     //  透明度系数

        /* ---------------  事件重写  --------------- */
        void hideEvent(QHideEvent *event);
        void showEvent(QShowEvent *event);
        void closeEvent(QCloseEvent * event);
        void contextMenuEvent(QContextMenuEvent *event); //  右键菜单






};

#endif // B93D_H
