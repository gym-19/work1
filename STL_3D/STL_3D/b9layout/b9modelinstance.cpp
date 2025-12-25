
#include "b9modelinstance.h"
#include "geometricfunctions.h"
#include "b9layoutprojectdata.h"
#include "triangle3d.h"
#include "OS_Wrapper_Functions.h"
#include <QtOpenGL>
#include <QTranslator>

unsigned char B9ModelInstance::gColorID[3] = { 0,0,0 };
QColor B9ModelInstance::selectedcolor = QColor(242,148,0);

///////////////////////////////////
//Public
///////////////////////////////////
B9ModelInstance::B9ModelInstance(ModelData* parent) //从modeldata产生新的实例
{
	pData = parent;	
	listItem = new QListWidgetItem();
	parent->pMain->AddTagToModelList(listItem);

	pos = QVector3D(0,0,0);
	rot = QVector3D(0,0,0);
    scale = QVector3D(1.0f, 1.0f, 1.0f);

    isFlipped = false;
	maxbound = parent->maxbound;
	minbound = parent->minbound;
	modelBound = (maxbound - minbound);

	//selection
	isselected = false;

    //support
    isInSupportMode = false;
	//color
    normalcolor = QColor(125,125,150);
	currcolor = normalcolor;
    visualcolor = normalcolor;
	//picking
	pickcolor[0] = gColorID[0];
    pickcolor[1] = gColorID[1];
    pickcolor[2] = gColorID[2];
 
    gColorID[0]++;
    if(gColorID[0] >= 255)
    {
        gColorID[0] = 0;
        gColorID[1]++;
        if(gColorID[1] >= 255)
        {
                gColorID[1] = 0;
                gColorID[2]++;
        }
	}
    ResetTopToBuileSpace();
}

B9ModelInstance::~B9ModelInstance()
{
	//the instance removes itself from the parent's list
    unsigned int i;
    std::vector<B9ModelInstance*> temp;
	for(i=0;i<pData->instList.size();i++)
	{
		if(pData->instList[i] != this)
		{
			temp.emplace_back(pData->instList[i]);
		}
	}
	pData->instList.clear();
	pData->instList = temp;
	
	pData = NULL;
	delete listItem;
	UnBakeGeometry();

    //free up any display lists
    FreeTriPickDispLists();
}

void B9ModelInstance::SetTag(QString tag)
{
	listItem->setText(tag);
}

//translation
void B9ModelInstance::RestBottomToBuildSpace()
{
    SetZ(pos.z() - minbound.z());
}
void B9ModelInstance::ResetTopToBuileSpace()
{
    SetZ(pos.z() - maxbound.z());
}
void B9ModelInstance::Center()
{
    SetPos(QVector3D(0,0,0));
}

void B9ModelInstance::SetPos(QVector3D pos1)
{
    qDebug()<<"SetPos"<<pos1;
    QVector3D oldPos = GetPos();

    if(pos1 == oldPos)
        return;

    //update bounds cordinates.
    maxbound += pos1 - oldPos;
    minbound += pos1 - oldPos;

    pos=pos1;

    if(pos1 != oldPos)
        OnPosChanged(pos1 - oldPos);
}
void B9ModelInstance::SetX(double x)
{
	SetPos(QVector3D(x,pos.y(),pos.z()));
}
void B9ModelInstance::SetY(double y)
{
	SetPos(QVector3D(pos.x(),y,pos.z()));
}
void B9ModelInstance::SetZ(double z)
{
    SetPos(QVector3D(pos.x(),pos.y(),z));
}

void B9ModelInstance::SetScale(QVector3D scale)
{
    CorrectScale(scale);

    if(OnScaleChangeRequest(scale - this->scale) == false)
        return;

    if(scale != this->scale)
        OnScaleChanged( scale - this->scale);

	this->scale = scale;
    CorrectScale(this->scale);
}

void B9ModelInstance::SetScaleX(double x)
{
	SetScale(QVector3D(x,scale.y(),scale.z()));
}
void B9ModelInstance::SetScaleY(double y)
{
	SetScale(QVector3D(scale.x(),y,scale.z()));
}
void B9ModelInstance::SetScaleZ(double z)
{
	SetScale(QVector3D(scale.x(),scale.y(),z));
}

void B9ModelInstance::SetRot(QVector3D r)
{
    CorrectRot(r);

    if(OnRotationChangeRequest(r - this->rot) == false)
        return;

    if(r != this->rot)
        OnRotChanged(r - this->rot);

    if((r.x() != this->rot.x()) || (r.y() != this->rot.y()))
        OnRotXOrYChanged(r - this->rot);

    if((r.x() == this->rot.x()) && (r.y() == this->rot.y()) && (r.z() != this->rot.z()))
        OnRotZChangedOnly(r - this->rot);

    this->rot = r;
	pData->rot = this->rot;
}

