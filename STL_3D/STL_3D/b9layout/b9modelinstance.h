#ifndef B9MODELINSTANCE_H
#define B9MODELINSTANCE_H
#include <QVector3D>
#include <QColor>
#include <QListWidget>
#include "triangle3d.h"
#include "modeldata.h"
#include "b9verticaltricontainer.h"
//单个模型实例（位置、旋转、缩放、支撑信息）

#define INSTANCE_MIN_SCALE 0.01

class ModelData;
class Triangle3D;
class SliceSet;
class B9SupportStructure;
class B9BaseplateStructure;

class B9ModelInstance
{
	//friend class ModelData;
public:
	B9ModelInstance(ModelData* parent);
	~B9ModelInstance();

	//translation
    void RestBottomToBuildSpace();    //让模型底部于打印平面对齐
    void ResetTopToBuileSpace();       //让模型顶部于打印平面对齐
    void Center();

	void SetPos(QVector3D pos1);
	void SetX(double x);
	void SetY(double y);
	void SetZ(double z);

	void SetScale(QVector3D scale);
	void SetScaleX(double x);
	void SetScaleY(double y);
	void SetScaleZ(double z);
	void SetRot(QVector3D r);
	void SetFlipped(int flipped);//x-flipping

		//manual bounds sets (no baking)
	void SetBounds(QVector3D newmax, QVector3D newmin);

	//pre-move scale and rotate checking
	bool OnPosChangeRequest(QVector3D deltaPos);
	bool OnScaleChangeRequest(QVector3D deltaScale);
	bool OnRotationChangeRequest(QVector3D deltaRot);

	//post move callbacks
	void OnPosChanged(QVector3D deltaPos);
	void OnScaleChanged(QVector3D deltaScale);
	void OnRotChanged(QVector3D deltaRot);
	void OnRotXOrYChanged(QVector3D deltaRot);
	void OnRotZChangedOnly(QVector3D deltaRot);
	//Incremental
	void Scale(QVector3D scalar);
	void Move(QVector3D translation);
	void Rotate(QVector3D rotation);

	//gets
	QVector3D GetPos();
	QVector3D GetRot();
	QVector3D GetScale();
	QVector3D GetMaxBound();
	QVector3D GetMinBound();
	bool GetFlipped();
	QVector3D GetTriangleLocalPosition(unsigned int tri); // returns the position of the given tri index.

//selection
	void SetTag(QString tag);
	void SetSelected(bool sel);
//render 
    void RenderSupportsGL(bool solidColor, float topAlpha, float bottomAlpha);//renderes the support shapes.
    void renderSupportGL(B9SupportStructure* pSup, bool solidColor, float topAlpha, float bottomAlpha);
	void RenderGL(bool disableColor = false, float aph = 1.0);//renders the instance using the modeldata's displaylist with this instances transforms applied
    void RenderPickGL();//simple flat rendering with color id
    void RenderTrianglePickGL();//renders all triangles with slightly different colors, - flat shaded for tri picking.
    void RenderSingleTrianglePickGL(unsigned int triIndx);//renders a color coded triangle for precice position picking.
    bool FormTriPickDispLists();
    void FreeTriPickDispLists();

	void DrawBounding();

	//geometry
	void BakeGeometry(bool withsupports = false);//copies triangle data from the model data
	//with applied transforms, also calculates bounds. also copies in support geometry too.
	void UnBakeGeometry();//frees up the triangle data of this model.
	void UpdateBounds();//updates the bounds, this is somewhat time consuming!

	std::vector<Triangle3D*> triList;//this triangle list is only full when the instance is in a "baked" state;

	//slicing - these members are called/used in slicing routine ONLY!
	void PrepareForSlicing(double containerThickness);//does all baking, sorting and filling routines
    void FreeFromSlicing();//unbakes - frees lists
    void SortBakedTriangles(QString axis);//sorts the triList in assending altitude
    void AllocateTriContainersZ(double containerThickness); //creates vertical tri containers
    void AllocateTriContainersX(double containerThickness); //creates vertical tri containers
    void AllocateTriContainersY(double containerThickness); //creates vertical tri containers

    void FillTriContainersX();
    void FillTriContainersY();
    void FillTriContainersZ();
	void FreeTriContainers();
    std::vector<Triangle3D*>* GetTrianglesAroundX(double xAltitude);
    std::vector<Triangle3D*>* GetTrianglesAroundY(double yAltitude);
    std::vector<Triangle3D*>* GetTrianglesAroundZ(double zAltitude);
    std::vector<B9VerticalTriContainer*> triContainers;//三角面片容器
    double containerExtents;//实际层间距

	bool isInSupportMode;
    bool isSupportColorMode;//是否采用支撑区别显示
    void SetInSupportMode(bool isSupportMode);
	QListWidgetItem* listItem;
	ModelData* pData;
	unsigned char pickcolor[3];//this instances pick color!

    QPixmap pixmap;//缩列图
	static QColor selectedcolor;
	QColor normalcolor;
	QColor currcolor;
	QColor visualcolor;//actual rendering color - is always smoothely running to match currcolor.
private:
	//translation/rotation/scaling
	QVector3D pos;
	QVector3D rot;
	QVector3D scale;
	QVector3D maxbound;
	QVector3D minbound;
	QVector3D modelBound;

	bool isFlipped;   
	bool isWireMode;   


    void CorrectRot(QVector3D &rot);//puts rotation in 0-360 form
    void CorrectScale(QVector3D& scale);//does not allow 0 or negative values

//selection
	static unsigned char gColorID[3];
	bool isselected;

    //in support editing mode we need a display list for triangle picking.
    std::vector<unsigned int> triPickDispLists;
    //
};
#endif
