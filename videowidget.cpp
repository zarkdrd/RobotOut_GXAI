#include "videowidget.h"
#include <QPainter>
#include <QDebug>
#include <QApplication>
#include <QDesktopWidget>
#include "amylog.h"

VideoWidget::VideoWidget(QWidget *parent) : QWidget(parent) {
    this->setWindowFlags(this->windowFlags() | Qt::WindowStaysOnTopHint);
}

void VideoWidget::dateImage(QPixmap pixmap) {
    //logInfo(GBK("VideoWidget::dateImage"));
    currentPixmap = pixmap;
    update();
}

void VideoWidget::VideoShow(int nPos)
{
    logInfo(GBK("VideoWidget::VideoShow"));
    QRect screenGeometry = QApplication::desktop()->screenGeometry();
    int nScreenWidth = screenGeometry.width();
    int nScreenHeight = screenGeometry.height();
    if(nPos==1)
    {
        setGeometry((nScreenWidth - 960)/2, 40, 960, 720);
    }
    else
    {
        setGeometry((nScreenWidth - 960)/2, nScreenHeight*3/4, 960, 720);
    }
    this->setWindowFlags(this->windowFlags() | Qt::WindowStaysOnTopHint);
    this->show();

}

void VideoWidget::VideoHide()
{
    logInfo(GBK("VideoWidget::VideoHide"));
    this->hide();
}


void VideoWidget::paintEvent(QPaintEvent *event) {
    QPainter painter(this);
    if (!currentPixmap.isNull()) {
        // 计算视频内容的绘制区域：这是一个矩形区域，它的位置和大小都考虑了边框的宽度
        QRect videoRect(16, 63, width()-33, height()-79);
        painter.drawPixmap(videoRect, currentPixmap);
    }

    // 设置透明度
   // painter.setOpacity(0.5);  // 设置为半透明
    // 先绘制更宽的红色边框

    QColor red(255, 0, 0);
    QPen redPen(red);
    redPen.setWidth(33);
    painter.setPen(redPen);
    painter.drawLine(0, 0, width(), 0);  // 上边框
    painter.drawLine(0, 0, 0, height());  // 左边框
    painter.drawLine(width(), 0, width(), height());  // 右边框
    painter.drawLine(0, height(), width(), height());  // 下边框

    // 再次绘制上边框，使其宽度为105
    redPen.setWidth(125);
    painter.setPen(redPen);
    painter.drawLine(0, 0, width(), 0);  // 上边框



    // 绘制蓝色边框
    QColor deepBlue(26, 89, 191);
    QPen bluePen(deepBlue);
    bluePen.setWidth(50);
    painter.setPen(bluePen);
    painter.drawLine(0, 0, width(), 0);  // 上边框
    painter.drawLine(0, 0, 0, height()-0);  // 左边框
    painter.drawLine(width(), 0, width(), height());  // 右边框
    painter.drawLine(0, height(), width(), height());  // 下边框

    // 再次绘制上边框，使其宽度为100
    bluePen.setWidth(150);
    painter.setPen(bluePen);
    painter.drawLine(0, 0, width(), 0);  // 上边框

    // 最后在绘制白色边框
    QColor white(255, 255, 255);
    QPen whitePen(white);
    whitePen.setWidth(3);
    painter.setPen(whitePen);
    painter.drawRect(0, 0, width(), height());


    // 创建一个字体对象用于绘制文字
    QFont font;
    font.setPointSize(35);  // 设置字体大小

    // 设置字体并绘制文字
    painter.setFont(font);

    whitePen.setWidth(5);
    painter.setPen(whitePen);
   // painter.setPen(Qt::white);
    painter.drawText(QRect(0, 10, width(), 50), Qt::AlignCenter, "临时车牌识别");

    // 创建一个红色的虚线笔
    QPen pen;
    pen.setColor(Qt::red);
    pen.setStyle(Qt::DashLine);


    // 设置画笔颜色为红色
    painter.setPen(Qt::red);
    painter.drawText(QRect(0, (height()/4)*3, width(), 100), Qt::AlignCenter, "请将车牌号对准红色虚线方框内");  // 这里的数字是文字的位置和大小，可以根据需要调整

    pen.setWidth(5);  // 设置画笔的粗细为5个像素

    // 设置画笔并绘制矩形
    painter.setPen(pen);
    painter.drawRect(QRect(width()/4, height()/3, width()/2, height()/3));  // 这里的数字是矩形的位置和大小，可以根据需要调整
    //this->setWindowFlags(this->windowFlags() | Qt::WindowStaysOnTopHint);
}

