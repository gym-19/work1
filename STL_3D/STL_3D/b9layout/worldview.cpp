#include "geometricfunctions.h"
#include "math.h"
#include "worldview.h"
#include "b9layoutprojectdata.h"
#include "b9modelinstance.h"
#include "slice.h"
#include "filedefine.h"


QColor backgroundcolor_mode= QColor(233, 234, 236);

#define MELD_DIST_SUPP MM2INT(10)

#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE  0x809D
#endif


WorldView::WorldView(QWidget *parent, B9Layout* main) :
    QGLWidget(parent)
{
    pMain = main; /*父窗口*/

    xRot = 270.0f;
    yRot = 0.0f;
    zRot = 0.1f;
    xRotTarget = 270.0f;
    yRotTarget = 0.0f;
    zRotTarget = 0.1f;
    currViewAngle = VIEW_FREE;
    camdist = 300.0f;
    camdistTarget = 300.0f;

    QSettings* psetting = new QSettings("./config/current"+CONFIG_TYPE, QSettings::IniFormat);
    psetting->beginGroup("slice");
    model_apha = psetting->value("model_apha").toInt() / 100.0;
    psetting->endGroup();

    isFirstCall = 1;
    isFirstCalldrawString = 1;

    deltaTime = 16.66;//milliseconds per frame.
    lastFrameTime = QTime::currentTime().msec();

    pan = QVector3D(0,0,0);//set pan to center of build area.
    panTarget = QVector3D(0,0,0);
    revolvePoint = QVector3D(0,0,0);
    cursorPos3D = QVector3D(0,0,0);
    cursorNormal3D = QVector3D(0,0,0);
    cursorPreDragPos3D = QVector3D(0,0,0);
    cursorPostDragPos3D = QVector3D(0,0,0);
    rightmouseable = false;
    perspective = false;
    hideNonActiveSupports = false;

    //tools/keys
    currtool = MODELSELECT;
    shiftdown = false;
    controldown = false;
    dragdown = false;
    pandown = 0;

    /*获取平台尺寸*/
    SetBuildSize(pMain->ProjectData()->GetBuildSpace());
    qDebug()<<tr("x = %1 y = %2 z=%3").arg(buildsizex).arg(buildsizey).arg(buildsizez);

    //visual fence
    fencesOn[0] = false;
    fencesOn[1] = false;
    fencesOn[2] = false;
    fencesOn[3] = false;
    fencesOn[4] = false;

    pVisSlice = NULL;

    /*画图更新*/
    pDrawTimer = new QTimer();
    connect(pDrawTimer, SIGNAL(timeout()), this, SLOT(UpdateTick()));
    pDrawTimer->start(deltaTime);//aim for 60fps.

    setFocusPolicy(Qt::ClickFocus);
    setMouseTracking(true);

    //	loadGLTexture(".\textures\jh.bmp");

}

WorldView::~WorldView()
{
    delete pDrawTimer;
}

static void qNormalizeAngle(float &angle)
{
    while (angle < 0)
        angle += 360;
    while (angle >= 360 )
        angle -= 360;
}


///////////////////////////////////////
//Public Slots
///////////////////////////////////////
void WorldView::setXRotation(float angle)
{
    qNormalizeAngle(angle);

    if(angle < 180)
    {
        return;
    }

    if (angle != xRotTarget)
    {

        xRotTarget = angle;
        emit xRotationChanged(angle);
    }
}
void WorldView::setYRotation(float angle)
{
    //qNormalizeAngle(angle);
    if (angle != yRotTarget)
    {
        yRotTarget = angle;
        emit yRotationChanged(angle);
    }
}
void WorldView::setZRotation(float angle)
{
    //qNormalizeAngle(angle);
    if (angle != zRotTarget)
    {
        zRotTarget = angle;
        emit zRotationChanged(angle);
    }
}

void WorldView::PosDirView(QVector3D pos, QVector3D dir)
{
    qNormalizeAngle(xRotTarget);
    qNormalizeAngle(xRot);
    qNormalizeAngle(zRot);
    if (dir.y() == 0 && dir.x() == 0)
    {
        if (dir.z() > 0)xRotTarget = 360;
        else if (dir.z() < 0)xRotTarget = 180;
    }
    else xRotTarget = 180 + 90 + qAtan2(dir.z(),
                                        qSqrt(dir.y()*dir.y() + dir.x()*dir.x())) * 180 / M_PI;


    if (dir.x() > 0)
    {
        zRotTarget = 180 + 90 - qAtan2(dir.y(), qFabs(dir.x()) )* 180 / M_PI;
    }
    else if (dir.x() < 0)
    {
        zRotTarget = 90 + qAtan2(dir.y(), qFabs(dir.x())) * 180 / M_PI;
    }
    else//(dir.x() == 0)
    {
        if (dir.y() > 0)zRotTarget = 180;
        else if(dir.y() < 0)zRotTarget = 0;
    }
}

void WorldView::CenterView()
{
    panTarget = QVector3D(0,pMain->ProjectData()->GetBuildSpace().z()/4,0);//set pan to center of build area.
    camdistTarget = 200;
    qNormalizeAngle(xRotTarget);
    qNormalizeAngle(xRot);
    qNormalizeAngle(zRot);
    xRotTarget = 180+90+45;
    zRotTarget = 45.0f;
}

void WorldView::TopView()
{
    panTarget = QVector3D(0, 0, 0);
    qNormalizeAngle(xRotTarget);
    qNormalizeAngle(xRot);
    qNormalizeAngle(zRot);
    xRotTarget = 360;
    zRotTarget = 0.1f;
    currViewAngle = VIEW_TOP;
}
void WorldView::RightView()
{
    //	panTarget = QVector3D(0, pMain->ProjectData()->GetBuildSpace().z() / 2.0, 0);
    qNormalizeAngle(xRotTarget);
    qNormalizeAngle(xRot);
    qNormalizeAngle(zRot);
    xRotTarget = 180.0 + 90;
    zRotTarget = 180 + 90.0;
    currViewAngle = VIEW_RIGHT;
}
void WorldView::FrontView()
{
    //	panTarget = QVector3D(0, pMain->ProjectData()->GetBuildSpace().z() / 2.0, 0);
    qNormalizeAngle(xRotTarget);
    qNormalizeAngle(xRot);
    qNormalizeAngle(zRot);
    xRotTarget = 180+90;
    zRotTarget = 0.1f;
    currViewAngle = VIEW_FRONT;
}
void WorldView::BackView()
{
    //	panTarget = QVector3D(0, pMain->ProjectData()->GetBuildSpace().z() / 2.0, 0);
    qNormalizeAngle(xRotTarget);
    qNormalizeAngle(xRot);
    qNormalizeAngle(zRot);
    xRotTarget = 180+90;
    zRotTarget = 180.0f;
    currViewAngle = VIEW_BACK;
}
void WorldView::LeftView()
{
    //	panTarget = QVector3D(0, pMain->ProjectData()->GetBuildSpace().z() / 2.0, 0);
    qNormalizeAngle(xRotTarget);
    qNormalizeAngle(xRot);
    qNormalizeAngle(zRot);
    xRotTarget = 180+90;
    zRotTarget = 180.0 - 90;
    currViewAngle = VIEW_LEFT;
}
void WorldView::BottomView()
{
    panTarget = QVector3D(0, 0, 0);
    qNormalizeAngle(xRotTarget);
    qNormalizeAngle(xRot);
    qNormalizeAngle(zRot);
    xRotTarget = 180;
    zRotTarget = 0.1f;
    currViewAngle = VIEW_BOTTOM;
}

void WorldView::SetRevolvePoint(QVector3D point)
{
    revolvePointTarget = point;
}
void WorldView::SetPan(QVector3D pan)
{
    panTarget = pan;
}
void WorldView::SetZoom(double zoom)
{
    camdistTarget = zoom;
}

void WorldView::SetBuildSize(QVector3D bsize)
{
    buildsizex = bsize.x();
    buildsizey = bsize.y();
    buildsizez = bsize.z();
    isFirstCall = 1;
}

