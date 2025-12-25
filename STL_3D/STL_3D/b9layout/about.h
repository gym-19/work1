#ifndef ABOUOT_H
#define ABOUOT_H
//“关于”对话框的 UI 绑定类（对应 about.ui）
#include <QWidget>
#include <QDesktopServices>         // 用来打开系统外部浏览器/邮件客户端
#include <QUrl>                     // URL 封装类

namespace Ui {
class Abouot;
}

class Abouot : public QWidget
{
    Q_OBJECT    // 启用元对象系统

public:
    explicit Abouot(QWidget *parent = 0);
    ~Abouot();
    void setLanguage();         // 重新加载翻译
    void setVersion();          // 设置版本号
    void setPublishDate();      // 设置发布日期
    void getVersion();          // 把版本号填到 label
    void getPublishDate();      // 把发布日期填到 label
public slots:
    void openUrl(QString url);                  // 点击超链接时打开浏览器
    void setNetworkPic(const QString &szUrl);   // 下载网络图片并显示

private:
    Ui::Abouot *ui;
};

#endif // ABOUOT_H