void B9ModelInstance::SetFlipped(int flipped)
{
    //ealy out
    if(flipped != int(isFlipped))
    {

    }


    isFlipped = flipped;

    if(flipped)
    {
        if(!pData->flippedDispLists.size())
        {
            pData->FormFlippedDisplayLists();
        }
    }
}

//manual bounds sets (no baking)
//warning - only use this if as a result of a movement.
void B9ModelInstance::SetBounds(QVector3D newmax, QVector3D newmin)
{
    maxbound = newmax;
    minbound = newmin;
}

//pre-move checking callbacks
bool B9ModelInstance::OnPosChangeRequest(QVector3D deltaPos)
{
    return true;
}

bool B9ModelInstance::OnScaleChangeRequest(QVector3D deltaScale)
{
    return true;
}

bool B9ModelInstance::OnRotationChangeRequest(QVector3D deltaRot)
{

    if((deltaRot.x() || deltaRot.y()))
    {
//        QMessageBox msgBox;
//        msgBox.setIcon(QMessageBox::Warning);
//        msgBox.setText(QObject::tr("Orientating will break all supports)"));
//        msgBox.setInformativeText(QObject::tr("Are you sure you want to orientate?"));
//        msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
//        msgBox.setDefaultButton(QMessageBox::No);
//        int ret = msgBox.exec();

//        if(ret == QMessageBox::No)
//        {
//            pData->pMain->ExitToolAction();//fixes mouse problem
//            return false;
//        }
//        else
//        {
            pData->pMain->ExitToolAction();//fixes mouse problem
//        }
   }

    return true;

}


//post move callbacks
void B9ModelInstance::OnPosChanged(QVector3D deltaPos)
{
    qDebug()<<"OnPosChanged begin"<<deltaPos;
    unsigned int s;
    double maxDepth = -99999.0;
    double depth;
    double buildAreaMaxX,buildAreaMaxY;

    if((maxDepth > 0))
    {
        Move(QVector3D(0,0,maxDepth+0.01));
    }

    //Restrict movement when completely off build table
    //allow the min bound to extend out of build table have a instance size
    buildAreaMaxX = pData->pMain->ProjectData()->GetBuildSpace().x()/2.0 + (maxbound.x() - minbound.x())*0.5;
    buildAreaMaxY = pData->pMain->ProjectData()->GetBuildSpace().y()/2.0 + (maxbound.y() - minbound.y())*0.5;

    qDebug()<<"minbound"<<minbound;
    qDebug()<<"maxbound"<<maxbound;
    if(minbound.x() > buildAreaMaxX)
    {
        Move(QVector3D(-(minbound.x() - buildAreaMaxX)-0.01,0,0));
    }
    if(maxbound.x() < -buildAreaMaxX)
    {
        Move(QVector3D((-buildAreaMaxX - maxbound.x())+0.01,0,0));
    }
    if(minbound.y() > buildAreaMaxY)
    {
        Move(QVector3D(0,-(minbound.y() - buildAreaMaxY)-0.01,0));
    }
    if(maxbound.y() < -buildAreaMaxY)
    {
        Move(QVector3D(0,(-buildAreaMaxY - maxbound.y())+0.01,0));
    }
    qDebug()<<"OnPosChanged end";
}

void B9ModelInstance::OnScaleChanged(QVector3D deltaScale)
{
    unsigned int s;
    double maxDepth = -99999.0;
    double depth;


    if((maxDepth > 0))
    {
        Move(QVector3D(0,0,maxDepth+0.01));
    }
}

void B9ModelInstance::OnRotChanged(QVector3D deltaRot)
{

}

void B9ModelInstance::OnRotXOrYChanged(QVector3D deltaRot)
{
}
void B9ModelInstance::OnRotZChangedOnly(QVector3D deltaRot)
{

}
	
//Incremental
void B9ModelInstance::Scale(QVector3D scalar)
{
    SetScale(QVector3D(scale.x() + scalar.x(),scale.y() + scalar.y(),scale.z() + scalar.z()));
}
void B9ModelInstance::Move(QVector3D translation)
{
    qDebug()<<"Move"<<translation;
	SetPos(QVector3D(pos.x() + translation.x(),pos.y() + translation.y(),pos.z() + translation.z()));
}
void B9ModelInstance::Rotate(QVector3D rotation)
{
	SetRot(QVector3D(rot.x() + rotation.x(),rot.y() + rotation.y(),rot.z() + rotation.z()));
}

//gets
QVector3D B9ModelInstance::GetPos()
{
	return pos;
}
QVector3D B9ModelInstance::GetRot()
{
	return rot;
}

QVector3D B9ModelInstance::GetScale()
{
	return scale;
}
QVector3D B9ModelInstance::GetMaxBound()
{
	return maxbound;
}

QVector3D B9ModelInstance::GetMinBound()
{
	return minbound;
}

bool B9ModelInstance::GetFlipped()
{
    return isFlipped;
}