//called by timer - draws the world and updates cool visual transitions
//no serious updating should happen here
/*图像定期更新*/
void WorldView::UpdateTick()
{   
    float dt = QTime::currentTime().msec() - lastFrameTime;
    if(dt > 0)
        deltaTime = dt; //间隔时间
    lastFrameTime = QTime::currentTime().msec();

    /*是否超过打印范围*/
    UpdatePlasmaFence();
    bool anyFenceOn = (fencesOn[0] || fencesOn[1] || fencesOn[2] || fencesOn[3]);
    if(anyFenceOn)
        fenceAlpha = 0.3f;
    else
        fenceAlpha = 0.0f;

    if(xRot < 200 && xRot >= 180)
    {
        supportAlpha = ((xRot-180)/20.0);
        if(supportAlpha < 0.1)
            supportAlpha = 0.1f;
    }
    else
        supportAlpha = 1.0;

    //always normalize all angles to 0-360
    //qNormalizeAngle(xRotTarget);
    qNormalizeAngle(yRotTarget);
    qNormalizeAngle(zRotTarget);
    qNormalizeAngle(xRot);
    qNormalizeAngle(yRot);
    qNormalizeAngle(zRot);
    if((zRotTarget - zRot) < -180)
        zRotTarget = zRotTarget + 360;
    if((zRot - zRotTarget) < -180)
        zRot = zRot + 360;
    xRot = xRot + ((xRotTarget - xRot)/5.0);
    yRot = yRot + ((yRotTarget - yRot)/5.0);
    zRot = zRot + ((zRotTarget - zRot)/5.0);
    camdist = camdist + (camdistTarget - camdist)/5.0;
    pan = pan + (panTarget - pan)/2.0;
    revolvePoint = revolvePoint + (revolvePointTarget - revolvePoint)/2.0;

    //update visual slice
    if (pMain->SupportModeInst()&& pMain->ContourAidEnabled())
        UpdateVisSlice();
    //actual draw (and flip buffers internally)
    glDraw();
}
void WorldView::SetTool(TOOL tool)
{
    currtool = tool;
}
TOOL WorldView::GetTool()
{
    return currtool;
}

void WorldView::ExitToolAction()
{
    dragdown = false;
    shiftdown = false;
    controldown = false;
}


////////////////////////////////////////////////////////
//Public Gets
//////////////////////////////////////////////////////////////


QVector3D WorldView::GetPan()
{
    return panTarget;
}

float WorldView::GetZoom()
{
    return camdistTarget;
}
QVector3D WorldView::GetRotation()
{
    return QVector3D(xRotTarget,yRotTarget,zRotTarget);
}

//Private
void WorldView::initializeGL()
{
    glShadeModel(GL_SMOOTH); // Enable smooth shading
    qglClearColor(backgroundcolor_mode); //背景颜色

    glDepthFunc( GL_LEQUAL );
    glHint( GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST );

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_NORMALIZE);
    glEnable(GL_LINE_SMOOTH);

    glEnable ( GL_COLOR_MATERIAL );
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    glBlendFunc(GL_DST_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    static GLfloat lightPosition0[4] = { 4000.0, 4000.0, 4000.0, 1.0 }; //灯光位置

    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition0);
}

void WorldView::drawString(const char* str,float scal)
{      
    if(isFirstCalldrawString) // 如果是第一次调用，执行初始化ll
    {
        isFirstCalldrawString = 0; // 为每一个ASCII字符产生一个显示列表ll
        lists = glGenLists(MAX_CHAR); // 申请MAX_CHAR个连续的显示列表编号ll
        wglUseFontBitmaps(wglGetCurrentDC(), 0, MAX_CHAR, lists);// 把每个字符的绘制命令都装到对应的显示列表中ll
    }

    for (; *str != '\0'; ++str) // 调用每个字符对应的显示列表，绘制每个字符ll
        glCallList(lists + *str);
}
/*opengl绘制窗口*/
void WorldView::paintGL()
{
    if (this->paintEngine()->type() != QPaintEngine::OpenGL2)
    {
        qWarning("OpenGLScene: drawBackground needs a QGLWidget to be set as viewport on the graphics view");
        return;
    }
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);	//要清除之前的深度缓存

    ResetCamera(false); /*视野调整*/
    if (pMain->ModelAphaEnabled())
    {
        DrawBuildArea(); /*先绘制框架，使其始终显示*/
        DrawFences();
    }

    DrawMisc(); //画添加支撑的法线

    Draw2DPrint(); //显示打印数据

    Draw3DPrint(); //显示打印数据

    // ===== Layer clip: 只显示 z <= layerClipZ 的模型 =====
    if (enableLayerClip)
    {
        // 保留 z <= layerClipZ:
        // 平面：z - layerClipZ <= 0  =>  0*x + 0*y + 1*z + (-layerClipZ) <= 0
        GLdouble eqn[4] = { 0.0, 0.0, -1.0, layerClipZ };

        glClipPlane(GL_CLIP_PLANE0, eqn);
        glEnable(GL_CLIP_PLANE0);
    }
    else
    {
        glDisable(GL_CLIP_PLANE0);
    }

    if (m_renderInstances)
    {
        if(pMain->print_type>=0 && pMain->print_type<=5)
            DrawSelfModle(); /*内置模型*/
        else
            DrawInstances(); /*模型及支撑等*/
    }

    // 只调用一次：画 0..当前层累计的 gcode 轨迹
    DrawGcodePreview();

    if (!pMain->ModelAphaEnabled())
    {
        DrawBuildArea();
        DrawFences();
    }

    // 只 disable 一次
    glDisable(GL_CLIP_PLANE0);


}
void WorldView::SetLayerSlice(Slice* s)
{
    pLayerSlice = s;
    showLayerSlice = (s != nullptr);
    update();
}

void WorldView::SetLayerClipZ(double zMm, bool enable)
{
    layerClipZ = zMm;
    enableLayerClip = enable;
    update();
}

//xz
// === worldview.cpp ===

void WorldView::SetGcodePreviewData(const QVector<GcodeLayerLines>& layers)
{
    m_gcodeLayers = layers;

    // 初始化为极大/极小值
    float minX = 10000.0f, maxX = -10000.0f;
    float minY = 10000.0f, maxY = -10000.0f;
    bool hasData = false;

    // 遍历所有层
    for(const auto& layer : layers)
    {
        const QVector<float>& v = layer.vtx;
        const QVector<float>& c = layer.col;

        bool hasColor = (c.size() == v.size());

        // 遍历所有顶点 (x,y,z)
        for(int k = 0; k + 2 < v.size(); k += 3)
        {
            float x = v[k];
            float y = v[k+1];

            // 【核心修复逻辑】
            // 如果线条是灰色的 (0.5, 0.5, 0.5)，说明它是起始代码或擦嘴线，
            // 我们不希望它影响模型的居中，所以跳过它。
            if (hasColor)
            {
                // 判断颜色是否接近灰色 (允许 0.01 的误差)
                if (qAbs(c[k] - 0.5f) < 0.01f &&
                    qAbs(c[k+1] - 0.5f) < 0.01f &&
                    qAbs(c[k+2] - 0.5f) < 0.01f)
                {
                    continue; // 跳过灰色顶点，不参与中心计算
                }
            }

            // 更新包围盒
            if(x < minX) minX = x;
            if(x > maxX) maxX = x;
            if(y < minY) minY = y;
            if(y > maxY) maxY = y;
            hasData = true;
        }
    }

    if(hasData)
    {
        // 计算仅包含主体模型的几何中心
        m_gcodeCenter.setX((minX + maxX) / 2.0f);
        m_gcodeCenter.setY((minY + maxY) / 2.0f);
        m_gcodeCenter.setZ(0);
    }
    else
    {
        m_gcodeCenter = QVector3D(0,0,0);
    }

    update();
}



void WorldView::SetGcodePreviewLayer(int layerIdx, bool cumulative)
{
    m_gcodeLayerIdx = layerIdx;
    m_gcodeCumulative = cumulative;
    update();
}




void WorldView::resizeGL(int width, int height)
{
    glViewport(0,0,width,height);
}

