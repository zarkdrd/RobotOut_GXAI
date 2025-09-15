#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QFrame>

#include <QMovie>
#include "asvrhandler.h"
#include "showtextwidget.h"

#include <opencv2/opencv.hpp>

QT_BEGIN_NAMESPACE
namespace Ui { class Widget; }
QT_END_NAMESPACE

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();

    virtual void keyPressEvent(QKeyEvent * event);

    virtual void resizeEvent(QResizeEvent *event);

    void showInfo(QString sInfo);

    void playVideoCV();

    void showPageText(QFrame* pFrame,int nPos, QString sData);

    void initAllMovie();
    void stopAllMovie();

public:
    void CreateMsgHandler();


public slots:
    void sltShowPageText(int nPos,int nPageNo, QString sData);
    void sltShowPage1(int nLaneType);
    void sltShowPage2(QString sTitile,QString sBottom,int nGifNo);
    void sltShowPage3(QString sTitile,QStringList lsCarInfo,QString sBottom,int nGifNo);
    void sltShowPage4(QString sText, QString sBottom);

private:
    Ui::Widget *ui;

    ASvrHandler* m_pMsgHandler;

    ShowTextWidget* m_pShowTextWidget;

    QMovie* m_pPayMovie;
    QMovie* m_pPushKeyMovie;
    QMovie* m_pTakeCardMovie;
    QMovie* m_pHelpKeyMovie;
    QMovie* m_pTakeTicketMovie;
    QMovie* m_pTakeEtcMovie;
    QMovie* m_pInsertCardMovie;
    QPixmap* m_pPaseCarPixmap;

    int m_nScreenWidth;
    int m_nScreenHeight;

};
#endif // WIDGET_H
