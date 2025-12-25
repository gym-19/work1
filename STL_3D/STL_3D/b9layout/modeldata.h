//原始模型数据 POD 结构。
#ifndef MODELDATA_H
#define MODELDATA_H

#include <QString>
#include "b9layout.h"
#include "triangle3d.h"
#include "b9modelinstance.h"
#include <vector>

class B9Layout;

class ModelData 
{
    friend class B9ModelInstance;

public:
    ModelData(B9Layout* main, bool bypassDisplayLists = false);
	~ModelData();
	
	QString GetFilePath();
	QString GetFileName();
	
	//data loading
	bool LoadIn(QString filepath); //returns success
	
	//instance
	B9ModelInstance* AddInstance();
	int loadedcount;


	//render
    // the model can potentially own
    // multiply display lists, allowing
    // the graphics driver to better allocate
    // the memory needed for very large models.
    // these flipped  lists are generated when needed.
    // -Form functions are recursive
    std::vector<unsigned int> normDispLists;
    std::vector<unsigned int> flippedDispLists;

    void getRGB(long i,long full,unsigned char &r,unsigned char &g,unsigned char &b);
	bool FormFlippedDisplayLists(bool isSupportMode = false);
	bool FormNormalDisplayLists(bool isSupportMode = false);

    float m_supportAngle; //֧ ŽǶ 
    QVector3D rot;//ƫת  ֧         ¼   

    //geometry
    std::vector<Triangle3D> triList;
	QVector3D maxbound;
	QVector3D minbound;

	std::vector<B9ModelInstance*> instList;
    B9Layout* pMain;
private:
	QString filepath;//physical filepath
	QString filename;//filename (larry.stl)

	//utility
	void CenterModel();//called by loadin to adjust the model to have a center at 0,0,0

	//render
    int displaySkipping; //how many triangles to skip when rendering huge objects.
    bool bypassDispLists;
	
    int GetGLError();
};
#endif