/*视野位置角度调整*/
void WorldView::ResetCamera(bool xrayon)
{
    //perpective/ortho/xray stuff!
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();//restores default matrix.
    double nearClip;
    if(perspective)
    {
        nearClip = 1;
        gluPerspective(30,double(width())/height(),nearClip,5500);
    }
    else
    {

        float aspRatio = float(this->width())/this->height();
        nearClip = 0.1;

        glOrtho(-(camdist / 120.0)*aspRatio*102.4 / 2,
                (camdist / 120.0)*aspRatio*102.4 / 2,
                -(camdist / 120.0)*102.4 / 2,
                (camdist / 120.0)*102.4 / 2,
                nearClip,
                5500);
    }
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();


    if (perspective)
        glTranslatef(0.0, 0.0, -camdist);//step back amount
    else
        glTranslatef(0.0, 0.0, -400.0);//step back amount

    glTranslatef(pan.x(), -pan.y(), 0); //移到中心

    glRotatef(xRot, 1.0, 0.0, 0.0);  //绕中心旋转
    glRotatef(yRot, 0.0, 1.0, 0.0);
    glRotatef(zRot, 0.0, 0.0, 1.0);

    glTranslatef(-revolvePoint.x(), -revolvePoint.y(), -revolvePoint.z());

    if (pMain->ZDirEnabled())
    {
        //zClip = (pMain->SupportModeInst()->GetMaxBound().z() - pMain->SupportModeInst()->GetMinBound().z()+ pMain->getCurrentZ())*(pMain->XRayPercentage());
        xClip = (pMain->SupportModeInst()->GetMaxBound().x() - pMain->SupportModeInst()->GetMinBound().x())*(pMain->XRayPercentage()-0.5);
        //  y=0所在平面，也即过三维坐标系原点的x，z所在平面 ，因为y的系数为正数，故取物体上半部分。
        GLdouble eqn[4] = { -1.0, 0.0, 0.0, xClip };
        glClipPlane(GL_CLIP_PLANE1, eqn);
        glEnable(GL_CLIP_PLANE1);
    }
}

void WorldView::Draw2DPrint()
{
    //   if(currtool == "SUPPORTADD")
    {
        float width = 1.0f;
        glDisable(GL_LIGHTING);
        glPushMatrix();
        glColor3f(0.0f,1.0f,0.0f);
        glLineWidth(width);
        for(int i=0;i<pMain->printdata.size();i++)
        {
            PrintLayerPart  onepart =pMain->printdata[i];
            for(int j=0;j<onepart.outline.size();j++)
            {
                if(onepart.outline[j].size()==1)
                {
                    glBegin(GL_POINTS);
                    glVertex3f(INT2MM(onepart.outline[j][0].X),INT2MM(onepart.outline[j][0].Y), buildsizez);
                    glEnd();
                }
                else
                {
                    for(int k=1;k<onepart.outline[j].size();k++)
                    {
                        glBegin(GL_LINES);
                        glVertex3f(INT2MM(onepart.outline[j][k-1].X),INT2MM(onepart.outline[j][k-1].Y), buildsizez);
                        glVertex3f(INT2MM(onepart.outline[j][k].X),INT2MM(onepart.outline[j][k].Y), buildsizez);
                        glEnd();
                    }
                }
            }
            for(int j=0;j<onepart.infilllines.size();j++)
            {
                for(int k=1;k<onepart.infilllines[j].size();k++)
                {
                    glBegin(GL_LINES);
                    glVertex3f(INT2MM(onepart.infilllines[j][k-1].X),INT2MM(onepart.infilllines[j][k-1].Y), buildsizez);
                    glVertex3f(INT2MM(onepart.infilllines[j][k].X),INT2MM(onepart.infilllines[j][k].Y), buildsizez);
                    glEnd();
                }
            }
        }

        glLineWidth(1.0f);
        glPopMatrix();

        //        //绘制像素
        //         glDrawPixels(imagewidth,imageheight,GL_BGR_EXT,GL_UNSIGNED_BYTE,pixeldata);
        glEnable(GL_LIGHTING);
    }
}

void WorldView::Draw3DPrint()
{
    //qDebug()<<"Draw3DPrint";
    if(pMain->isBusy == false && pMain->OPS.data3D.size()>0)
    {
        float width = 1.0f;
        glDisable(GL_LIGHTING);
        glPushMatrix();
        glColor3f(1.0f,0.0f,0.0f);
        glLineWidth(width);
        for (int i=0; i<pMain->OPS.data3D.size(); i++) /* 生成支撑 并 添加到显示列表 */
        {
            for(int j=0;j<pMain->OPS.data3D[i].part3D.size();j++)
            {
                for(int k=1;k<pMain->OPS.data3D[i].part3D[j].size();k++)
                {
                    glBegin(GL_LINES);
                    glVertex3f(pMain->OPS.data3D[i].part3D[j][k-1].x(),pMain->OPS.data3D[i].part3D[j][k-1].y(),pMain->OPS.data3D[i].part3D[j][k-1].z());
                    glVertex3f(pMain->OPS.data3D[i].part3D[j][k].x(),pMain->OPS.data3D[i].part3D[j][k].y(),pMain->OPS.data3D[i].part3D[j][k].z());
                    glEnd();
                }
            }
        }
        glLineWidth(1.0f);
        glPopMatrix();
        glEnable(GL_LIGHTING);
    }
    //qDebug()<<"Draw3DPrint over";
}

void WorldView::DrawMisc()
{
    //show the cursor position
    if(currtool == SUPPORTADD)
    {
        float width = 1.0f;
        glDisable(GL_LIGHTING);
        glPushMatrix();

        if (cursorNormal3D.z() >= 0)
        {
            glColor3f(0.0f,1.0f,0.0f);
            cursorNormal3D.normalize();
            glLineWidth(width);
            glBegin(GL_LINES);
            glVertex3f(cursorPos3D.x(), cursorPos3D.y(), cursorPos3D.z());
            glVertex3f(cursorPos3D.x(), cursorPos3D.y(), buildsizez );
            glEnd();
            glLineWidth(1.0f);

            glColor3f(1.0f,0.0f,1.0f);
            glRasterPos3f(cursorPos3D.x(), cursorPos3D.y(), buildsizez);
            drawString(( " X"+QString::number(cursorPos3D.x(),'f',1)
                         +" Y"+QString::number(cursorPos3D.y(),'f',1)
                         +" Z"+QString::number(cursorPos3D.z(),'f',1))
                       .toStdString().c_str());
        }
        glPopMatrix();
        glEnable(GL_LIGHTING);
    }
}

void  WorldView::DrawVisualSlice()
{
    if(pVisSlice == NULL)
        return;

    if(supportAlpha < 0.5)
        glDisable(GL_DEPTH_TEST);

    glDisable(GL_LIGHTING);

    glPushMatrix();
    glColor3f(0.8, 0.8, 0.8);
    pVisSlice->RenderOutlinesX(pVisSlice->realXmm);
    glPopMatrix();

    if(supportAlpha < 0.5)
        glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void  WorldView::DrawVisualSlice(double x)
{
    if (pVisSlice == NULL)
        return;

    if (supportAlpha < 0.5)
        glDisable(GL_DEPTH_TEST);

    glDisable(GL_LIGHTING);

    glPushMatrix();
    glColor3f(1, 0, 0);
    pVisSlice->RenderOutlinesX(x);
    glPopMatrix();

    if (supportAlpha < 0.5)
        glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}
void WorldView::loadGLTexture(QString Filename)
{
    QImage image(Filename);
    image = image.convertToFormat(QImage::Format_RGB888);
    image = image.mirrored();

    glEnable(GL_TEXTURE_2D);       // Enable Texture Mapping ( NEW )
    glGenTextures(1, &texture[0]);
    glBindTexture(GL_TEXTURE_2D, texture[0]);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB,
                 image.width(), image.height(), 0, GL_RGB, GL_UNSIGNED_BYTE,
                 image.bits());

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);	// 线形滤波ll
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);	// 线形滤波ll
}
void WorldView::DrawTexture()
{	
    glPushMatrix();
    glDisable(GL_LIGHTING);
    glBindTexture(GL_TEXTURE_2D, texture[0]);
    glNormal3f(0, 0, 1);
    glBegin(GL_QUADS);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(0, 0,5);    // Top Right Of The Texture and Quad
    glTexCoord2f(0.0f, 1.0f); glVertex3f(buildsizex, 0, 5);    // Top Left Of The Texture and Quad
    glTexCoord2f(0.0f, 0.0f); glVertex3f(buildsizex,   buildsizey, 5);    // Bottom Left Of The Texture and Quad
    glTexCoord2f(1.0f, 0.0f); glVertex3f(0,  buildsizey, 5);    // Bottom Right Of The Texture and Quad
    glEnd();
    glEnable(GL_LIGHTING);
    glPopMatrix();
}