//this should always be called after a bake.
QVector3D B9ModelInstance::GetTriangleLocalPosition(unsigned int tri)
{
    return(triList[tri]->maxBound + triList[tri]->minBound)*0.5 - GetPos();
}

//selection
void B9ModelInstance::SetSelected(bool sel)
{
	isselected = sel;
	
	if(sel)
	{
		currcolor = selectedcolor;
	}
	else
	{
		currcolor = normalcolor;
	}
	listItem->setSelected(sel);
}

void B9ModelInstance::DrawBounding()
{
    if(isselected)
    {
        glPushMatrix();
        glDisable(GL_LIGHTING);
        float x = (modelBound.x())/2;
        float y = (modelBound.y())/2;
        float z = (modelBound.z())/2;
           //4 vertical lines
            glBegin(GL_LINES);
                glVertex3d( -x, -y, -z);
                glVertex3d( -x, -y, z);
            glEnd();
            glBegin(GL_LINES);
                glVertex3d( x, -y,-z);
                glVertex3d( x, -y,z);
            glEnd();
            glBegin(GL_LINES);
                glVertex3d( -x, y,-z);
                glVertex3d( -x, y,z);
            glEnd();
            glBegin(GL_LINES);
                glVertex3d( x, y,-z);
                glVertex3d( x, y,z);
            glEnd();

            //4 Top lines
            glBegin(GL_LINES);
                glVertex3d( -x, -y, z);
                glVertex3d( x, -y, z);
            glEnd();
            glBegin(GL_LINES);
                glVertex3d( -x, -y, z);
                glVertex3d( -x, y, z);
            glEnd();
            glBegin(GL_LINES);
                glVertex3d( x, y, z);
                glVertex3d( -x, y, z);
            glEnd();
            glBegin(GL_LINES);
                glVertex3d( x, y, z);
                glVertex3d( x, -y, z);
            glEnd();
            //4 Bottom lines
            glBegin(GL_LINES);
                glVertex3d( -x, -y,-z);
                glVertex3d( x, -y,-z);
            glEnd();
            glBegin(GL_LINES);
                glVertex3d( -x, -y, -z);
                glVertex3d( -x, y, -z);
            glEnd();
            glBegin(GL_LINES);
                glVertex3d( x, y, -z);
                glVertex3d( -x, y, -z);
            glEnd();
            glBegin(GL_LINES);
                glVertex3d( x, y, -z);
                glVertex3d( x, -y, -z);
            glEnd();
            glEnable(GL_LIGHTING);
            glPopMatrix();
    }
}

//render
void B9ModelInstance::RenderGL(bool disableColor,float apha)
{
	unsigned int ls;
	//do a smooth visual transition.
	visualcolor.setRedF(visualcolor.redF() + (currcolor.redF() - visualcolor.redF()) / 2.0);
	visualcolor.setGreenF(visualcolor.greenF() + (currcolor.greenF() - visualcolor.greenF()) / 2.0);
	visualcolor.setBlueF(visualcolor.blueF() + (currcolor.blueF() - visualcolor.blueF()) / 2.0);

	glPushMatrix();
	if (pData->pMain->ModelAphaEnabled())
	{     
		glEnable(GL_BLEND); // 打开混合
        glDisable(GL_DEPTH_TEST); // 关闭深度测试
		if (!disableColor)
			glColor4f(visualcolor.redF(), visualcolor.greenF(), visualcolor.blueF(), apha);
		
	}
	else
	{
		if (!disableColor)
			glColor3f(visualcolor.redF(), visualcolor.greenF(), visualcolor.blueF());
	}
	glTranslatef(pos.x(), pos.y(), pos.z());
	//global z spinin
	glRotatef(rot.z(), 0.0, 0.0, 1.0);
	glRotatef(rot.x(), 1.0, 0.0, 0.0);
	glRotatef(rot.y(), 0.0, 1.0, 0.0);

	glScalef(scale.x(), scale.y(), scale.z());

	if (!isInSupportMode) DrawBounding(); /*画模型包围框*/

	if (isFlipped)//choose which display list to used
	{
		for (ls = 0; ls < pData->flippedDispLists.size(); ls++)
			glCallList(pData->flippedDispLists[ls]);
	}
	else
	{
		for (ls = 0; ls < pData->normDispLists.size(); ls++)
			glCallList(pData->normDispLists[ls]);
	}
	if (pData->pMain->ModelAphaEnabled())//apha <= 0.80
	{
		glDisable(GL_BLEND); // 关闭混合
        glEnable(GL_DEPTH_TEST);
	}
	glPopMatrix();
}

