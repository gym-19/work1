#include "about.h"
#include "ui_about.h"
#include "version.h"
#include "filedefine.h"
//“关于”对话框的 UI 绑定类（对应 about.ui）
#include <QNetworkAccessManager>
#include <QNetworkReply>

Abouot::Abouot(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Abouot)
{
    ui->setupUi(this);
    this->setWindowTitle(tr("ABOUT"));
    /* 设置公司网址超链接 */
    ui->label_web_url->setText(QString::fromLocal8Bit("<a href = http://www.jhckj.com>www.jhckj.com</a>"));
    /* 信号槽：用户点击链接时，本类 openUrl 槽被执行 */
	connect(ui->label_web_url, SIGNAL(linkActivated(QString)), this, SLOT(openUrl(QString)));
    /* 让链接可点击，并允许跳转到外部浏览器 */
	ui->label_web_url->setTextInteractionFlags(Qt::LinksAccessibleByMouse);
	ui->label_web_url->setOpenExternalLinks(true);
    /* 异步下载公司 Logo 并显示 */
    setNetworkPic("http://www.jhckj.com/templates/jinhai/1.png");
}

Abouot::~Abouot()
{
    delete ui;
}
/* 槽函数：打开外部浏览器访问 url */
void Abouot::openUrl(QString url)
{
	QDesktopServices::openUrl(QUrl(url));
}
/* 下载网络图片并设为 label_pic 的 pixmap */
void Abouot::setNetworkPic(const QString &szUrl)
{
   QUrl url(szUrl);
   QNetworkAccessManager manager;
   QEventLoop loop;

   // qDebug() << "Reading picture form " << url;
   // 发出 GET 请求
   QNetworkReply *reply = manager.get(QNetworkRequest(url));
   // 当下载完成时，让事件循环退出
   QObject::connect(reply, SIGNAL(finished()), &loop, SLOT(quit()));
   // 阻塞，直到 finished() 触发
   loop.exec();

   QByteArray picData = reply->readAll();   // 读取图片字节流
   QPixmap pixmap;
   pixmap.loadFromData(picData);                // 字节流→QPixmap

   ui->label_pic->resize(pixmap.size());// 让 label 跟图片同尺寸
   ui->label_pic->setPixmap(pixmap); // 最终显示到 QLabel
}
/* 以下四个函数供外部调用，用来刷新界面文字 */
void Abouot::setLanguage()
{
    ui->retranslateUi(this);// 让 Qt 重新取翻译
}
void Abouot::setVersion()
{
}
void Abouot::setPublishDate()
{
}
void Abouot::getVersion()
{
    ui->VERSION_NO->setText(tr("Version:")+PRODUCT_VERSION+SOURCE_CODE_VERSION);
}
void Abouot::getPublishDate()
{
    ui->PUBLISH_DATE->setText(tr("Publish date:")+SOURCE_CODE_DATE);
}