void WorldView::DrawFences()
{
    GLfloat offset = 0.1f;
    glPushMatrix();
    glTranslatef(-buildsizex / 2, -buildsizey / 2, 0);
    glEnable(GL_BLEND);
    glEnable(GL_LIGHTING);
    //z-
    {
        if (fencesOn[4] && !pMain->SupportModeInst())
        {
            glColor4f(1.0f, 0.0f, 0.0f, 0.5f);
            glNormal3f(0, 0, -1);

            glBegin(GL_TRIANGLES);
            glVertex3f(buildsizex, offset, -offset);
            glVertex3f(buildsizex, buildsizey, -offset);
            glVertex3f(offset, buildsizey, -offset);
            glEnd();

            glBegin(GL_TRIANGLES);
            glVertex3f(buildsizex, offset, -offset);
            glVertex3f(offset, buildsizey, -offset);
            glVertex3f(offset, offset, -offset);
            glEnd();
        }
        else
        {
            glColor4f(0.9375f, 0.9375f, 0.9375f, 0.5f);
        }
    }
    if (!pMain->SupportModeInst())
    {
        //draw plasma fences!
        glColor4f(fenceAlpha * 2, 0.0f, 0.0f, fenceAlpha);
        glDisable(GL_CULL_FACE);
        glDisable(GL_LIGHTING);
        //X+ fence
        if (fencesOn[0])
        {
            glNormal3f(1, 0, 0);
            glBegin(GL_QUADS);
            glVertex3f(buildsizex, 0, 0);
            glVertex3f(buildsizex, buildsizey, 0);
            glVertex3f(buildsizex, buildsizey, buildsizez);
            glVertex3f(buildsizex, 0, buildsizez);
            glEnd();
        }
        //X- fence
        if (fencesOn[1])
        {
            glNormal3f(1, 0, 0);
            glBegin(GL_QUADS);
            glVertex3f(0, 0, 0);
            glVertex3f(0, buildsizey, 0);
            glVertex3f(0, buildsizey, buildsizez);
            glVertex3f(0, 0, buildsizez);
            glEnd();
        }
        //Y+
        if (fencesOn[2])
        {
            glNormal3f(1, 0, 0);
            glBegin(GL_QUADS);
            glVertex3f(0, buildsizey, 0);
            glVertex3f(buildsizex, buildsizey, 0);
            glVertex3f(buildsizex, buildsizey, buildsizez);
            glVertex3f(0, buildsizey, buildsizez);
            glEnd();
        }
        //Y-
        if (fencesOn[3])
        {
            glNormal3f(1, 0, 0);
            glBegin(GL_QUADS);
            glVertex3f(0, 0, 0);
            glVertex3f(buildsizex, 0, 0);
            glVertex3f(buildsizex, 0, buildsizez);
            glVertex3f(0, 0, buildsizez);
            glEnd();
        }
        glEnable(GL_LIGHTING);
        glEnable(GL_CULL_FACE);
    }

    glDisable(GL_BLEND);
    glPopMatrix();
}

//*网格 坐标系*/
void WorldView::DrawBuildArea()
{
    glPushMatrix();
    glDisable(GL_LIGHTING);
    glTranslatef(-buildsizex / 2, -buildsizey / 2, 0);
    if (isFirstCall)
    {
        //first lets free up existing display lists if there are any
        for (int l = 0; l < spacesizeDispLists.size(); l++)
            glDeleteLists(spacesizeDispLists[l], 1);

        spacesizeDispLists.emplace_back(glGenLists(1));
        glNewList(spacesizeDispLists.at(spacesizeDispLists.size() - 1), GL_COMPILE);
        GLfloat offset = 0.5f;//offset is to hide z-fighting
        glPushMatrix();
        //draw gird
        int gap=10;
        for (int i = 0; i <= buildsizex; i += gap)
        {
            if(i==(buildsizex)/2)
                glColor3f(0.0f, 0.0f, 1.0f);
            else
                glColor3f(0.75f, 0.75f, 0.75f);
            glBegin(GL_LINES);
            glVertex3f(float(i), 0, 0);
            glVertex3f(float(i), buildsizey, 0);
            glEnd();
        }
        for (int i = 0; i <= buildsizey; i += gap)
        {
            if(i==(buildsizey)/2)
                glColor3f(0.0f, 1.0f, 0.0f);
            else
                glColor3f(0.75f, 0.75f, 0.75f);
            glBegin(GL_LINES);
            glVertex3f(0, float(i), 0);
            glVertex3f(buildsizex, float(i), 0);
            glEnd();
        }
        glColor3f(1.0f,0.0f , 0.0f);
        glBegin(GL_LINES);
        glVertex3d(buildsizex/2.0f, buildsizey/2.0f, 0);
        glVertex3d(buildsizex/2.0f, buildsizey/2.0f, buildsizez);
        glEnd();

        offset = 0.1f;
        //draw cordinate hints
        glColor3f(1.0f,0.0f , 0.0f);
        glBegin(GL_LINES);
        glVertex3d(-offset, -offset, 0);
        glVertex3d(-offset, -offset, 10);
        glEnd();

        glColor3f( 0.0f,1.0f, 0.0f);
        glBegin(GL_LINES);
        glVertex3d(-offset, -offset, 0);
        glVertex3d(10, -offset, 0);
        glEnd();

        glColor3f(0.0f, 0.0f, 1.0f);
        glBegin(GL_LINES);
        glVertex3d(-offset, -offset, 0);
        glVertex3d(-offset, 10, 0);
        glEnd();


        glPopMatrix();
        glEndList();
        isFirstCall = 0;
    }
    else
    {
        if(!spacesizeDispLists.empty())
            glCallList(spacesizeDispLists[0]);
    }
    glColor3f(1.0f, 0.0f, 0.0f);
    glRasterPos3f(0, 0, 10);
    drawString("Z");
    glColor3f(0.0f, 1.0f, 0.0f);
    glRasterPos3f(10, 0, 0);
    drawString("X");
    glColor3f(0.0f, 0.0f, 1.0f);
    glRasterPos3f(0, 10, 0);
    drawString("Y");
    glColor3f(1.0f, 1.0f, 1.0f);
    glEnable(GL_LIGHTING);
    glPopMatrix();
}


//xz
// === worldview.cpp ===

// === worldview.cpp ===

void WorldView::DrawGcodePreview()
{
    if (!m_enableGcodePreview) return;
    if (m_gcodeLayerIdx < 0 || m_gcodeLayers.isEmpty()) return;

    int from = m_gcodeCumulative ? 0 : m_gcodeLayerIdx;
    int to   = m_gcodeLayerIdx;

    glPushMatrix();
    // 居中修正
    glTranslatef(-m_gcodeCenter.x(), -m_gcodeCenter.y(), 0.0f);

    // 【优化1】增加线条的屏幕宽度，让颜色更饱满
    glLineWidth(2.0f);

    glDisable(GL_LIGHTING);

    glBegin(GL_LINES);

    // 【优化2】定义填充层数。
    // 为了填补层与层之间的空隙，我们在垂直方向上重复绘制几次线条
    // 假设层高约为 0.2mm ~ 0.3mm，我们每隔 0.08mm 画一条线，画 3-4 层即可填满空隙
    int fillPasses = 3;
    float fillStep = 0.08f; // 垂直填充步距 (mm)

    for (int i = from; i <= to && i < m_gcodeLayers.size(); ++i)
    {
        const auto& layer = m_gcodeLayers[i];
        const QVector<float>& v = layer.vtx;
        const QVector<float>& c = layer.col;

        bool hasColor = (c.size() == v.size());

        for (int k = 0; k + 5 < v.size(); k += 6)
        {
            // 提取原始坐标
            float x1 = v[k+0]; float y1 = v[k+1]; float z1 = v[k+2];
            float x2 = v[k+3]; float y2 = v[k+4]; float z2 = v[k+5];

            // 提取颜色
            float r1=0.5, g1=0.5, b1=0.5;
            float r2=0.5, g2=0.5, b2=0.5;

            if (hasColor) {
                r1 = c[k+0]; g1 = c[k+1]; b1 = c[k+2];
                r2 = c[k+3]; g2 = c[k+4]; b2 = c[k+5];
            }

            // 【核心逻辑】垂直堆叠绘制，形成“墙体”效果
            for (int p = 0; p < fillPasses; ++p)
            {
                // 计算当前“分层”的高度偏移
                // 注意：我们向下偏移，填补当前层到底部之间的空隙
                float zOffset = (float)p * fillStep;

                // 如果是填充层(p>0)，可以让颜色稍微暗一点，增加立体感（可选）
                // float dimFactor = (p == 0) ? 1.0f : 0.9f;

                glColor3f(r1, g1, b1);
                glVertex3f(x1, y1, z1 - zOffset);

                glColor3f(r2, g2, b2);
                glVertex3f(x2, y2, z2 - zOffset);
            }
        }
    }
    glEnd();

    glEnable(GL_LIGHTING);
    glPopMatrix();
}


//

