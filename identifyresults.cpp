#include "identifyresults.h"



#include <QPainter>

identifyResults::identifyResults(QWidget *parent) : QWidget(parent)
{

}

void identifyResults::receive_palte(QString palte){
    //currentPixmap = pixmap;
    my_palte = palte;
    update();
}


void identifyResults::paintEvent(QPaintEvent *event) {
    QPainter painter(this);

    QColor deepBlue(26, 89, 191);

    painter.setBrush(QBrush(deepBlue));
    painter.drawRect(this->rect());

    // 绘制白色边框
    QColor white(255, 255, 255);
    QPen whitePen(white);
    whitePen.setWidth(3);
    painter.setPen(whitePen);
    painter.drawRect(0, 0, width(), height());

//    // 画圆圈
//    QPen pen(Qt::white, 2);
//    painter.setPen(pen);
//    int circleX = width()*11/28;
//    int circleY = height()*15/36;
//    int circleWidth = width()*6/28;
//    int circleHeight = height()*6/26;
//    painter.drawEllipse(circleX, circleY, circleWidth, circleHeight);

//    // 画对号
//        painter.setPen(Qt::yellow);  // 设置画笔颜色为黄色
//        pen.setWidth(4);
//    // 对号的起点和结束点需要根据你的需求进行调整
//    int checkMarkStartX = circleX + circleWidth * 1/4;
//    int checkMarkStartY = circleY + circleHeight * 1/2;
//    int checkMarkMidX = circleX + circleWidth * 1/2;
//    int checkMarkMidY = circleY + circleHeight * 3/4;
//    int checkMarkEndX = circleX + circleWidth * 3/4;
//    int checkMarkEndY = circleY + circleHeight * 1/4;

//    painter.drawLine(checkMarkStartX, checkMarkStartY, checkMarkMidX, checkMarkMidY);
//    painter.drawLine(checkMarkMidX, checkMarkMidY, checkMarkEndX, checkMarkEndY);


    //画圆圈和对号
//    painter.setRenderHint(QPainter::Antialiasing);

//    // Draw circle
    QPen pen(Qt::white, 2);
    painter.setPen(pen);
//    painter.drawEllipse(width()*11/28, height()*15/36, width()*6/28, height()*6/26);
//    // Draw check mark
//    painter.setPen(Qt::yellow);  // 设置画笔颜色为黄色
//    pen.setWidth(4);
//    painter.setPen(pen);
//    painter.drawLine(width()/3+10, 90, width()/3+40, 110);
//    painter.drawLine(width()/3+40, 110, width()/3+60, 70);

    // 创建一个字体对象用于绘制文字
    QFont font;
    font.setPointSize(70);  // 设置字体大小

    // 绘制文字
    painter.setPen(Qt::white);  // 设置画笔颜色为白色
    font.setPointSize(50);  // 设置字体大小
    painter.setFont(font);  // 应用字体
    pen.setWidth(5);
    painter.drawText(QRect(0, width()*1/5, width(), height()/5), Qt::AlignCenter, "识别成功");

    font.setPointSize(30);  // 设置字体大小
    painter.setFont(font);  // 应用字体
    painter.drawText(QRect(0, width()*2/5, width(), height()/5), Qt::AlignCenter, "您的车牌号是");

    font.setPointSize(50);  // 设置字体大小
    painter.setFont(font);  // 应用字体
    painter.setPen(Qt::yellow);  // 设置画笔颜色为黄色
    //QString myText = "Hello, World!";
    QString formattedText = QString("【%1】").arg(my_palte);

    painter.drawText(QRect(0, width()*3/5, width(), height()/5), Qt::AlignCenter,formattedText);


    painter.setPen(Qt::white);  // 设置画笔颜色为白色
    font.setPointSize(30);  // 设置字体大小
    painter.setFont(font);  // 应用字体
    painter.drawText(QRect(0, width()*4/5, width(), height()/5), Qt::AlignCenter, "请稍后...");

}

