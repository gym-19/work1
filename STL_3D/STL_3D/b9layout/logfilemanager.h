//日志单例，写文件/控制台。
#ifndef LOGFILEMANAGER_H
#define LOGFILEMANAGER_H
#include <QString>

class LogFileManager
{
public:
    /*构造函数：
    如果调用者没给文件名，默认叫 LogFile.txt
    如果调用者没给表头，默认写一行 Log File Entries*/
    LogFileManager(QString sLogfile = "LogFile.txt", QString sHeader = "Log File Entries");
    ~LogFileManager();
    void openLogFileInFolder();//一键帮用户打开日志文件所在文件夹，并高亮选中该文件
    void setPrinting(bool bPrinting);//运行时动态开关：是否把 qDebug() 的内容写进文件。
};

#endif // LOGFILEMANAGER_H