void WorldView::UpdateSelectedBounds()
{
    unsigned int i;
    pMain->setCursor(Qt::WaitCursor);

    for(i=0;i<pMain->GetSelectedInstances().size();i++)
    {
        pMain->GetSelectedInstances()[i]->UpdateBounds();
    }
    pMain->setCursor(Qt::ArrowCursor);
}

//checks all instances against fences.
/*检查是否超过范围*/
void WorldView::UpdatePlasmaFence()
{
    unsigned int i;
    B9ModelInstance* inst;

    fencesOn[0] = false;
    fencesOn[1] = false;
    fencesOn[2] = false;
    fencesOn[3] = false;
    fencesOn[4] = false;
    for(i = 0; i < pMain->GetAllInstances().size(); i++)
    {
        inst = pMain->GetAllInstances()[i];
        if(inst->GetMaxBound().x() > pMain->ProjectData()->GetBuildSpace().x()*0.5)
            fencesOn[0] = true;
        if(inst->GetMinBound().x() < -pMain->ProjectData()->GetBuildSpace().x()*0.5)
            fencesOn[1] = true;
        if(inst->GetMaxBound().y() > pMain->ProjectData()->GetBuildSpace().y()*0.5)
            fencesOn[2] = true;
        if(inst->GetMinBound().y() < -pMain->ProjectData()->GetBuildSpace().y()*0.5)
            fencesOn[3] = true;
    }
}

bool WorldView::RightMouseEnabled()
{
    return rightmouseable;
}

//Mouse Interaction
void WorldView::mousePressEvent(QMouseEvent *event)
{
    if (pMain->isBusy == false)
    {
        mouseLastPos = event->pos();
        mouseDownInitialPos = event->pos();

        if (event->button() == Qt::MiddleButton)
        {
            pandown = true;
        }
        if (event->button() == Qt::LeftButton)
        {
            dragdown = true;
            OnToolInitialAction(currtool, event); //命令处理
        }
        if (event->button() == Qt::RightButton)
        {
            rightmouseDownInitialPos = event->pos();
        }
    }

}

void WorldView::mouseMoveEvent(QMouseEvent *event)
{
    if (pMain->isBusy == false)
    {
        mouseDeltaPos.setX(event->x() - mouseLastPos.x());
        mouseDeltaPos.setY(event->y() - mouseLastPos.y());
        mouseLastPos = event->pos();

        if ((event->buttons() & Qt::RightButton) && !shiftdown)
        {
            setXRotation(xRotTarget + 0.5 * mouseDeltaPos.y());
            setZRotation(zRotTarget + 0.5 * mouseDeltaPos.x());
            //were rotating the view so switch view mode!
            currViewAngle = VIEW_FREE;
        }

        if (pandown || (event->buttons() & Qt::RightButton && shiftdown))
        {
            panTarget += QVector3D(mouseDeltaPos.x() / 20.0, mouseDeltaPos.y() / 20.0, 0);
        }

        if (dragdown && (event->buttons() & Qt::LeftButton))
        {
            OnToolDragAction(currtool, event);
        }

        if (!dragdown && !pandown && !shiftdown
                && !(event->buttons() & Qt::LeftButton) && !(event->buttons() & Qt::RightButton))
        {
            OnToolHoverMove(currtool, event);
        }
    }
}
void WorldView::mouseReleaseEvent(QMouseEvent *event)
{
    if (pMain->isBusy == false)
    {
        if (event->button() == Qt::MiddleButton)
        {
            pandown = false;
        }
        if (event->button() == Qt::LeftButton)
        {
            dragdown = false;
            OnToolReleaseAction(currtool, event);
        }
        if (rightmouseDownInitialPos == event->pos())
        {
            rightmouseable = true;
        }
    }

}


void WorldView::wheelEvent(QWheelEvent *event)
{
    camdistTarget -= event->delta()/8.0;
    //zooming limits
    if(perspective)
    {
        if(camdistTarget <= -10.0)
        {
            camdistTarget = -10.0;
        }
        if(camdistTarget >= 850.00)
            camdistTarget = 850.00;
    }
    else
    {
        if(camdistTarget <= -5.0)
        {
            camdistTarget = -5.0;
        }
        if(camdistTarget >= 850.00)
            camdistTarget = 850.00;
    }
}

//Keyboard interaction
void WorldView::keyPressEvent( QKeyEvent * event )
{
    QWidget::keyPressEvent(event);
    B9ModelInstance* pInst;
    switch (event->key())
    {
    case Qt::Key_Shift:
        shiftdown = true;
        break;
    case  Qt::Key_Control:
        controldown = true;
        break;
    case Qt::Key_Left:
        if(currtool == MODELORIENTATE)
        {
            for(unsigned int i = 0; i < pMain->GetSelectedInstances().size(); i++)
            {
                pInst = pMain->GetSelectedInstances()[i];
                pInst->Rotate(QVector3D(0,-1,0));
            }
            pMain->UpdateInterface();
        }
        break;
    case Qt::Key_Right:
        if(currtool == MODELORIENTATE)
        {
            for(unsigned int i = 0; i < pMain->GetSelectedInstances().size(); i++)
            {
                pInst = pMain->GetSelectedInstances()[i];
                pInst->Rotate(QVector3D(0,1,0));
            }
            pMain->UpdateInterface();
        }
        break;
    case Qt::Key_Up:
        if(currtool == MODELORIENTATE)
        {
            for(unsigned int i = 0; i < pMain->GetSelectedInstances().size(); i++)
            {
                pInst = pMain->GetSelectedInstances()[i];
                pInst->Rotate(QVector3D(-1,0,0));
            }
            pMain->UpdateInterface();
        }
        break;
    case Qt::Key_Down:
        if(currtool == MODELORIENTATE)
        {
            for(unsigned int i = 0; i < pMain->GetSelectedInstances().size(); i++)
            {
                pInst = pMain->GetSelectedInstances()[i];
                pInst->Rotate(QVector3D(1,0,0));
            }
            pMain->UpdateInterface();
        }
        break;
    }

}
void WorldView::keyReleaseEvent( QKeyEvent * event )
{
    if(event->key() == Qt::Key_Shift)
    {
        shiftdown = false;
    }
    if(event->key() == Qt::Key_Control)
    {
        controldown = false;
    }
}

void WorldView::OnToolInitialAction(TOOL tool, QMouseEvent* event)
{
    qDebug()<<"OnToolInitialAction begin"<<tool;
    B9ModelInstance* clickedInst = NULL;
    Triangle3D* pTopTri = NULL;
    Triangle3D* pBottomTri = NULL;
    B9SupportStructure* addedSupport;
    B9SupportStructure* pSup;
    int hitGround;

    if(currtool == MODELSELECT ||
            currtool == MODELMOVE ||
            currtool == MODELSPIN ||
            currtool == MODELSCALE ||
            currtool == MODELORIENTATE)
    {
        Update3DCursor(event->pos());

        pMain->DeSelectAll();
        clickedInst = SelectInstanceByScreen(event->pos());

        if(clickedInst)
        {
            PreDragInstanceOffset = cursorPos3D - clickedInst->GetPos();

            float theta = qAtan2((cursorPos3D.y() - clickedInst->GetPos().y())
                                 , (cursorPos3D.x() - clickedInst->GetPos().x()));

            theta = theta*(180/M_PI);

            PreDragRotationOffsetData.setX(theta);
            PreDragRotationOffsetData.setY(clickedInst->GetRot().z());
        }
    }
    else if(currtool == SUPPORTADD)
    {
        Update3DCursor(event->pos());
    }
    qDebug()<<"OnToolInitialAction end"<<tool;
}