void B9ModelInstance::RenderPickGL()
{
    unsigned int ls,s;

	glPushMatrix();
        glColor4f(pickcolor[0]/255.0,pickcolor[1]/255.0,pickcolor[2]/255.0,0.7);
			glTranslatef(pos.x(),pos.y(),pos.z());
			
                //global z spining
                glRotatef(rot.z(), 0.0, 0.0, 1.0);
                glRotatef(rot.x(), 1.0, 0.0, 0.0);
                glRotatef(rot.y(), 0.0, 1.0, 0.0);
					glScalef(scale.x(),scale.y(),scale.z());
						
                    if(isFlipped)//choose which display list to use
                        for(ls = 0; ls < pData->flippedDispLists.size(); ls++)
                            glCallList(pData->flippedDispLists[ls]);
                    else
                    {
                        for(ls = 0; ls < pData->normDispLists.size(); ls++)
                            glCallList(pData->normDispLists[ls]);
                    }
	glPopMatrix();
}

//This Function is slower because it does not use a display list.
//there is a 16 million + sum triangle limit before overflow...
//assumes the instance is baked and uses the baked triangles;
//subtract tris if for skipping the last triangles in the baked triangle list
//(usefull for support mode)
bool B9ModelInstance::FormTriPickDispLists()
{
    unsigned char r = 1;
    unsigned char g = 0;
    unsigned char b = 0;
    unsigned int l;
    unsigned int t;
    const unsigned int listSize = 10000;//each list to be 10000 triangles big.
    unsigned int tSeamCount = 0;

    //first lets free up existing display lists if there are any
    for( l = 0; l < triPickDispLists.size(); l++)
    {
        glDeleteLists(triPickDispLists[l],1);
    }

    triPickDispLists.emplace_back(glGenLists(1));

    glNewList(triPickDispLists.at(triPickDispLists.size()-1),GL_COMPILE);
    glBegin(GL_TRIANGLES);// Drawing Using Triangles
    for(t = 0; t < triList.size(); t++)//for each triangle
    {
        glColor3ub(r,g,b);
        glNormal3f( triList[t]->normal.x(),triList[t]->normal.y(),triList[t]->normal.z());//normals

        glVertex3f( triList[t]->vertex[0].x(), triList[t]->vertex[0].y(), triList[t]->vertex[0].z());
        glVertex3f( triList[t]->vertex[1].x(), triList[t]->vertex[1].y(), triList[t]->vertex[1].z());
        glVertex3f( triList[t]->vertex[2].x(), triList[t]->vertex[2].y(), triList[t]->vertex[2].z());

        //inc color counter
        r++;
        if(!r)
        {
            g++;
            if(!g)
            {
                b++;
                if(!b)
                    qDebug() << "WARNING! Triangle Pick Overflow!";
            }
        }

        //make a new seam.
        if(tSeamCount >= listSize)
        {
            glEnd();
            glEndList();
            triPickDispLists.emplace_back(glGenLists(1));

            glNewList(triPickDispLists.at(triPickDispLists.size()-1),GL_COMPILE);
            glBegin(GL_TRIANGLES);// Drawing Using Triangles
            tSeamCount = 0;
        }
        tSeamCount++;
    }
    glEnd();
    glEndList();

    //check for errors afterwards
    if(glGetError())
    {
       for( l = 0; l < triPickDispLists.size(); l++)
       {
            glDeleteLists(triPickDispLists[l],1);
       }
       triPickDispLists.clear();
       qDebug() << "TriPick Display List creation failed for Instance " << this;
       qDebug() << "Using Procedural rendering.";

       return false;
    }


    qDebug() << triPickDispLists.size() << "TriPick Display Lists created for Instance " << this;

    return true;
}
void B9ModelInstance::FreeTriPickDispLists()
{
    unsigned int l;
    for( l = 0; l < triPickDispLists.size(); l++)
    {
         glDeleteLists(triPickDispLists[l],1);
    }
    triPickDispLists.clear();
}

void B9ModelInstance::RenderTrianglePickGL()
{
	unsigned int i;
    if(!triPickDispLists.empty())
    {
        for(i = 0; i < triPickDispLists.size(); i++)
            glCallList(triPickDispLists[i]);
    }
    else//else do slow procedural rendering
    {
		unsigned char r = 1;
		unsigned char g = 0;
		unsigned char b = 0;
		unsigned int t;
		
        glBegin(GL_TRIANGLES);// Drawing Using Triangles
        for(t = 0; t < triList.size(); t++)//for each triangle
        {
            glColor3ub(r,g,b);
            glNormal3f( triList[t]->normal.x(),triList[t]->normal.y(),triList[t]->normal.z());//normals

            glVertex3f( triList[t]->vertex[0].x(), triList[t]->vertex[0].y(), triList[t]->vertex[0].z());
            glVertex3f( triList[t]->vertex[1].x(), triList[t]->vertex[1].y(), triList[t]->vertex[1].z());
            glVertex3f( triList[t]->vertex[2].x(), triList[t]->vertex[2].y(), triList[t]->vertex[2].z());

            r++;
            if(!r)
            {
                g++;
                if(!g)
                {
                    b++;
                    if(!b)
                        qDebug() << "WARNING! Triangle Pick Overflow!";
                }
            }
        }
        glEnd();
    }
}

