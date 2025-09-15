
#include "widget.h"
#include "ui_widget.h"
#include "amylog.h"
#include <QString>
#include <QKeyEvent>
#include <QtConcurrent>
#include <QDesktopWidget>
#include <QTabBar>
#include "identifyresults.h"
#include "videowidget.h"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
}

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
    ,m_pMsgHandler(nullptr)
{
    ui->setupUi(this);
    this->setWindowFlags(this->windowFlags() | Qt::WindowStaysOnTopHint);
    ui->horizontalTabWidget_top->tabBar()->hide();
    ui->horizontalTabWidget_top->setCurrentIndex(1);


    ui->edtShowInfo->setText("欢迎使用自助发卡系统");
    m_pShowTextWidget=new ShowTextWidget(this);

    CreateMsgHandler();

    QTimer::singleShot(500, this, [&](){
        this->showFullScreen();
        initAllMovie();

    });

}

Widget::~Widget()
{
    delete ui;
}

void Widget::keyPressEvent(QKeyEvent * event)
{
    logDebug(GBK("keyPressEvent"));
    if ((event->modifiers() & Qt::ControlModifier) && event->key() == Qt::Key_Q)
    {
        close();
    }
    else if (event->key() == Qt::Key_A)
    {
        sltShowPageText(1,1,"你好\n请按键取卡");
    }
    else if (event->key() == Qt::Key_B)
    {
        sltShowPageText(2,2,"你好\n请按键取卡");
    }
    else if (event->key() == Qt::Key_C)
    {
        sltShowPageText(1,3,"欢迎使用自助发卡系统");
    }
    else if (event->key() == Qt::Key_D)
    {
        sltShowPage1(1);
    }
    else if (event->key() == Qt::Key_E)
    {
        sltShowPage2(GBK("车辆到达"),GBK("请插入通行卡"),GIF_InsertCard);
    }
    else if (event->key() == Qt::Key_F)
    {
        QStringList carInfo;
        carInfo.append(QString("车牌：粤A123456"));
        carInfo.append(QString("车型：客一"));
        carInfo.append(QString("入口：笔村收费站"));
        carInfo.append(QString("金额：87.86元"));
        sltShowPage3(GBK("交易成功"),carInfo,GBK("天线交易成功，请通行，祝您一路平安"),GIF_PassCar);
    }
    else if (event->key() == Qt::Key_G)
    {
        sltShowPage4(GBK("未识别到车牌"),GBK("如需帮助，请按求助键"));
    }
}