void WorldView::OnToolDragAction(TOOL tool, QMouseEvent* event)
{
    qDebug()<<"OnToolDragAction begin"<<tool;
    unsigned int i;
    B9ModelInstance* pInst;
    if(currtool == MODELMOVE)
    {
        Update3DCursor(event->pos());

        for(i = 0; i < pMain->GetSelectedInstances().size(); i++)
        {
            if(shiftdown)
            {
                pMain->GetSelectedInstances()[i]->Move(QVector3D(0,0,-mouseDeltaPos.y()*0.1));
            }
            else
            {
                qDebug()<<"currViewAngle"<<currViewAngle;
                qDebug()<<"cursorPos3D"<<cursorPos3D;
                qDebug()<<"PreDragInstanceOffset"<<PreDragInstanceOffset;
                if(currViewAngle == VIEW_FREE || currViewAngle == VIEW_TOP || currViewAngle == VIEW_BOTTOM)
                {
                    pMain->GetSelectedInstances()[i]->SetX(cursorPos3D.x() - PreDragInstanceOffset.x());
                    pMain->GetSelectedInstances()[i]->SetY(cursorPos3D.y() - PreDragInstanceOffset.y());
                }
                else if(currViewAngle == VIEW_FRONT || currViewAngle == VIEW_BACK)
                {
                    pMain->GetSelectedInstances()[i]->SetX(cursorPos3D.x() - PreDragInstanceOffset.x());
                    pMain->GetSelectedInstances()[i]->SetZ(cursorPos3D.z() - PreDragInstanceOffset.z());
                }
                else if(currViewAngle == VIEW_RIGHT || currViewAngle == VIEW_LEFT)
                {
                    pMain->GetSelectedInstances()[i]->SetY(cursorPos3D.y() - PreDragInstanceOffset.y());
                    pMain->GetSelectedInstances()[i]->SetZ(cursorPos3D.z() - PreDragInstanceOffset.z());
                }
            }
            pMain->UpdateInterface();
        }

    }
    else if(currtool == MODELSPIN)
    {
        Update3DCursor(event->pos());
        for(unsigned int i = 0; i < pMain->GetSelectedInstances().size(); i++)
        {
            pInst = pMain->GetSelectedInstances()[i];

            if(currViewAngle == VIEW_FREE || currViewAngle == VIEW_TOP)
            {
                float theta = qAtan2((cursorPos3D.y() - pInst->GetPos().y()) ,(cursorPos3D.x() - pInst->GetPos().x()));
                theta = theta*(180/M_PI);
                pInst->SetRot(QVector3D(pInst->GetRot().x(),pInst->GetRot().y(),PreDragRotationOffsetData.y() + (theta - PreDragRotationOffsetData.x())));
            }
            else
                pInst->Rotate(QVector3D(0,0,mouseDeltaPos.x()*0.2));
        }
        pMain->UpdateInterface();
    }
    else if(currtool == MODELORIENTATE)
    {
        for(unsigned int i = 0; i < pMain->GetSelectedInstances().size(); i++)
        {
            pInst = pMain->GetSelectedInstances()[i];
            pInst->Rotate(QVector3D(mouseDeltaPos.y()*0.2,mouseDeltaPos.x()*0.2,0));
        }
        pMain->UpdateInterface();
    }
    else if(currtool == MODELSCALE)
    {
        for(unsigned int i = 0; i<pMain->GetSelectedInstances().size(); i++)
        {
            //pMain->GetSelectedInstances()[i]->Scale(QVector3D(dx*0.01,dx*0.01,dx*0.01));
            QVector3D cScale = pMain->GetSelectedInstances()[i]->GetScale();

            pMain->GetSelectedInstances()[i]->SetScale(cScale*(1+mouseDeltaPos.x()/50.0));
        }
        pMain->UpdateInterface();

    }
    qDebug()<<"OnToolDragAction end"<<tool;
}

void WorldView::OnToolReleaseAction(TOOL tool, QMouseEvent* event)
{
    qDebug()<<"OnToolReleaseAction begin"<<tool;
    B9SupportStructure* pSup;


    hideNonActiveSupports = false;
    pMain->UpdateInterface();
    if(currtool == MODELSPIN ||
            currtool == MODELORIENTATE ||
            currtool == MODELSCALE)
    {
        UpdateSelectedBounds();
    }
    else if(currtool == MODELMOVE)
    {

    }
    qDebug()<<"OnToolReleaseAction end"<<tool;
}

void WorldView::OnToolHoverMove(TOOL tool, QMouseEvent* event)
{
    B9ModelInstance* pInst;
    if(tool == SUPPORTADD)
    {
        pInst = pMain->SupportModeInst();
        if(!pInst)
            return;
        Update3DCursor(event->pos(),pInst);
    }
}

QImage WorldView::GetInstancePIC(B9ModelInstance* inst)
{
    int w,h;
    w=this->width();
    h=this->height();
    int va = 3*w*h;
    unsigned char pixels[va];
    //clear the screen
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    inst->RenderPickGL();

    glReadPixels(this->pos().x(), this->pos().y(), w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    QImage img=QImage(w, h,QImage::Format_RGB32);
    int index = 0;
    for (int j = h - 1; j >= 0; j--)
    {
        for (int i = 0; i < w; i++)
        {
            unsigned int result = pixels[index  ] * 1 +
                    pixels[index+1] * 256 +
                    pixels[index+2] * 65536;
            index+=3;
            img.setPixel(i, j, QRgb(result));
        }
    }
    return img;
}

////////////////////////////////////////////////////////////////////
//Private Functions
////////////////////////////////////////////////////////////////////
B9ModelInstance* WorldView::SelectInstanceByScreen(QPoint pos)
{
    unsigned int i;
    unsigned char pixel[3];
    //clear the screen
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);

    for(i = 0; i < pMain->GetAllInstances().size();i++)
    {
        pMain->GetAllInstances()[i]->RenderPickGL();
    }

    glReadPixels(pos.x(), this->height() - pos.y(), 1, 1, GL_RGB, GL_UNSIGNED_BYTE, pixel);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_LIGHTING);

    //now that we have the color, compare it against every instance
    for(i = 0; i < pMain->GetAllInstances().size();i++)
    {
        B9ModelInstance* inst = pMain->GetAllInstances()[i];
        if((pixel[0] == inst->pickcolor[0]) && (pixel[1] == inst->pickcolor[1]) && (pixel[2] == inst->pickcolor[2]))
        {
            pMain->Select(inst);
            return inst;
        }
    }

    return NULL;
}


//returns global cordinates of mouse position, the plane is centered around hintPos.
//standoff if how much to nudge the plane towards the viewer.
QVector3D WorldView::Get3DCursorOnScreen(QPoint screenPos, QVector3D hintPos, double standoff)
{

    unsigned char pixel[3];//color picked pixel
    QVector3D firstPassPos;
    QVector3D finalPos;

    //clear the screen and set the background to pure green.
    qglClearColor(QColor(0,255,0));
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);//dont cull so we can track from back side too :)
    glPushMatrix();


    //computer standoff vector
    QVector3D standoffv(0,0,1);
    RotateVector(standoffv,-xRot,QVector3D(1,0,0));
    RotateVector(standoffv,-yRot,QVector3D(0,1,0));
    RotateVector(standoffv,-zRot,QVector3D(0,0,1));

    standoffv = standoffv*standoff;

    hintPos += standoffv;

    glTranslatef(hintPos.x(),hintPos.y(),hintPos.z());

    //rotate to face camera and move to hint position
    glRotatef(-zRot,0.0,0.0,1.0);
    glRotatef(-yRot,0.0,1.0,0.0);
    glRotatef(-xRot,1.0,0.0,0.0);


    //In the first pass we will render a very large quad
    //that is 10 times the size of the build area

    //render colored cordinate table
    //255,0,0-------------255,0,255
    //|                                              |
    //|                                              |
    //|                                              |
    //0,0,0----------------0,0,255
    //
    //y cordinate maps to red channel
    //x cordinate maps to blue channel

    glNormal3f(0,0,1.0f);
    glBegin(GL_QUADS);
    glColor3f(0.0f,0.0f,0.0f);
    glVertex3f( -buildsizex*5, -buildsizey*5, 0);
    glColor3f(0.0f,0.0f,1.0f);
    glVertex3f( buildsizex*5, -buildsizey*5, 0);
    glColor3f(1.0f,0.0f,1.0f);
    glVertex3f( buildsizex*5, buildsizey*5, 0);
    glColor3f(1.0f,0.0f,0.0f);
    glVertex3f( -buildsizex*5, buildsizey*5, 0);
    glEnd();

    glReadPixels(screenPos.x(), this->height() - screenPos.y(), 1, 1, GL_RGB, GL_UNSIGNED_BYTE, pixel);

    //lets map the colors to the first pass course position
    firstPassPos.setX((float(pixel[2])/255.0)*buildsizex*10 - buildsizex*5);
    firstPassPos.setY((float(pixel[0])/255.0)*buildsizey*10 - buildsizey*5);

    //now we are ready to begin second pass based on first pass position
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glBegin(GL_QUADS);
    glColor3f(0.0f,0.0f,0.0f);
    glVertex3f( firstPassPos.x() - buildsizex*2*0.039063*0.5, firstPassPos.y() - buildsizey*2*0.039063*0.5, 0);
    glColor3f(0.0f,0.0f,1.0f);
    glVertex3f( firstPassPos.x() + buildsizex*2*0.039063*0.5, firstPassPos.y() - buildsizey*2*0.039063*0.5, 0);
    glColor3f(1.0f,0.0f,1.0f);
    glVertex3f( firstPassPos.x() + buildsizex*2*0.039063*0.5, firstPassPos.y() + buildsizey*2*0.039063*0.5, 0);
    glColor3f(1.0f,0.0f,0.0f);
    glVertex3f( firstPassPos.x() - buildsizex*2*0.039063*0.5, firstPassPos.y() + buildsizey*2*0.039063*0.5, 0);
    glEnd();

    //re-read pixels for second pass
    glReadPixels(screenPos.x(), this->height() - screenPos.y(), 1, 1, GL_RGB, GL_UNSIGNED_BYTE, pixel);
    glPopMatrix();

    //set openGl stuff back the way we found it...
    glEnable(GL_LIGHTING);
    glEnable(GL_CULL_FACE);

    qglClearColor(backgroundcolor_mode);

    //if we hit pure green - we've hit the clear color (and vector is unknowns)
    if(pixel[1] > 200)
        return QVector3D(0,0,0);

    //lets map the colors to the real world
    finalPos.setX((float(pixel[2])/255.0)*buildsizex*2*0.039063 - buildsizex*2*0.039063*0.5 + firstPassPos.x());
    finalPos.setY((float(pixel[0])/255.0)*buildsizey*2*0.039063 - buildsizey*2*0.039063*0.5 + firstPassPos.y());
    finalPos.setZ(0.0);

    //bring to real space.
    RotateVector(finalPos,-xRot,QVector3D(1,0,0));
    RotateVector(finalPos,-yRot,QVector3D(0,1,0));
    RotateVector(finalPos,-zRot,QVector3D(0,0,1));

    finalPos += hintPos;

    return finalPos;
}