//render a triangle with specific colors on the vertexes based on position inside bounding box.
void B9ModelInstance::RenderSingleTrianglePickGL(unsigned int triIndx)
{

    float vert0X = triList[triIndx]->vertex[0].x();
    float vert0Y = triList[triIndx]->vertex[0].y();
    float vert0Z = triList[triIndx]->vertex[0].z();

    float vert1X = triList[triIndx]->vertex[1].x();
    float vert1Y = triList[triIndx]->vertex[1].y();
    float vert1Z = triList[triIndx]->vertex[1].z();

    float vert2X = triList[triIndx]->vertex[2].x();
    float vert2Y = triList[triIndx]->vertex[2].y();
    float vert2Z = triList[triIndx]->vertex[2].z();

    QVector3D maxbound = triList[triIndx]->maxBound;
    QVector3D minbound = triList[triIndx]->minBound;
    float vert0XPercent = (vert0X - minbound.x())/(maxbound.x() - minbound.x());
    float vert0YPercent = (vert0Y - minbound.y())/(maxbound.y() - minbound.y());
    float vert0ZPercent = (vert0Z - minbound.z())/(maxbound.z() - minbound.z());

    float vert1XPercent = (vert1X - minbound.x())/(maxbound.x() - minbound.x());
    float vert1YPercent = (vert1Y - minbound.y())/(maxbound.y() - minbound.y());
    float vert1ZPercent = (vert1Z - minbound.z())/(maxbound.z() - minbound.z());

    float vert2XPercent = (vert2X - minbound.x())/(maxbound.x() - minbound.x());
    float vert2YPercent = (vert2Y - minbound.y())/(maxbound.y() - minbound.y());
    float vert2ZPercent = (vert2Z - minbound.z())/(maxbound.z() - minbound.z());


    glBegin(GL_TRIANGLES);// Drawing Using Triangles
    if(isFlipped)
    {
        glNormal3f( triList[triIndx]->normal.x(),triList[triIndx]->normal.y(),triList[triIndx]->normal.z());//normals

        glColor3f(vert2XPercent,vert2YPercent,vert2ZPercent);
        glVertex3f( triList[triIndx]->vertex[2].x(),
                    triList[triIndx]->vertex[2].y(),
                    triList[triIndx]->vertex[2].z());


        glColor3f(vert1XPercent,vert1YPercent,vert1ZPercent);
        glVertex3f( triList[triIndx]->vertex[1].x(),
                    triList[triIndx]->vertex[1].y(),
                    triList[triIndx]->vertex[1].z());

        glColor3f(vert0XPercent,vert0YPercent,vert0ZPercent);
        glVertex3f( triList[triIndx]->vertex[0].x(),
                    triList[triIndx]->vertex[0].y(),
                    triList[triIndx]->vertex[0].z());

    }
    else
    {
        glNormal3f( triList[triIndx]->normal.x(),triList[triIndx]->normal.y(),triList[triIndx]->normal.z());//normals

        glColor3f(vert0XPercent,vert0YPercent,vert0ZPercent);
        glVertex3f( triList[triIndx]->vertex[0].x(),
                    triList[triIndx]->vertex[0].y(),
                    triList[triIndx]->vertex[0].z());

        glColor3f(vert1XPercent,vert1YPercent,vert1ZPercent);
        glVertex3f( triList[triIndx]->vertex[1].x(),
                    triList[triIndx]->vertex[1].y(),
                    triList[triIndx]->vertex[1].z());

        glColor3f(vert2XPercent,vert2YPercent,vert2ZPercent);
        glVertex3f( triList[triIndx]->vertex[2].x(),
                    triList[triIndx]->vertex[2].y(),
                    triList[triIndx]->vertex[2].z());
    }
    glEnd();
}

