

#include "modeldata.h"
#include "b9modelloader.h"
#include "loadingbar.h"
#include <QTranslator>
#include <QtOpenGL>
#include <QFileInfo>
#include <QSettings>
#include <QDebug>



//////////////////////////////////////
//Public 
//////////////////////////////////////
ModelData::ModelData(B9Layout* main, bool bypassDisplayLists)
{
	pMain = main;
	filepath = "";
    loadedcount = 0;
    displaySkipping = 0;
    bypassDispLists = bypassDisplayLists;

	rot = QVector3D(0.0, 0.0, 0.0);
	m_supportAngle = 50.0f;
	maxbound = QVector3D(-999999.0,-999999.0,-999999.0);
	minbound = QVector3D(999999.0,999999.0,999999.0);
}

ModelData::~ModelData()
{
    unsigned int i;
    triList.clear();
	for(i=0; i < instList.size();i++)
	{
		delete instList[i];
	}
    for( i = 0; i < normDispLists.size(); i++)
    {
        glDeleteLists(normDispLists[i],1);
    }
    for( i = 0; i < flippedDispLists.size(); i++)
    {
        glDeleteLists(flippedDispLists[i],1);
    }
}

QString ModelData::GetFilePath()
{	
	return filepath;
}
QString ModelData::GetFileName()
{
	return filename;
}

//ģ        data loading
bool ModelData::LoadIn(QString filepath)
{	
    bool loaderReady;
    bool abort;

    STLTri* pLoadedTri = NULL;
    Triangle3D newtri;

	this->filepath = filepath;
	
	if(filepath.isEmpty())
		return false;
	
	//extract filename from path!
    filename = QFileInfo(filepath).fileName();

    B9ModelLoader mLoader(filepath,loaderReady,NULL);

    if(loaderReady == false)//error opening model data
	{
        //display Loader Error
		QMessageBox msgBox;
        msgBox.setText(mLoader.GetError());
        msgBox.exec();
		return false;
	}

    //make a progress bar and connect it to
    LoadingBar loadbar(0,100);
    loadbar.useCancelButton(false);
    loadbar.setDescription("Importing: " + filename);
    QObject::connect(&mLoader,SIGNAL(PercentCompletedUpdate(qint64,qint64)),&loadbar,SLOT(setProgress(qint64,qint64)));

    //now we are ready to walk the loader through reading each triangle
    //and copying it into the this model data.
    QVector3D p0;
    bool firstP0 =true;
    while(mLoader.LoadNextTri(pLoadedTri,abort))
    {
        if(abort)
        {
            //display Loader abort error
            QMessageBox msgBox;
            msgBox.setText(mLoader.GetError());
            msgBox.exec();
            return false;
        }
        else
        {

//            newtri.normal.setX(pLoadedTri->nx);
//            newtri.normal.setY(pLoadedTri->ny);
//            newtri.normal.setZ(pLoadedTri->nz);

            newtri.vertex[0].setX(pLoadedTri->x0); newtri.vertex[0].setY(pLoadedTri->y0);  newtri.vertex[0].setZ(pLoadedTri->z0);
            newtri.vertex[1].setX(pLoadedTri->x1); newtri.vertex[1].setY(pLoadedTri->y1);  newtri.vertex[1].setZ(pLoadedTri->z1);
            newtri.vertex[2].setX(pLoadedTri->x2); newtri.vertex[2].setY(pLoadedTri->y2);  newtri.vertex[2].setZ(pLoadedTri->z2);

            //use right hand rule for importing normals - ignore file normals..
            newtri.UpdateNormalFromGeom();

            delete pLoadedTri;

            if(firstP0)
            {
                p0 = newtri.vertex[0];
                firstP0=false;
            }
            newtri.UpdateBounds();
            triList.emplace_back(newtri);
        }
    }

    qDebug() << "Loaded triangles: " << triList.size();
	//now center it!
	CenterModel();

    //generate a normal display lists.

    int displaySuccess = FormNormalDisplayLists();

    if(displaySuccess)
        return true;
    else
        return false;
}
//instance
B9ModelInstance* ModelData::AddInstance()
{
	loadedcount++;
	B9ModelInstance* pNewInst = new B9ModelInstance(this);
	instList.emplace_back(pNewInst);
	pNewInst->SetTag(filename + " " + QString().number(loadedcount));
	return pNewInst;
}