//Unseen by the user - does a two pass render on the base of the
// track the mouse against the plane given by current view angle
// if an instance is given - it will track against the whole model AS WELL
void WorldView::Update3DCursor(QPoint pos)
{
    bool b;
    Update3DCursor(pos, NULL, b);
}
void WorldView::Update3DCursor(QPoint pos, B9ModelInstance* trackInst)
{
    bool b;
    Update3DCursor(pos, trackInst, b);
}

/*获取三角面片序号*/
unsigned int WorldView::GetPickTriangleIndx(B9ModelInstance* inst, QPoint pos, int &hitype)
{
    unsigned char pixel[3];

    if (inst == NULL)
    {
        hitype = -2;
        return 0;
    }

    //clear the screen
    qglClearColor(QColor(0, 0, 0));//底色QColor(0,0,0)ll
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);

    inst->RenderTrianglePickGL(); /*对每个三角面片进行上色*/

    //读取设置点像素值
    glReadPixels(pos.x(), this->height() - pos.y(), 1, 1, GL_RGB, GL_UNSIGNED_BYTE, pixel);

    qglClearColor(backgroundcolor_mode);//恢复底色
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_LIGHTING);

    //now that we have the color, we should know what triangle index it is.
    //if the color is 255,255,255, then we missed the model
    unsigned int result = pixel[0] * 1 + pixel[1] * 256 + pixel[2] * 65536;
    if (result == 0)//内部和底色一致
    {
        hitype = 0;
        return 0;
    }
    else
    {
        if ((result - 1) < inst->triList.size())//make sure the indx is in a valid range!
        {                                //just in case..
            hitype = 1;
            return result - 1;//to get actual index
        }
        else
        {
            hitype = 2;
            return 0;
        }
    }
}
//return position relative to instance center!
QVector3D WorldView::GetPickOnTriangle(QPoint pos, B9ModelInstance* inst, unsigned int triIndx)
{
    unsigned char pixel[3];

    //clear the screen
    qglClearColor(QColor(128,128,128));// so if by chance we miss it will be center bounds
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);

    inst->RenderSingleTrianglePickGL(triIndx); /*对单个面片进行上色*/

    glReadPixels(pos.x(), this->height() - pos.y(), 1, 1, GL_RGB, GL_UNSIGNED_BYTE, pixel);
    //saveColorData(colorArr, (string)"tmpcolor.txt");
    double xPercent = float(pixel[0])/256.0;
    double yPercent = float(pixel[1])/256.0;
    double zPercent = float(pixel[2])/256.0;
    QVector3D Slew(xPercent,yPercent,zPercent);

    QVector3D minBound = inst->triList[triIndx]->minBound;
    QVector3D maxBound = inst->triList[triIndx]->maxBound;

    QVector3D globalPos = minBound + (maxBound - minBound)*Slew;

    QVector3D localPos = globalPos - inst->GetPos();

    qglClearColor(backgroundcolor_mode);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_LIGHTING);

    return localPos;

}

/*returns local position on the instance*/
QVector3D WorldView::GetDrillingHit(QVector3D localBeginPosition, B9ModelInstance *inst, int &hitground, Triangle3D *&pTri,float viewRad)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    const float nearPlane = 0.1;
    //lets set up a ortho view facing down from the begining position.
    glOrtho((inst->GetPos().x() + localBeginPosition.x())  - viewRad,
            (inst->GetPos().x() + localBeginPosition.x()) + viewRad,
            (inst->GetPos().y() + localBeginPosition.y()) - viewRad,
            (inst->GetPos().y() + localBeginPosition.y()) + viewRad,
            nearPlane,
            (inst->GetMaxBound().z() - inst->GetMinBound().z()));

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    //move the "camera" into the right position.
    glTranslatef(0.0f,
                 0.0f,
                 -(inst->GetPos().z() + localBeginPosition.z()+nearPlane));

    int s[5];
    unsigned int hitTri[5];//相交的面序号
    /*获取指定的中点相交三角面片*/
    hitTri[0] = GetPickTriangleIndx(inst, QPoint(this->width() / 2, this->height() / 2), s[0]);

    if (s[0] == 0)//接触地面
    {
        hitground = s[0];
        pTri = NULL;
        return QVector3D(localBeginPosition.x(), localBeginPosition.y(), 0);
    }
    else if (s[0] == 1)//接触模型
    {
        hitground = s[0];
        pTri = inst->triList[hitTri[0]];

        return GetPickOnTriangle(QPoint(this->width() / 2, this->height() / 2), inst, hitTri[0]);
    }
    else  if (s[0] == -2 || s[0] == -1 || s[0] == 2)//失败
    {
        hitground = s[0];
        pTri = NULL;
        return QVector3D(0, 0, 0);
    }
}

/*更新切层预览*/
void WorldView::UpdateVisSlice()
{
    if (pMain->isBusy == false)
    {
        if (currtool != SUPPORTADD || !pMain->ContourAidEnabled())
        {
            if (pVisSlice)
                delete pVisSlice;
            pVisSlice = NULL;
            return;
        }
        if (pMain->SupportModeInst() == NULL)
            return;

        if (pVisSlice != NULL)
        {
            delete pVisSlice;
        }
        //		float z = 0;
        //		if(!pMain->ZDirEnabled())z= cursorPos3D.z();
        //		else z = zClip;

        //		pVisSlice = new Slice(z);
        //        pVisSlice->GenerateZSegments(pMain->SupportModeInst());

        float x = 0;
        if(!pMain->ZDirEnabled())x= cursorPos3D.x();
        else x = xClip;

        pVisSlice = new Slice(x);
        pVisSlice->GenerateXSegments(pMain->SupportModeInst());

    }
}


/*returns local position on the instance*/
QVector3D WorldView::GetTopHit(QVector3D localBeginPosition, B9ModelInstance *inst, int &hittop, Triangle3D *&pTri)
{
    unsigned int hitTri;//相交的面序号ll
    const float viewRad = 1.0;
    const float nearPlane = 1;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    //lets set up a ortho view facing down from the begining position.
    glOrtho((inst->GetPos().x()  + localBeginPosition.x())  - viewRad,
            (inst->GetPos().x()  +localBeginPosition.x()) + viewRad,
            (inst->GetPos().y() - localBeginPosition.y())  - viewRad,
            (inst->GetPos().y() - localBeginPosition.y()) + viewRad,
            0,
            (inst->GetMaxBound().z() - inst->GetMinBound().z()));

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    //move the "camera" into the right position.
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    glTranslatef(0.0f,
                 -2*inst->GetPos().y() ,
                 -(inst->GetPos().z() + localBeginPosition.z() - nearPlane));

    int s;
    hitTri = GetPickTriangleIndx(inst, QPoint(this->width() / 2, this->height() / 2), s);
    if (s == -2 || s == -1 || s == 0 || s == 2)
    {
        hittop = s;
        pTri = NULL;
        return QVector3D(0, 0, 0);
    }
    else if (s == 1)
    {
        hittop = s;
        pTri = inst->triList[hitTri];
        return GetPickOnTriangle(QPoint(this->width() / 2, this->height() / 2), inst, hitTri);
    }
}