//geometry
void B9ModelInstance::BakeGeometry(bool withsupports)
{
    unsigned long int t;
    unsigned short int v;
    Triangle3D* pNewTri;

	UnBakeGeometry();
	
    //update bounds
    maxbound = QVector3D(-999999.0,-999999.0,-999999.0);
    minbound = QVector3D(999999.0,999999.0,999999.0);

    //since this function is usually where the user is waiting, put up wait cursor.
    Enable_User_Waiting_Cursor();

	//copy the triangles from pData into the list with transforms applied
    for(t = 0; t < pData->triList.size(); t++)
	{
        //all data is copied
        pNewTri = new Triangle3D(pData->triList[t]);

        //APPLY TRANSFORMS TO NORMAL
        //scale with the inverse
        pNewTri->normal *= QVector3D(1/scale.x(),1/scale.y(),1/scale.z());
        //flip
        if(isFlipped)
            pNewTri->normal.setX(-pNewTri->normal.x());

        //rotate
        RotateVector(pNewTri->normal,rot.y(),QVector3D(0,1,0));
        RotateVector(pNewTri->normal,rot.x(),QVector3D(1,0,0));
        RotateVector(pNewTri->normal,rot.z(),QVector3D(0,0,1));

        pNewTri->normal.normalize();//force to unit length again

        for(v=0;v<3;v++)
		{
            //scale triangle vertices 1st
            pNewTri->vertex[v] *= scale;
            if(isFlipped)
                pNewTri->vertex[v].setX(-pNewTri->vertex[v].x());

            //Rotate 2nd
            RotateVector(pNewTri->vertex[v], rot.y(), QVector3D(0,1,0));//y
            RotateVector(pNewTri->vertex[v], rot.x(), QVector3D(1,0,0));//x
            RotateVector(pNewTri->vertex[v], rot.z(), QVector3D(0,0,1));//z

            //Translate 3rd
			pNewTri->vertex[v] += pos;
		}

		//update the triangles bounds
		pNewTri->UpdateBounds();

        //update the instance bounds.
        if(pNewTri->maxBound.x() > this->maxbound.x())
            this->maxbound.setX(pNewTri->maxBound.x());
        if(pNewTri->maxBound.y() > this->maxbound.y())
            this->maxbound.setY(pNewTri->maxBound.y());
        if(pNewTri->maxBound.z() > this->maxbound.z())
            this->maxbound.setZ(pNewTri->maxBound.z());

        if(pNewTri->minBound.x() < this->minbound.x())
            this->minbound.setX(pNewTri->minBound.x());
        if(pNewTri->minBound.y() < this->minbound.y())
            this->minbound.setY(pNewTri->minBound.y());
        if(pNewTri->minBound.z() < this->minbound.z())
            this->minbound.setZ(pNewTri->minBound.z());
        //flip
		if (isFlipped) pNewTri->FlipTri();
        triList.emplace_back(pNewTri);
	}

    //qDebug() << "Baked instance";
    Disable_User_Waiting_Cursor();
}

void B9ModelInstance::UnBakeGeometry()
{
    if(!triList.size())
        return;

    for(unsigned long int i=0;i<triList.size();i++)
    {
        delete triList[i];
    }
    triList.clear();
    //qDebug() << "Unbaked instance";
}
void B9ModelInstance::UpdateBounds()
{
	BakeGeometry();
	UnBakeGeometry();

	//tell the project to update the overal bounds!
    pData->pMain->UpdateInterface();
}

//Called from slicing routine
/*切片准备*/
void B9ModelInstance::PrepareForSlicing(double containerThickness)
{
    BakeGeometry(true);
    SortBakedTriangles("z");
    AllocateTriContainersZ(containerThickness);
    FillTriContainersZ();
}
void B9ModelInstance::FreeFromSlicing()
{
    UnBakeGeometry();
    FreeTriContainers();
}


//sorts the triList in assending altitude and generates and fills containers
//sliceThickness is needed to determine container size and quantity
void B9ModelInstance::SortBakedTriangles(QString axis)
{
    if(axis=="z"||axis=="Z")
        std::sort(triList.begin(),triList.end(), Triangle3D::GreaterBottomAltitude);
    else if(axis=="x"||axis=="X")
        std::sort(triList.begin(),triList.end(), Triangle3D::GreaterLeftAltitude);
    else
        std::sort(triList.begin(),triList.end(), Triangle3D::GreaterFrontAltitude);
}
//分配三角面片到容器中
void B9ModelInstance::AllocateTriContainersZ(double containerThickness)
{
    unsigned int i;
    unsigned int numContainers;
    double modelZExtent;
    B9VerticalTriContainer* newContainer = NULL;
    B9VerticalTriContainer* prevContainer = NULL;

    modelZExtent = maxbound.z() - minbound.z();//模型尺寸范围
    numContainers = modelZExtent/containerThickness; //层数
    if(numContainers <= 0)
        numContainers = 1;//just in case we have a REALLY thin model.

    containerExtents = modelZExtent/numContainers; //实际间距

    //now lets start generating containers and linking them
    for( i = 0; i < numContainers; i++ )//bottom -> up
    {
        newContainer = new B9VerticalTriContainer();

        newContainer->minZ = minbound.z() + containerExtents*i; //设置每个容器的最小高度
        newContainer->maxZ = newContainer->minZ + containerExtents;//设置容器的最大高度
        newContainer->downContainer = prevContainer; //下部容器

        if(prevContainer != NULL)
            prevContainer->upContainer = newContainer; //上部容器

        prevContainer = newContainer; //重新设置上层

        triContainers.emplace_back(newContainer);
    }

    qDebug() << "num containers created" << triContainers.size();
}