void Widget::resizeEvent(QResizeEvent *event)
{
    logDebug(GBK("resizeEvent"));
    QRect screenGeometry = QApplication::desktop()->screenGeometry();
    m_nScreenWidth = screenGeometry.width();
    m_nScreenHeight = screenGeometry.height();
    logDebug(GBK("screenGeometry screenWidth:%1 , screenHeight:%2").arg(m_nScreenWidth).arg(m_nScreenHeight));
    ui->horizontalTabWidget_top->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight);
    ui->horizontalTabWidget_top->move(0, 0);
    ui->TabWidget_Page1->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight);
    ui->verticalFrame->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight);
    ui->edtShowInfo->setGeometry(0, m_nScreenHeight/3, m_nScreenWidth, 200);

    ui->TabWidget_Page2->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight);
    ui->VFrame_2->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight);
    ui->VFrame_2->setContentsMargins(0,m_nScreenHeight*0.05,1,m_nScreenHeight*0.081);
    ui->HFrame_Top2->setMaximumWidth(m_nScreenWidth*0.96);
    ui->HFrame_Top2->setMaximumHeight(m_nScreenHeight*0.165);
    ui->HFrame_Top2->setContentsMargins(m_nScreenWidth*0.15,m_nScreenHeight*0.01,10,m_nScreenHeight*0.01);

    ui->HFrame_Mid2->setMaximumWidth(m_nScreenWidth*0.98);
    ui->HFrame_Mid2->setMaximumHeight(m_nScreenHeight*0.58);
    ui->HFrame_Mid2->setContentsMargins(m_nScreenWidth*0.335,0,m_nScreenWidth*0.30,0);
    ui->HFrame_Bottom2->setMaximumWidth(m_nScreenWidth*0.96);
    ui->HFrame_Bottom2->setMaximumHeight(m_nScreenHeight*0.15);
    ui->HFrame_Bottom2->setContentsMargins(m_nScreenWidth*0.05,m_nScreenHeight*0.01,m_nScreenWidth*0.008,m_nScreenHeight*0.01);

    ui->TabWidget_Page3->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight);
    ui->VFrame_3->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight);
    ui->VFrame_3->setContentsMargins(0,m_nScreenHeight*0.05,1,m_nScreenHeight*0.081);
    ui->HFrame_Top3->setMaximumWidth(m_nScreenWidth*0.96);
    ui->HFrame_Top3->setMaximumHeight(m_nScreenHeight*0.165);
    ui->HFrame_Top3->setContentsMargins(m_nScreenWidth*0.15,m_nScreenHeight*0.01,10,m_nScreenHeight*0.01);

    ui->HFrame_Mid3->setMaximumWidth(m_nScreenWidth*0.98);
    ui->HFrame_Mid3->setMaximumHeight(m_nScreenHeight*0.58);
    ui->HFrame_Mid3->setContentsMargins(0,0,0,1);
    ui->VFrame_MLeft3->setMaximumWidth(m_nScreenWidth*0.64);
    ui->VFrame_MLeft3->setContentsMargins(m_nScreenWidth*0.15,m_nScreenHeight*0.05,10,m_nScreenHeight*0.05);
    ui->VFrame_MRight3->setMaximumWidth(m_nScreenWidth*0.34);

    ui->HFrame_Bottom3->setMaximumWidth(m_nScreenWidth*0.96);
    ui->HFrame_Bottom3->setMaximumHeight(m_nScreenHeight*0.15);
    ui->HFrame_Bottom3->setContentsMargins(m_nScreenWidth*0.15,m_nScreenHeight*0.01,10,m_nScreenHeight*0.01);



    ui->TabWidget_Page4->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight);
    ui->VFrame4->setGeometry(m_nScreenWidth*0.1,0,m_nScreenWidth*0.8,m_nScreenHeight*0.8);
    ui->VFrame4_2->setGeometry(m_nScreenWidth*0.25, m_nScreenHeight*0.89, m_nScreenWidth*0.512, m_nScreenHeight*0.06);

    // 重新调整字体大小
    QFont font;
    font.setFamily(QStringLiteral("Ubuntu Bold"));
    font.setBold(true);
    // 第一页
    font.setPixelSize(m_nScreenHeight*0.13);
    ui->label->setFont(font);
    ui->label_2->setFont(font);
    // 第二页
    font.setPointSize(m_nScreenHeight*0.07);
    ui->lb_title_2->setFont(font);
    ui->lb_bottom_2->setFont(font);
    // 第三页
    font.setPointSize(m_nScreenHeight*0.07);
    ui->lb_title_3->setFont(font);
    ui->lb_bottom_3->setFont(font);
    // 第四页
    font.setPointSize(m_nScreenHeight*0.10);
    ui->lb_text_4->setFont(font);
    font.setPointSize(m_nScreenHeight*0.03);
    ui->lb_bottom_4->setFont(font);

    this->showFullScreen(); //全屏

    QWidget::resizeEvent(event);

    QWidget::resizeEvent(event);
}

void Widget::CreateMsgHandler()
{
    logDebug(GBK("CreateMsgHandler"));
    m_pMsgHandler = new ASvrHandler();
    m_pMsgHandler->setObjectName(QString::fromLocal8Bit("MsgHandlerThread"));
    connect(m_pMsgHandler,SIGNAL(sigShowPageText(int,int,QString)),this,SLOT(sltShowPageText(int,int,QString)));

    connect(m_pMsgHandler,SIGNAL(sigShowPage1(int)),this,SLOT(sltShowPage1(int)));
    connect(m_pMsgHandler,SIGNAL(sigShowPage2(QString,QString,int)),this,SLOT(sltShowPageText(QString,QString,int)));
    connect(m_pMsgHandler,SIGNAL(sigShowPage3(QString,QStringList,QString,int)),this,SLOT(sltShowPage3(QString,QStringList,QString,int)));
    connect(m_pMsgHandler,SIGNAL(sigShowPage4(QString,QString)),this,SLOT(sltShowPage4(QString,QString)));

    m_pMsgHandler->moveToThread(m_pMsgHandler);
    m_pMsgHandler->start();
}

