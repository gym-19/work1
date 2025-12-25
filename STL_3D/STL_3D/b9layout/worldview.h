#ifndef WORLDVIEW_H
#define WORLDVIEW_H
//3D 视图窗口（Qt OpenGL Widget 封装）。
enum TOOL
{
    MODELSPIN,
    MODELORIENTATE,
    MODELSCALE,
    MODELMOVE,
    MODELSELECT,
    SUPPORTADD
};

enum VIEW_ANGLE
{
    VIEW_FREE,
    VIEW_TOP,
    VIEW_RIGHT,
    VIEW_FRONT,
    VIEW_BACK,
    VIEW_LEFT,
    VIEW_BOTTOM
};

#define MAX_CHAR 128

#include <QGLWidget>
#include <QtGui>
#include <QtOpenGL>
#include <QTime>
#include <QColor>
#include <QMessageBox>

#include "OS_GL_Wrapper.h"

class B9Layout;
class Slice;
class B9ModelInstance;
class MainWindow;
class B9Layout;
class Triangle3D;

class WorldView : public QGLWidget
{
    Q_OBJECT
 public:
     WorldView(QWidget *parent, B9Layout* main);
     ~WorldView();
     void SetLayerSlice(Slice* s);
     void SetLayerClipZ(double zMm, bool enable=true);

     // worldview.h  (class WorldView public:)
     struct GcodeLayerLines
     {
         QVector<float> vtx;   // x,y,z,x,y,z...  (GL_LINES)
         QVector<float> col;   // r,g,b,r,g,b...  (可选，不用颜色可不加)
     };
     void SetGcodePreviewData(const QVector<GcodeLayerLines>& layers);
     void SetGcodePreviewLayer(int layerIdx, bool cumulative=false);


     QTimer* pDrawTimer; //refreshes the 3d scene

     bool shiftdown; //public so that the mainwindow can alter these values easy.
     bool controldown;

     // [新增] 控制是否绘制原始STL模型
     void SetRenderInstances(bool render) { m_renderInstances = render; update(); }

     // [新增] 控制是否显示Gcode预览
     void SetEnableGcodePreview(bool enable) { m_enableGcodePreview = enable; update(); }

 public slots:
	void CenterView();
    void TopView();
    void RightView();
    void FrontView();
    void BackView();
    void LeftView();
    void BottomView();
	void PosDirView(QVector3D pos, QVector3D dir);/* Զ    ӵ */

	void SetBuildSize(QVector3D bsize);

    void SetPerpective(bool persp){perspective = persp;}
    void SetRevolvePoint(QVector3D point);
    void SetPan(QVector3D pan);
    void SetZoom(double zoom);
    void setXRotation(float angle);
    void setYRotation(float angle);
    void setZRotation(float angle);

    void UpdateTick();//called every 1/60th of a second by update timer. also refreshes the openGL Screen
    void UpdatePlasmaFence();//check if any instances are out of the build area and show fence.
    void UpdateVisSlice();
	
    void SetTool(TOOL tool); /*  ǰ    */
    TOOL GetTool();
    void ExitToolAction();//stops the using of tool while the mouse is moving.

public://GETS

    float deltaTime;//frame rate and delta time vars
	int isFirstCall;
	int isFirstCalldrawString;
    GLuint lists;
    QVector3D GetPan();
    float GetZoom();
    float model_apha;
    QVector3D GetRotation();

public: //Events
    QImage GetInstancePIC(B9ModelInstance* inst);
	bool RightMouseEnabled();
    void mousePressEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
    void wheelEvent(QWheelEvent *event);
    void keyPressEvent(QKeyEvent * event );
    void keyReleaseEvent(QKeyEvent * event );
    void UpdateSelectedBounds();
    //tools code
    void OnToolInitialAction(TOOL tool, QMouseEvent* event);
    void OnToolDragAction(TOOL tool, QMouseEvent* event);
    void OnToolReleaseAction(TOOL tool, QMouseEvent* event);
    void OnToolHoverMove(TOOL tool, QMouseEvent* event);

	bool rightmouseable;

 signals:

    void xRotationChanged(int angle);
    void yRotationChanged(int angle);
    void zRotationChanged(int angle);

 private://functions
    void initializeGL();
    void paintGL();
    void resizeGL(int width, int height);

