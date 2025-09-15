#include "showtextwidget.h"
#include <QPainter>
#include <QDebug>
#include <QApplication>
#include <QDesktopWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QFont>
#include <QScrollBar>
#include <QEventLoop>
#include "amylog.h"

ShowTextWidget::ShowTextWidget(QWidget *parent) : QWidget(parent) {
    this->setWindowFlags(this->windowFlags() | Qt::WindowStaysOnTopHint);
    this->setWindowFlags(Qt::FramelessWindowHint); // 无边框
    m_pTextEdit = new QLabel();
    //m_pTextEdit->setStyleSheet("QPlainTextEdit{border: 0px;background-color:rgba(0,0,0,0);}");
    qDebug() << "ShowTextWidget::paintEvent";
    QFont font; // 获取当前字体
    font.setPointSize(56);    // 设置字体大小为64点
    font.setBold(true);
    m_pTextEdit->setFont(font);
    QVBoxLayout layout;
    layout.addWidget(m_pTextEdit);
    this->setLayout(&layout);

    m_pTextEdit->setContentsMargins(5, 10, 5, 10);
    m_pTextEdit->setStyleSheet("QLabel {"
                            "  background-color: rgba(24, 24, 24, 120);" // 设置背景颜色
                            "  border-radius: 36px;"   // 设置圆角的大小
                            "  color:#00FF00;"
                            "}");

    m_pTextEdit->setMinimumWidth(800);
    m_pTextEdit->setAlignment(Qt::AlignCenter);

    m_pTextEdit->setWordWrap(true); // 设置自动换行

}

void ShowTextWidget::ShowText(int nPos,QString sShowText)
{
    QRect screenGeometry = QApplication::desktop()->screenGeometry();
    int nScreenWidth = screenGeometry.width();
    int nScreenHeight = screenGeometry.height();
    int nMaxWidth = nScreenWidth -200;
    //this->setGeometry(QRect(0, 0, nMaxWidth, 500));
    m_pTextEdit->setGeometry(QRect(0, 0, nMaxWidth, 500));
    //m_pTextEdit->setWordWrap(false); // 设置自动换行
    m_pTextEdit->setText(sShowText);
    //m_pTextEdit->setWordWrap(true); // 设置自动换行

    m_pTextEdit->adjustSize();
    QSize size = m_pTextEdit->size();
    if(nPos==1)
    {
        this->setGeometry(QRect((nScreenWidth-size.width()-200)/2, 10, size.width()+200, size.height()));
        m_pTextEdit->setGeometry(QRect(0, 0, size.width()+200, size.height()));
    }
    else
    {
        this->setGeometry(QRect((nScreenWidth-size.width()-200)/2, nScreenHeight/3*2, size.width()+200, size.height()));
        m_pTextEdit->setGeometry(QRect(0,0, size.width()+200, size.height()));
    }

    this->show();
}

void ShowTextWidget::paintEvent(QPaintEvent *event) {
    QPainter painter(this);

}

