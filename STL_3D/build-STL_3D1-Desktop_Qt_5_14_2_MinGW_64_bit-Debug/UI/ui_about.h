/********************************************************************************
** Form generated from reading UI file 'about.ui'
**
** Created by: Qt User Interface Compiler version 5.14.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_ABOUT_H
#define UI_ABOUT_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_Abouot
{
public:
    QVBoxLayout *verticalLayout_2;
    QVBoxLayout *verticalLayout;
    QLabel *label_pic;
    QLabel *VERSION_NO;
    QLabel *PUBLISH_DATE;
    QLabel *label_web_url;
    QSpacerItem *horizontalSpacer;

    void setupUi(QWidget *Abouot)
    {
        if (Abouot->objectName().isEmpty())
            Abouot->setObjectName(QString::fromUtf8("Abouot"));
        Abouot->resize(128, 184);
        QSizePolicy sizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(Abouot->sizePolicy().hasHeightForWidth());
        Abouot->setSizePolicy(sizePolicy);
        verticalLayout_2 = new QVBoxLayout(Abouot);
        verticalLayout_2->setObjectName(QString::fromUtf8("verticalLayout_2"));
        verticalLayout = new QVBoxLayout();
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        label_pic = new QLabel(Abouot);
        label_pic->setObjectName(QString::fromUtf8("label_pic"));
        sizePolicy.setHeightForWidth(label_pic->sizePolicy().hasHeightForWidth());
        label_pic->setSizePolicy(sizePolicy);

        verticalLayout->addWidget(label_pic);

        VERSION_NO = new QLabel(Abouot);
        VERSION_NO->setObjectName(QString::fromUtf8("VERSION_NO"));
        QSizePolicy sizePolicy1(QSizePolicy::Expanding, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(VERSION_NO->sizePolicy().hasHeightForWidth());
        VERSION_NO->setSizePolicy(sizePolicy1);

        verticalLayout->addWidget(VERSION_NO);

        PUBLISH_DATE = new QLabel(Abouot);
        PUBLISH_DATE->setObjectName(QString::fromUtf8("PUBLISH_DATE"));

        verticalLayout->addWidget(PUBLISH_DATE);

        label_web_url = new QLabel(Abouot);
        label_web_url->setObjectName(QString::fromUtf8("label_web_url"));

        verticalLayout->addWidget(label_web_url);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        verticalLayout->addItem(horizontalSpacer);


        verticalLayout_2->addLayout(verticalLayout);


        retranslateUi(Abouot);

        QMetaObject::connectSlotsByName(Abouot);
    } // setupUi

    void retranslateUi(QWidget *Abouot)
    {
        Abouot->setWindowTitle(QCoreApplication::translate("Abouot", "Form", nullptr));
        label_pic->setText(QString());
        VERSION_NO->setText(QCoreApplication::translate("Abouot", "\347\211\210\346\234\254\345\217\267:V-HH-1.00", nullptr));
        PUBLISH_DATE->setText(QCoreApplication::translate("Abouot", "\345\217\221\345\270\203\346\227\245\346\234\237:2017-2-28", nullptr));
        label_web_url->setText(QCoreApplication::translate("Abouot", "www.jhckj.com", nullptr));
    } // retranslateUi

};

namespace Ui {
    class Abouot: public Ui_Abouot {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_ABOUT_H