void Widget::sltShowPageText(int nPos, int nPageNo, QString sData)
{
    logInfo(QString::fromLocal8Bit("Widget::sltHandlePageMsg nPageNo:%1,sData:%2").arg(nPageNo).arg(sData));

    if(nPageNo == 3){//打招呼
        ui->horizontalTabWidget_top->setCurrentIndex(3);
    }else if(nPageNo == 2){//指引
        ui->horizontalTabWidget_top->setCurrentIndex(2);
    }else{//待机
        ui->horizontalTabWidget_top->setCurrentIndex(1);
    }
    sData.replace(';','\n');
    m_pShowTextWidget->ShowText(nPos,sData);
}

void Widget::initAllMovie()
{

    logDebug(GBK("Widget::initAllMovie"));
    m_pPayMovie=new QMovie(":image/Pay.gif");
    //ui->lbPayGif->setMovie(m_pPayMovie);
    m_pPayMovie->stop();

    m_pPushKeyMovie=new QMovie(":image/PushKey.gif");
    m_pPushKeyMovie->setSpeed(150);
    m_pPushKeyMovie->stop();

    m_pTakeCardMovie=new QMovie(":image/TakeCard.gif");
    m_pTakeCardMovie->setSpeed(200);
    m_pTakeCardMovie->stop();

    m_pHelpKeyMovie=new QMovie(":image/HelpKey.gif");
    m_pHelpKeyMovie->setSpeed(150);
    m_pHelpKeyMovie->stop();

    m_pTakeTicketMovie=new QMovie(":image/TakeTicket.gif");
    m_pTakeTicketMovie->setSpeed(150);
    m_pTakeTicketMovie->stop();

    m_pTakeEtcMovie=new QMovie(":image/TakeEtc.gif");
    m_pTakeEtcMovie->setSpeed(100);
    m_pTakeEtcMovie->stop();

    m_pInsertCardMovie=new QMovie(":image/InsertCard.gif");
    m_pInsertCardMovie->setSpeed(150);
    m_pInsertCardMovie->stop();

    //ui->lbInfoGif->setMovie(m_pTakeCardMovie);

    m_pPaseCarPixmap = new QPixmap(":image/PassCar.png");
}

void Widget::sltShowPage1(int nLaneType)
{
    m_pShowTextWidget->setVisible(false);
    ui->horizontalTabWidget_top->setCurrentIndex(4);    // 切换到第一个标签页

    if(nLaneType == 1){
        ui->label_2->setText("自 助 发 卡 系 统");
    }
    else
        ui->label_2->setText("自 助 缴 费 系 统");
}

void Widget::sltShowPage2(QString sTitile,QString sBottom,int nGifNo)
{
    stopAllMovie();
    ui->lb_showGif2->setPixmap(QPixmap(":image/TouMing.png"));
    ui->horizontalTabWidget_top->setCurrentIndex(5);    // 切换到第二个标签页
    ui->lb_title_2->setText(sTitile);   // 设置标题
    ui->lb_bottom_2->setText(sBottom);  // 设置底部内容

    // 启动gif，并设置标签法的gif
    if(nGifNo==GIF_HelpKey)
    {
        m_pHelpKeyMovie->start();
        ui->lb_showGif2->setMovie(m_pHelpKeyMovie);
    }
    else if(nGifNo==GIF_InsertCard)
    {
        m_pInsertCardMovie->start();
        ui->lb_showGif2->setMovie(m_pInsertCardMovie);
    }
    else if(nGifNo==GIF_Pay)
    {
        m_pPayMovie->start();
        ui->lb_showGif2->setMovie(m_pPayMovie);
    }
    else if(nGifNo==GIF_PushKey)
    {
        m_pPushKeyMovie->start();
        ui->lb_showGif2->setMovie(m_pPushKeyMovie);
    }
    else if(nGifNo==GIF_TakeCard)
    {
        m_pTakeCardMovie->start();
        ui->lb_showGif2->setMovie(m_pTakeCardMovie);
    }
    else if(nGifNo==GIF_TakeEtc)
    {
        m_pTakeEtcMovie->start();
        ui->lb_showGif2->setMovie(m_pTakeEtcMovie);
    }
    else if(nGifNo==GIF_TakeTicket)
    {
        m_pTakeTicketMovie->start();
        ui->lb_showGif2->setMovie(m_pTakeTicketMovie);
    }
    else if(nGifNo == GIF_PassCar){
        ui->lb_showGif2->setPixmap(*m_pPaseCarPixmap);
    }
}