//////////////////////////////////////
//Private
//////////////////////////////////////
void ModelData::CenterModel()
{
	//figure out what to current center of the models counds is..
    unsigned int f;
    unsigned int v;
	QVector3D center;


	for(f=0;f<triList.size();f++)
	{
		for(v=0;v<3;v++)
		{
			//update the models bounds.
			//max
            if(triList[f].maxBound.x() > maxbound.x())
			{
                maxbound.setX(triList[f].vertex[v].x());
			}
            if(triList[f].maxBound.y() > maxbound.y())
			{
                maxbound.setY(triList[f].vertex[v].y());
			}
            if(triList[f].maxBound.z() > maxbound.z())
			{
                maxbound.setZ(triList[f].vertex[v].z());
			}
			
			//mins
            if(triList[f].minBound.x() < minbound.x())
			{
                minbound.setX(triList[f].vertex[v].x());
			}
            if(triList[f].minBound.y() < minbound.y())
            {
                minbound.setY(triList[f].vertex[v].y());
			}
            if(triList[f].minBound.z() < minbound.z())
			{
                minbound.setZ(triList[f].vertex[v].z());
			}
		}
	}

	center = (maxbound + minbound)*0.5;

    for(f=0;f<triList.size();f++)
	{
		for(v=0;v<3;v++)
		{
            triList[f].vertex[v] -= center;
		}
        triList[f].UpdateBounds(); // since we are moving every triangle, we need to update their bounds too.
	}
	maxbound -= center;
	minbound -= center;
}
/*ʡ     ⲿ  setInterval*/
void  ModelData::getRGB(long i,long full,unsigned char &r,unsigned char &g,unsigned char &b)
{
    // i=0; //  ǰ    λ  
    // full;  //        
    if(i<full/3)
    {
        r=255;
        g=(255*3*i)/full;
        b=0;
    }
    else if(i<full/2)
    {
        r=750-(i*250*6)/full;
        g=255;
        b=0;
    }
    else if(i<(full*2)/3)
    {
        r=0;
        g=255;
        b=(i*250*6)/full-750;
    }
    else if(i<(full*5)/6)
    {
        r=0;
        g=1250-(i*250*6)/full;
        b=255;
    }
    else
    {
        r=(150*i*6)/full-750;
        g=0;
        b=255;
    }
}