    void ResetCamera(bool xrayon = false);
    void Draw2DPrint();
    void Draw3DPrint();
    void DrawSelfModle();
    void DrawMisc();//draw stuff...
	void DrawBuildArea();//draws the bounds of the build area.
	void DrawFences();//      ӡ  Χ
	void DrawInstances(); //draws all instances!
    void DrawVisualSlice();//draws the visual slice indicator.
	void DrawVisualSlice(double z);
	void drawString(const char* str, float scal = 1.0f);
    void DrawTexture();
    //xz
    void DrawGcodePreview();

    // [新增] 成员变量
    bool m_renderInstances = true; // 默认为true，显示模型
    // gcode 预览缓存（与 worldview.cpp 对齐）
    QVector<GcodeLayerLines> m_gcodeLayers;
    QVector3D m_gcodeCenter; // 【新增】存储 Gcode 模型的几何中心
    int  m_gcodeLayerIdx = -1;
    bool m_gcodeCumulative = true;
    bool m_enableGcodePreview = true;


    void loadGLTexture(QString Filename);
    //

    B9ModelInstance* SelectInstanceByScreen(QPoint pos);// quarrys the screen for an object at the pos,

    void Update3DCursor(QPoint pos);
    void Update3DCursor(QPoint pos, B9ModelInstance *trackInst);
    void Update3DCursor(QPoint pos, B9ModelInstance *trackInst, bool &isAgainstInst);
    QVector3D Get3DCursorOnScreen(QPoint pos, QVector3D hintPos, double standoff);

	unsigned int GetPickTriangleIndx(B9ModelInstance *inst, QPoint pos, int &hitype);//returns the triangle of any model that the user clicks on. success is returned.
    QVector3D GetPickOnTriangle(QPoint pos, B9ModelInstance *inst, unsigned int triIndx);
    QVector3D GetDrillingHit(QVector3D localBeginPosition, B9ModelInstance *inst, int &hitground, Triangle3D *&pTri,float viewRad=1);
    /*  ȡ ϲ     */
    QVector3D GetTopHit(QVector3D localBeginPosition, B9ModelInstance *inst, int &hitground, Triangle3D *&pTri);
	
public:
    //visual build size only - use project settings as actual size
    float buildsizex;
    float buildsizey;
    float buildsizez;

 private: //members
    //viewing vars
    float xRot;
    float yRot;
    float zRot;
    float xRotTarget;//target values for smooth transitions.
    float yRotTarget;
    float zRotTarget;

    double xClip;
    float camdist;
    float camdistTarget;
    VIEW_ANGLE currViewAngle;//"FREE", "TOP", "FRONT", etc
	bool perspective;

	QVector3D pan;
	QVector3D panTarget;
	QVector3D revolvePoint;
	QVector3D revolvePointTarget;

	GLuint texture[1];
	std::vector<unsigned int> spacesizeDispLists;
    bool hideNonActiveSupports;

    float lastFrameTime;

    QVector3D cursorPos3D;//true global position of cursor
    QVector3D cursorNormal3D;//
    QVector2D cursorPosOnTrackCanvas;//similar to pixel cords, but in real units in world.
    QVector3D cursorPreDragPos3D;
    QVector3D cursorPostDragPos3D;//TODO not yet implemented
    QVector3D PreDragInstanceOffset;
    QVector3D PreDragRotationOffsetData;//not really a cordinate just info.

	//tools/keys
    TOOL currtool;
	bool pandown;
	bool dragdown;

    //visual fence stuff
    bool fencesOn[5];
    float fenceAlpha;
    float supportAlpha;

    //mouse cords
    QVector2D mouseDeltaPos;
    QPoint mouseDownInitialPos;
	QPoint rightmouseDownInitialPos;
    QPoint mouseLastPos;

    // visual slice following
    Slice* pVisSlice = nullptr;
    Slice* pLayerSlice = nullptr;   // 当前要显示的“层切片”
    bool   showLayerSlice = false;  // 是否显示层切片
    // ===== Layer clip (逐层显示：隐藏当前层以上) =====
    double layerClipZ = 0.0;         // 当前裁剪高度（mm）
    bool   enableLayerClip = false;  // 是否启用裁剪




    //layout window pointer.
    B9Layout* pMain;
 };
 #endif