void WorldView::Update3DCursor(QPoint pos, B9ModelInstance* trackInst, bool &isAgainstInst)
{
    qDebug()<<"Update3DCursor begin";
    unsigned char pixel[3];//color picked pixel
    QVector3D firstPassPos;
    int hitInstSuccess;
    unsigned int hitTri;

    isAgainstInst = false;

    //before starting plane tracking - see if we hit the instance
    if (trackInst != NULL)
    {

        hitTri = GetPickTriangleIndx(trackInst, pos, hitInstSuccess);
        if (hitInstSuccess)
        {
            isAgainstInst = true;
            cursorPos3D = GetPickOnTriangle(pos, trackInst, hitTri) + trackInst->GetPos();
            cursorNormal3D = trackInst->triList[hitTri]->normal;
            qDebug()<<"Update3DCursor end";
            return;
        }
    }

    //clear the screen and set the background to pure green.
    qglClearColor(QColor(0, 255, 0));
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);//dont cull so we can track from back side too :)
    glPushMatrix();
    //Depending on the current view angle - we may want the cursor canvas
    //vertical and/or rotated
    if (currViewAngle == VIEW_FREE || currViewAngle == VIEW_TOP || currViewAngle == VIEW_BOTTOM)
        glRotatef(0.0f, 0.0f, 0.0f, 1.0f);//no rotating - put on ground
    else if (currViewAngle == VIEW_FRONT || currViewAngle == VIEW_BACK) {
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    }
    else if (currViewAngle == VIEW_RIGHT || currViewAngle == VIEW_LEFT)
    {
        glRotatef(-90.0f, 0.0f, 0.0f, 1.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    }

    //In the first pass we will render a very large quad
    //that is 10 times the size of the build area

    //render colored cordinate table
    //255,0,0-------------255,0,255
    //|                       |
    //|                       |
    //|                       |
    //0,0,0----------------0,0,255
    //
    //y cordinate maps to red channel
    //x cordinate maps to blue channel

    glNormal3f(0, 0, 1.0f);
    glBegin(GL_QUADS);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex3f(-buildsizex * 5, -buildsizey * 5, 0);
    glColor3f(0.0f, 0.0f, 1.0f);
    glVertex3f(buildsizex * 5, -buildsizey * 5, 0);
    glColor3f(1.0f, 0.0f, 1.0f);
    glVertex3f(buildsizex * 5, buildsizey * 5, 0);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex3f(-buildsizex * 5, buildsizey * 5, 0);
    glEnd();

    glReadPixels(pos.x(), this->height() - pos.y(), 1, 1, GL_RGB, GL_UNSIGNED_BYTE, pixel);

    //lets map the colors to the first pass course position
    firstPassPos.setX((float(pixel[2]) / 255.0)*buildsizex * 10 - buildsizex * 5);
    firstPassPos.setY((float(pixel[0]) / 255.0)*buildsizey * 10 - buildsizey * 5);


    //now we are ready to begin second pass based on first pass position
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glBegin(GL_QUADS);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex3f(firstPassPos.x() - buildsizex * 2 * 0.039063*0.5, firstPassPos.y() - buildsizey * 2 * 0.039063*0.5, 0);
    glColor3f(0.0f, 0.0f, 1.0f);
    glVertex3f(firstPassPos.x() + buildsizex * 2 * 0.039063*0.5, firstPassPos.y() - buildsizey * 2 * 0.039063*0.5, 0);
    glColor3f(1.0f, 0.0f, 1.0f);
    glVertex3f(firstPassPos.x() + buildsizex * 2 * 0.039063*0.5, firstPassPos.y() + buildsizey * 2 * 0.039063*0.5, 0);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex3f(firstPassPos.x() - buildsizex * 2 * 0.039063*0.5, firstPassPos.y() + buildsizey * 2 * 0.039063*0.5, 0);
    glEnd();
    //re-read pixels for second pass
    glReadPixels(pos.x(), this->height() - pos.y(), 1, 1, GL_RGB, GL_UNSIGNED_BYTE, pixel);
    glPopMatrix();

    //set openGl stuff back the way we found it...
    glEnable(GL_LIGHTING);
    glEnable(GL_CULL_FACE);

    qglClearColor(backgroundcolor_mode);


    //if we hit pure green - we've hit the clear color and dont want to make any changes
    if (pixel[1] > 200)
    {
        qDebug()<<"Update3DCursor end";
        return;
    }


    //lets map the colors to the real world
    if (currViewAngle == VIEW_FREE || currViewAngle == VIEW_TOP || currViewAngle == VIEW_BOTTOM) {
        cursorPos3D.setX((float(pixel[2]) / 255.0)*buildsizex * 2 * 0.039063 - buildsizex * 2 * 0.039063*0.5 + firstPassPos.x());
        cursorPos3D.setY((float(pixel[0]) / 255.0)*buildsizey * 2 * 0.039063 - buildsizey * 2 * 0.039063*0.5 + firstPassPos.y());
        cursorPos3D.setZ(0.0);
        cursorNormal3D = QVector3D(0, 0, 1);
        cursorPosOnTrackCanvas.setX(cursorPos3D.x());
        cursorPosOnTrackCanvas.setY(cursorPos3D.y());
    }
    else if (currViewAngle == VIEW_FRONT || currViewAngle == VIEW_BACK) {
        cursorPos3D.setX((float(pixel[2]) / 256.0)*buildsizex * 2 * 0.039063 - buildsizex * 2 * 0.039063*0.5 + firstPassPos.x());
        cursorPos3D.setY(0.0);
        cursorPos3D.setZ(-((float(pixel[0]) / 256.0)*buildsizey * 2 * 0.039063 - buildsizey * 2 * 0.039063*0.5 + firstPassPos.y()));
        cursorNormal3D = QVector3D(0, 1, 0);
        cursorPosOnTrackCanvas.setX(cursorPos3D.x());
        cursorPosOnTrackCanvas.setY(cursorPos3D.z());
    }
    else if (currViewAngle == VIEW_RIGHT || currViewAngle == VIEW_LEFT)
    {
        cursorPos3D.setX(0.0);
        cursorPos3D.setY(-((float(pixel[2]) / 255.0)*buildsizex * 2 * 0.039063 - buildsizex * 2 * 0.039063*0.5 + firstPassPos.x()));
        cursorPos3D.setZ(-((float(pixel[0]) / 255.0)*buildsizey * 2 * 0.039063 - buildsizey * 2 * 0.039063*0.5 + firstPassPos.y()));
        cursorNormal3D = QVector3D(1, 0, 0);
        cursorPosOnTrackCanvas.setX(cursorPos3D.y());
        cursorPosOnTrackCanvas.setY(cursorPos3D.z());
    }

    qDebug()<<"Update3DCursor end";
}
void WorldView::DrawSelfModle() /*内置模型*/
{
    glPushMatrix();
    glColor3f(0.5f, 0.5f, 0.5f); //颜色
    //启用双面光照
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,GL_TRUE);
    if(pMain->print_type>=0 && pMain->print_type<=5)
        pMain->selfmodel.RenderGL();
    glPopMatrix();
}
void WorldView::DrawInstances()
{
    unsigned int i;
    B9ModelInstance* pInst;

    glEnable(GL_DEPTH_TEST);

    //if were in support mode wee want to only render
    //the support mode instance
    if (pMain->SupportModeInst() != NULL)/*支撑模式ll*/
    {
        glColor3f(0.5f, 0.5f, 0.5f); //支撑模型颜色ll
        glDisable(GL_CULL_FACE);
        pMain->SupportModeInst()->RenderGL(true);
        glEnable(GL_CULL_FACE);

        glEnable(GL_BLEND);
        glPushAttrib(GL_COLOR_BUFFER_BIT);
        //		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_CULL_FACE);

        glEnable(GL_CULL_FACE);
        glPopAttrib();
        glDisable(GL_BLEND);
    }
    else /*非支撑模式ll*/
    {
        for (i = 0; i < pMain->GetAllInstances().size(); i++)
        {
            pInst = pMain->GetAllInstances()[i];
            pInst->RenderGL(false, model_apha);

            glColor3f(pInst->visualcolor.redF()*0.5,
                      pInst->visualcolor.greenF()*0.5,
                      pInst->visualcolor.blueF()*0.5);
        }
    }
}


