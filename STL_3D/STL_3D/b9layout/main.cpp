#include <QApplication>
#include <QCloseEvent>
#include <QDesktopWidget>
#include "logfilemanager.h"
#include "b9layout/b9layout.h"
#include "OS_Wrapper_Functions.h"
#include "b9Modelstructure.h"
#include <DbgHelp.h>

LONG ApplicationCrashHandler(EXCEPTION_POINTERS *pException)
{//程式异常捕获
    /*
      ***保存数据代码***
    */
    //创建 Dump 文件
    QString dumpname = QDateTime::currentDateTime().toString("yyyy-MM-dd-hh_mm_ss")+".dmp";
    std::wstring wlpstr = dumpname.toStdWString();
    LPCWSTR lpcwStr = wlpstr.c_str();
    HANDLE hDumpFile = CreateFile(lpcwStr, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if( hDumpFile != INVALID_HANDLE_VALUE)
    {
        //Dump信息
        MINIDUMP_EXCEPTION_INFORMATION dumpInfo;
        dumpInfo.ExceptionPointers = pException;
        dumpInfo.ThreadId = GetCurrentThreadId();
        dumpInfo.ClientPointers = TRUE;
        //写入Dump文件内容
        MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), hDumpFile, MiniDumpNormal, &dumpInfo, NULL, NULL);
    }
    //这里弹出一个错误对话框并退出程序
    EXCEPTION_RECORD* record = pException->ExceptionRecord;
    QString errCode(QString::number(record->ExceptionCode,16));//赋予异常的代码
    QString errAdr(QString::number((unsigned long long)record->ExceptionAddress,16));//异常发生的地址
    QString errMod;
    QMessageBox::critical(NULL,QString("Program Abort:"),"Please conntact for help !"+
        QString("errCode:%1,errAdr:%2").arg(errCode).arg(errAdr),
        QMessageBox::Ok);
    return EXCEPTION_EXECUTE_HANDLER;
}


int main(int argc, char *argv[])
{
    //QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF8"));
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("GB2312"));
    //设置本地编码为 GB2312（简体中文），防止中文乱码。
    QApplication a(argc, argv);//创建 Qt 应用对象，管理整个程序的生命周期。
    QCoreApplication::setOrganizationName("Richopto 3D, LLC");
    QCoreApplication::setOrganizationDomain("Richopto 3D.com");
    QCoreApplication::setApplicationName(("Richopto 3D V1.0"));
    //设置应用的组织名称、域名和应用名称，用于配置文件存储路径等。

    //import premade stls for support structures
    B9ModelStructure::ImportAttachmentDataFromStls();//导入预定义的 STL 文件作为支撑结构附件，供后续模型布局使用。

#ifdef Q_OS_WIN
    SetUnhandledExceptionFilter((LPTOP_LEVEL_EXCEPTION_FILTER)ApplicationCrashHandler);//注册异常捕获函数
#endif

    B9Layout layout;
    layout.show();
    //创建主窗口对象并显示。
    qApp->setQuitOnLastWindowClosed(true);//设置当最后一个窗口关闭时，程序自动退出。
    a.connect(&a,SIGNAL(lastWindowClosed()),&a,SLOT(quit()));

    return a.exec();
    //进入 Qt 主事件循环，程序开始运行，直到用户关闭窗口或崩溃。
}