void Widget::sltShowPage3(QString sTitile,QStringList lsCarInfo,QString sBottom,int nGifNo)
{
    stopAllMovie();
    ui->lb_showGif3->setPixmap(QPixmap(":image/BanTouMing.png"));
    ui->horizontalTabWidget_top->setCurrentIndex(6);
    ui->lb_title_3->setText(sTitile);
    ui->lb_bottom_3->setText(sBottom);

    QFont font;             // 使用默认字体，用于设置多行文字
    font.setFamily(QStringLiteral("Ubuntu Bold"));
    font.setBold(true);     // 设置为粗体
    if(lsCarInfo.size() < 5 ){
        font.setPointSize(m_nScreenHeight*0.065); // 设置字体大小
    }
    else if(lsCarInfo.size() == 5){
//        font.setPointSize(m_nScreenHeight*0.055); // 设置字体大小 换线特殊
        font.setPointSize(m_nScreenHeight*0.050);
    }
    else {
//        font.setPointSize(m_nScreenHeight*0.050); // 设置字体大小 换线特殊
        font.setPointSize(m_nScreenHeight*0.040);
    }

    ui->lb_showGif3->setScaledContents(false);
    QLayoutItem* item;
    // takeAt 从布局移除指定索引
    while ((item = ui->VFrame_MLeft3->layout()->takeAt(0)))
    {
        delete item->widget();
        delete item;
    }

    for (const QString& text : lsCarInfo)
    {
        QLabel *label = new QLabel( this);
        label->setStyleSheet("color:#FFFFFF;");
        label->setFont(font);
        label->setAttribute(Qt::WA_TranslucentBackground);
        label->setText(text);
        label->adjustSize();
        ui->VFrame_MLeft3->layout()->addWidget(label);
    }

    if(nGifNo==GIF_HelpKey)
    {
        m_pHelpKeyMovie->start();
        ui->lb_showGif3->setMovie(m_pHelpKeyMovie);
    }
    else if(nGifNo==GIF_InsertCard)
    {
        m_pInsertCardMovie->start();
        ui->lb_showGif3->setMovie(m_pInsertCardMovie);
    }
    else if(nGifNo==GIF_Pay)
    {
        m_pPayMovie->start();
        ui->lb_showGif3->setMovie(m_pPayMovie);
        ui->lb_showGif3->setScaledContents(true);
    }
    else if(nGifNo==GIF_PushKey)
    {
        m_pPushKeyMovie->start();
        ui->lb_showGif3->setMovie(m_pPushKeyMovie);
        ui->lb_showGif3->setScaledContents(true);
    }
    else if(nGifNo==GIF_TakeCard)
    {
        m_pTakeCardMovie->start();
        ui->lb_showGif3->setMovie(m_pTakeCardMovie);
    }
    else if(nGifNo==GIF_TakeEtc)
    {
        m_pTakeEtcMovie->start();
        ui->lb_showGif3->setMovie(m_pTakeEtcMovie);
    }
    else if(nGifNo==GIF_TakeTicket)
    {
        m_pTakeTicketMovie->start();
        ui->lb_showGif3->setMovie(m_pTakeTicketMovie);
    }
    else if(nGifNo == GIF_PassCar){
        ui->lb_showGif3->setPixmap(*m_pPaseCarPixmap);
    }
    //m_pTakeCardMovie->se
}

void Widget::sltShowPage4(QString sText, QString sBottom)
{
    ui->horizontalTabWidget_top->setCurrentIndex(7);
//    QFont font;             // 使用默认字体
//    font.setPointSize(80);  // 设置字体大小
//    font.setBold(true);     // 设置为粗体
    ui->lb_text_4->setWordWrap(true); // 启动文字换行
    ui->lb_text_4->setStyleSheet("color:rgb(255,255,255);");
//    ui->lb_text_4->setFont(font);
    ui->lb_text_4->setText(sText);
    ui->lb_bottom_4->setText(sBottom);

}


void Widget::stopAllMovie()
{
    m_pPayMovie->stop();
    m_pPushKeyMovie->stop();
    m_pTakeCardMovie->stop();
    m_pHelpKeyMovie->stop();
    m_pTakeTicketMovie->stop();
    m_pTakeEtcMovie->stop();
    m_pInsertCardMovie->stop();
}
