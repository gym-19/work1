//工程文档数据模型（一次 3D 排版作业的所有参数）
#ifndef B9LAYOUTPROJECTDATA_H
#define B9LAYOUTPROJECTDATA_H
#include <QStringList>
#include <QVector3D>
#include <QVector2D>
#include <vector>
#include "b9layout.h"

class B9Layout;
class B9LayoutProjectData : public QObject
{
	Q_OBJECT
public:
    B9LayoutProjectData();
    ~B9LayoutProjectData();

	//File Access:
	void New();//Clears out internal project data, creates a new one with defualts
    bool Open(QString filepath, bool withoutVisuals = false); //returns success
	bool Save(QString filepath); //returns success

	//Structure Access:
	//Gets
	bool IsDirtied();
	QString GetFileName();//untitled if not saved yet
	QStringList GetModelFileList();
	QVector3D GetBuildSpace();
    QString GetJobName();
    QString GetJobDescription();

	//Sets
	void SetDirtied(bool dirt);
	void SetBuildSpaceSize(QVector3D size); /*设置底盘尺寸*/
    void SetJobName(QString);
    void SetJobDescription(QString);
	
    B9Layout* pMain;
signals:
	void DirtChanged(bool dirt);
	void ProjectLoaded();

private:
	bool dirtied;
    QString mfilename;//模型名称
	QStringList modelfilelist; //模型列表
	QVector3D dimentions; //打印尺寸
    QString jobExportName;//used when slicing to a job file.
    QString jobExportDesc;

    void LoadDefaults();
    void PromptFindLostModel(B9ModelInstance* &pinst, QString modelPath);//prompts the user to find the lost model returns true if found.

};
#endif