//分配三角面片到容器中
void B9ModelInstance::AllocateTriContainersX(double containerThickness)
{
    unsigned int i;
    unsigned int numContainers;
    double modelXExtent;
    B9VerticalTriContainer* newContainer = NULL;
    B9VerticalTriContainer* prevContainer = NULL;

    modelXExtent = maxbound.x() - minbound.x();//模型尺寸范围
    numContainers = modelXExtent/containerThickness; //层数
    if(numContainers <= 0)
        numContainers = 1;//just in case we have a REALLY thin model.

    containerExtents = modelXExtent/numContainers; //实际间距

    //now lets start generating containers and linking them
    for( i = 0; i < numContainers; i++ )//bottom -> up
    {
        newContainer = new B9VerticalTriContainer();

        newContainer->minX = minbound.x() + containerExtents*i; //设置每个容器的最小高度
        newContainer->maxX = newContainer->minX + containerExtents;//设置容器的最大高度
        newContainer->downContainer = prevContainer; //下部容器

        if(prevContainer != NULL)
            prevContainer->upContainer = newContainer; //上部容器

        prevContainer = newContainer; //重新设置上层

        triContainers.emplace_back(newContainer);
    }

    qDebug() << "num containers created" << triContainers.size();
}

void B9ModelInstance::AllocateTriContainersY(double containerThickness)
{
    unsigned int i;
    unsigned int numContainers;
    double modelYExtent;
    B9VerticalTriContainer* newContainer = NULL;
    B9VerticalTriContainer* prevContainer = NULL;

    modelYExtent = maxbound.y() - minbound.y();//模型尺寸范围
    numContainers = modelYExtent/containerThickness; //层数
    if(numContainers <= 0)
        numContainers = 1;//just in case we have a REALLY thin model.

    containerExtents = modelYExtent/numContainers; //实际间距

    //now lets start generating containers and linking them
    for( i = 0; i < numContainers; i++ )//bottom -> up
    {
        newContainer = new B9VerticalTriContainer();

        newContainer->minY = minbound.y() + containerExtents*i; //设置每个容器的最小高度
        newContainer->maxY = newContainer->minY + containerExtents;//设置容器的最大高度
        newContainer->downContainer = prevContainer; //下部容器

        if(prevContainer != NULL)
            prevContainer->upContainer = newContainer; //上部容器

        prevContainer = newContainer; //重新设置上层

        triContainers.emplace_back(newContainer);
    }

    qDebug() << "num containers created" << triContainers.size();
}

//walk through the sorted triangle list and fill the tri containers effieciently
void B9ModelInstance::FillTriContainersZ()
{
    unsigned int tIndx;
    B9VerticalTriContainer* currContainer;
    B9VerticalTriContainer* iterContainer;
    Triangle3D* currTri;

    qDebug() << "B9ModelInstance: filling tri containers...";

    currContainer = triContainers[0];

    for(tIndx = 0; tIndx < triList.size(); tIndx++)//已排序，从低到高  bottom -> top
    {
        currTri = triList[tIndx];
        //first move referernce base if needed
        while(!currContainer->TriangleFitsZ(currTri))
        {
            if(currContainer->upContainer == NULL)
            {
                qDebug() << "ERROR: last container exists below model top";
            }
            currContainer = currContainer->upContainer;
        }
        iterContainer = currContainer;

        while((iterContainer != NULL) && (iterContainer->TriangleFitsZ(currTri)))
        {
            iterContainer->tris.emplace_back(currTri);
            iterContainer = iterContainer->upContainer;
        }
    }
}
void B9ModelInstance::FillTriContainersX()
{
    unsigned int tIndx;
    B9VerticalTriContainer* currContainer;
    B9VerticalTriContainer* iterContainer;
    Triangle3D* currTri;

    qDebug() << "B9ModelInstance: filling tri containers...";

    currContainer = triContainers[0];

    for(tIndx = 0; tIndx < triList.size(); tIndx++)//已排序，从低到高  bottom -> top
    {
        currTri = triList[tIndx];
        //first move referernce base if needed
        while(!currContainer->TriangleFitsX(currTri))
        {
            if(currContainer->upContainer == NULL)
            {
                qDebug() << "ERROR: last container exists below model top";
            }
            currContainer = currContainer->upContainer;
        }
        iterContainer = currContainer;

        while((iterContainer != NULL) && (iterContainer->TriangleFitsX(currTri)))
        {
            currTri->UpdateTriAngle();
            if(currTri->tobesupported(90))
                iterContainer->tris.emplace_back(currTri);

            iterContainer = iterContainer->upContainer;
        }
    }
}

void B9ModelInstance::FillTriContainersY()
{
    unsigned int tIndx;
    B9VerticalTriContainer* currContainer;
    B9VerticalTriContainer* iterContainer;
    Triangle3D* currTri;

    qDebug() << "B9ModelInstance: filling tri containers...";

    currContainer = triContainers[0];

    for(tIndx = 0; tIndx < triList.size(); tIndx++)//已排序，从低到高  bottom -> top
    {
        currTri = triList[tIndx];
        //first move referernce base if needed
        while(!currContainer->TriangleFitsY(currTri))
        {
            if(currContainer->upContainer == NULL)
            {
                qDebug() << "ERROR: last container exists below model top";
            }
            currContainer = currContainer->upContainer;
        }
        iterContainer = currContainer;

        while((iterContainer != NULL) && (iterContainer->TriangleFitsY(currTri)))
        {
            iterContainer->tris.emplace_back(currTri);
            iterContainer = iterContainer->upContainer;
        }
    }
}