//rendering
//generate opengl display list, flipx generates with inverted x normals and vertices
bool ModelData::FormNormalDisplayLists(bool isSupportMode) //returns opengl error enunum.
{
    unsigned int l;
    unsigned int t;
    const unsigned int listSize = 10000;//each list to be 10000 triangles big.
    unsigned int tSeamCount = 0;

    //first lets free up existing display lists if there are any
    for( l = 0; l < normDispLists.size(); l++)
    {
        glDeleteLists(normDispLists[l],1);
    }

    if(bypassDispLists)
        return true;

    normDispLists.emplace_back(glGenLists(1));
    if(normDispLists.at(normDispLists.size()-1) == 0)
        return false;//failure to allocate a list index???

    glNewList(normDispLists.at(normDispLists.size()-1),GL_COMPILE);
    glBegin(GL_TRIANGLES);// Drawing Using Triangles    
    long full= 256*256*256;
    double ratio = double(maxbound.z()-minbound.z())/double(full);
    for(t = 0; t < triList.size(); t = t + 1 + displaySkipping)//for each triangle
    {
        glNormal3f(triList[t].normal.x(),triList[t].normal.y(),triList[t].normal.z());//normals

		if (isSupportMode)
		{
			triList[t].UpdateTriAngle(rot);
//            if ((triList[t].tobesupported(90)))
            {
                for(int v=0;v<3;v++)
                {
                    long h= double(triList[t].vertex[v].z()-minbound.z())/ratio;
                    unsigned char r=0,g=0,b=0;
                    getRGB(h,full,r,g,b);
                    glColor3ub(r,g,b);
                    glVertex3f(triList[t].vertex[v].x(),
                               triList[t].vertex[v].y(),
                               triList[t].vertex[v].z());
                }
            }
//			else
//            {
//                //continue;
//				glColor3f(0.4f, 0.4f, 0.4f);;//    ֧ ŽǶ       ɫ
//                glVertex3f( triList[t].vertex[0].x(), triList[t].vertex[0].y(), triList[t].vertex[0].z());
//                glVertex3f( triList[t].vertex[1].x(), triList[t].vertex[1].y(), triList[t].vertex[1].z());
//                glVertex3f( triList[t].vertex[2].x(), triList[t].vertex[2].y(), triList[t].vertex[2].z());
//            }
		}
        else
        {
            glVertex3f( triList[t].vertex[0].x(), triList[t].vertex[0].y(), triList[t].vertex[0].z());
            glVertex3f( triList[t].vertex[1].x(), triList[t].vertex[1].y(), triList[t].vertex[1].z());
            glVertex3f( triList[t].vertex[2].x(), triList[t].vertex[2].y(), triList[t].vertex[2].z());
        }


        //make a new seam.
        if(tSeamCount >= listSize)
        {
            glEnd();
            glEndList();
            normDispLists.emplace_back(glGenLists(1));
            if(normDispLists.at(normDispLists.size()-1) == 0)
                return false;//failure to allocate a list index???

            //when creating a seam check for graphics error
            int err = GetGLError();
            if(err)
            {
                if(err == GL_OUT_OF_MEMORY)
                {
                    displaySkipping += 10;
                    return FormNormalDisplayLists();
                }
                else
                    return false;
            }

            glNewList(normDispLists.at(normDispLists.size()-1),GL_COMPILE);
            glBegin(GL_TRIANGLES);// Drawing Using Triangles
            tSeamCount = 0;
        }

        tSeamCount++;
    }
    glEnd();
    glEndList();

    int err = GetGLError();
    if(err)
    {
        if(err == GL_OUT_OF_MEMORY)
        {
            displaySkipping += 10;
            return FormNormalDisplayLists();
        }
        else
            return false;
    }
    qDebug() << normDispLists.size() << "Normal Display Lists created for model " << filename;
    return true;

}


