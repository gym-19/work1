
#include "logfilemanager.h"
#include <QTime>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QUrl>
#include <QDebug>
#include <QApplication>
#include <QDesktopServices>
#include "OS_Wrapper_Functions.h"
//“是否把 Debug 信息写进文件”的全局开关。
bool bGlobalPrinting;

QString sLogFileName;
//Qt 每产生一条 qDebug 都会调这个函数；
void messageHandler(QtMsgType type,const char *msg)
{
    /*准备写文件：
    outFile 对应日志文件
    ts 是文本流，负责编码、换行
    txt 是最终要写入的一行内容*/
    QFile outFile(sLogFileName);
    QTextStream ts;
    QString txt;
    //时间戳，精确到毫秒
    txt = QDateTime::currentDateTime().toString("yy.MM.dd hh:mm:ss.zzz");
    switch (type) 
	{
     /*如果是 qDebug()：
     只要开关 bGlobalPrinting 为 false，就同时往 stderr 和文件各写一份。
     文件采用“追加”模式，写完立刻关文件，防止崩溃时丢缓存。
     行尾用 \r\n 兼容 Windows 记事本。
     */
    case QtDebugMsg:
        if(!bGlobalPrinting){
            fprintf(stderr, "Debug: %s\n", msg);
            txt += QString("  : %1").arg(msg);
            outFile.open(QIODevice::WriteOnly | QIODevice::Append);
            ts.setDevice(&outFile);
            ts << txt << "\r" << endl;
            outFile.close();
        }
        break;
    //其余级别目前只打印到终端，不落地文件
    case QtWarningMsg:
        fprintf(stderr, "Warning: %s\n", msg);
    break;
    case QtCriticalMsg:
        fprintf(stderr, "Critical: %s\n", msg);
    break;
    case QtFatalMsg:
        fprintf(stderr, "Fatal: %s\n", msg);
    }
    if(type== QtFatalMsg)
        abort();
    //qFatal 默认会自杀，但 Qt4/5 行为略有差异；这里手动 abort() 确保立即终止，防止继续乱飞。
}

LogFileManager::LogFileManager(QString sLogFile, QString sHeader)
{
    bGlobalPrinting = false;
    QFile::remove(sLogFile);
    sLogFileName = sLogFile;

    QFile outFile(sLogFile);
    outFile.open(QIODevice::WriteOnly | QIODevice::Append);
    QTextStream ts(&outFile);
    ts << sHeader << "\r\n\r" << endl;
    outFile.close();
}

LogFileManager::~LogFileManager()
{
}

void LogFileManager::setPrinting(bool bPrinting)
{
    bGlobalPrinting = bPrinting;
}

void LogFileManager::openLogFileInFolder()
{
    QString path = CROSS_OS_GetDirectoryFromLocationTag("DOCUMENTS_DIR");
    path += "/" + sLogFileName;
    qDebug() << "Log File Location "+path;
    path = "file:///" + path;
    QDesktopServices::openUrl(QUrl(path));
}