std::vector<Triangle3D*>* B9ModelInstance::GetTrianglesAroundX(double xAltitude)
{
    B9VerticalTriContainer* targetContainer;

    unsigned int indx = int(minbound.x() + xAltitude*containerExtents);//根据当前高度得到序号
    if(indx <= 0) indx = 0;
    if(indx > triContainers.size()-1)
        indx = triContainers.size()-1;

    targetContainer = triContainers[ indx ]; //根据高度得到当前容器

    //just in case - well double check that this container inclues this zAltitude
    while((targetContainer->upContainer != NULL) && (targetContainer->maxX < xAltitude))//go up
    {
        targetContainer = targetContainer->upContainer;
    }
    while((targetContainer->downContainer != NULL) && (targetContainer->minX > xAltitude))//go down
    {
        targetContainer = targetContainer->downContainer;
    }

    return &targetContainer->tris;
}

std::vector<Triangle3D*>* B9ModelInstance::GetTrianglesAroundY(double yAltitude)
{
    B9VerticalTriContainer* targetContainer;

    unsigned int indx = int(minbound.y() + yAltitude*containerExtents);//根据当前高度得到序号
    if(indx <= 0) indx = 0;
    if(indx > triContainers.size()-1)
        indx = triContainers.size()-1;

    targetContainer = triContainers[ indx ]; //根据高度得到当前容器

    //just in case - well double check that this container inclues this zAltitude
    while((targetContainer->upContainer != NULL) && (targetContainer->maxY < yAltitude))//go up
    {
        targetContainer = targetContainer->upContainer;
    }
    while((targetContainer->downContainer != NULL) && (targetContainer->minY > yAltitude))//go down
    {
        targetContainer = targetContainer->downContainer;
    }

    return &targetContainer->tris;
}

std::vector<Triangle3D*>* B9ModelInstance::GetTrianglesAroundZ(double zAltitude)
{
    B9VerticalTriContainer* targetContainer;
    if (triContainers.empty())
        return nullptr;

    unsigned int indx = int(minbound.z() + zAltitude*containerExtents);//根据当前高度得到序号
    if(indx <= 0) indx = 0;
    if(indx > triContainers.size()-1)
        indx = triContainers.size()-1;

    targetContainer = triContainers[ indx ]; //根据高度得到当前容器

    //just in case - well double check that this container inclues this zAltitude
    while((targetContainer->upContainer != NULL) && (targetContainer->maxZ < zAltitude))//go up
    {
        targetContainer = targetContainer->upContainer;
    }
    while((targetContainer->downContainer != NULL) && (targetContainer->minZ > zAltitude))//go down
    {
        targetContainer = targetContainer->downContainer;
    }

    return &targetContainer->tris;
}


void B9ModelInstance::FreeTriContainers()
{
    unsigned int i;
    for(i = 0; i < triContainers.size(); i++)
    {
        delete triContainers[i];
    }
    triContainers.clear();
}


//////////////////////////////////////////////////////////
//Private
///////////////////////////////////////////////////////////

void B9ModelInstance::CorrectRot(QVector3D &rot)
{
	while (rot.x() < 0)
        rot += QVector3D(360,0,0);
    while (rot.x() >= 360 )
        rot -= QVector3D(360,0,0);

	while (rot.y() < 0)
        rot += QVector3D(0,360,0);
    while (rot.y() >= 360 )
        rot -= QVector3D(0,360,0);

	while (rot.z() < 0)
        rot += QVector3D(0,0,360);
    while (rot.z() >= 360 )
        rot -= QVector3D(0,0,360);
	pData->rot = rot;
}
void B9ModelInstance::CorrectScale(QVector3D &scl)
{
	if (scl.x() <= INSTANCE_MIN_SCALE)
		scl.setX(INSTANCE_MIN_SCALE);

	if (scl.y() <= INSTANCE_MIN_SCALE)
		scl.setY(INSTANCE_MIN_SCALE);

	if (scl.z() <= INSTANCE_MIN_SCALE)
		scl.setZ(INSTANCE_MIN_SCALE);
}
void B9ModelInstance::SetInSupportMode(bool isSupportMode)
{
    if (this->isFlipped)
    {
        this->pData->rot = this->rot;
        this->pData->FormFlippedDisplayLists(isSupportMode);
    }
    else
    {
        this->pData->rot = this->rot;
        this->pData->FormNormalDisplayLists(isSupportMode);
    }
}