bool ModelData::FormFlippedDisplayLists(bool isSupportMode) //returns opengl error enunum.
{
    unsigned int l;
    unsigned int t;
    const unsigned int listSize = 10000;//each list to be 10000 triangles big.
    unsigned int tSeamCount = 0;

    //first lets free up existing display lists if there are any
    for( l = 0; l < flippedDispLists.size(); l++)
    {
        glDeleteLists(flippedDispLists[l],1);
    }

    if(bypassDispLists)
        return true;


    flippedDispLists.emplace_back(glGenLists(1));
    if(flippedDispLists.at(flippedDispLists.size()-1) == 0)
        return false;//failure to allocate a list index???

    glNewList(flippedDispLists.at(flippedDispLists.size()-1),GL_COMPILE);
    glBegin(GL_TRIANGLES);// Drawing Using Triangles
    long full= 256*256*256;
    double ratio = double(maxbound.z()-minbound.z())/double(full);
    for(t = 0; t < triList.size(); t = t + 1 + displaySkipping)//for each triangle
    {
        glNormal3f(-triList[t].normal.x(),triList[t].normal.y(),triList[t].normal.z());//normals
		if (isSupportMode)
		{
			triList[t].UpdateTriAngle(rot);
 //           if ((triList[t].tobesupported(90)))
            {
                for(int v=0;v<3;v++)
                {
                    long h= double(triList[t].vertex[v].z()-minbound.z())/ratio;
                    unsigned char r=0,g=0,b=0;
                    getRGB(h,full,r,g,b);
                    glColor3ub(r,g,b);
                    glVertex3f( -triList[t].vertex[(v+2)%3].x(), triList[t].vertex[(v+2)%3].y(), triList[t].vertex[(v+2)%3].z());
                }
            }
//			else
//            {
//                //continue;
//				glColor3f(0.4f, 0.4f, 0.4f);;//    ֧ ŽǶ       ɫ
//                glVertex3f( -triList[t].vertex[2].x(), triList[t].vertex[2].y(), triList[t].vertex[2].z());
//                glVertex3f( -triList[t].vertex[1].x(), triList[t].vertex[1].y(), triList[t].vertex[1].z());
//                glVertex3f( -triList[t].vertex[0].x(), triList[t].vertex[0].y(), triList[t].vertex[0].z());
//            }
		}
        else
        {
            glVertex3f( -triList[t].vertex[2].x(), triList[t].vertex[2].y(), triList[t].vertex[2].z());
            glVertex3f( -triList[t].vertex[1].x(), triList[t].vertex[1].y(), triList[t].vertex[1].z());
            glVertex3f( -triList[t].vertex[0].x(), triList[t].vertex[0].y(), triList[t].vertex[0].z());
        }

       //make a new seam.
        if(tSeamCount >= listSize)
        {
            glEnd();
            glEndList();
            flippedDispLists.emplace_back(glGenLists(1));
            if(flippedDispLists.at(flippedDispLists.size()-1) == 0)
                return false;//failure to allocate a list index???

            //when creating a seam check for graphics error
            int err = GetGLError();
            if(err)
            {
                if(err == GL_OUT_OF_MEMORY)
                {
                    displaySkipping += 10;
                    return FormFlippedDisplayLists();
                }
                else
                    return false;
            }

            glNewList(flippedDispLists.at(flippedDispLists.size()-1),GL_COMPILE);
            glBegin(GL_TRIANGLES);// Drawing Using Triangles
            tSeamCount = 0;
        }

        tSeamCount++;
    }
    glEnd();
    glEndList();

    int err = GetGLError();
    if(err)
    {
        if(err == GL_OUT_OF_MEMORY)
        {
            displaySkipping += 10;
            return FormFlippedDisplayLists();
        }
        else
            return false;
    }

    qDebug() << flippedDispLists.size() << "Flipped Display Lists created for model " << filename;


    return true;

}

int ModelData::GetGLError()
{
    int displayerror = glGetError();

    if(displayerror)
    {
        //display Assimp Error
        qDebug() << "Display List Error: " << displayerror; //write to log as well.
        QMessageBox msgBox;

        switch(displayerror)
        {
        case GL_OUT_OF_MEMORY:
            msgBox.setText("OpenGL Error:  GL_OUT_OF_MEMORY\nModel is too large to render on your graphics card.\nAttemping To Draw Sparse Triangles.");
            break;
        case GL_INVALID_ENUM:
            msgBox.setText("OpenGL Error:  GL_INVALID_ENUM");
            break;
        case GL_INVALID_VALUE:
            msgBox.setText("OpenGL Error:  GL_INVALID_VALUE");
            break;
        case GL_INVALID_FRAMEBUFFER_OPERATION:
            msgBox.setText("OpenGL Error:  GL_INVALID_FRAMEBUFFER_OPERATION");
            break;
        case GL_STACK_UNDERFLOW:
            msgBox.setText("OpenGL Error:  GL_STACK_UNDERFLOW");
            break;
        case GL_STACK_OVERFLOW:
            msgBox.setText("OpenGL Error:  GL_STACK_OVERFLOW");
            break;
        default:
            break;
        }

        msgBox.exec();
        return displayerror;
   }
   else
        return 0;

}
