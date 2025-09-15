#ifndef ASVRHANDLER_H
#define ASVRHANDLER_H

#include <QThread>
#include <QDateTime>
#include <QTimer>

#include "arobotctrl.h"
#include "arobotctrlen.h"
#include "arobotctrlex.h"
#include "aspeakerthread.h"

#include "PlateIdentify.h"
#include "videowidget.h"
#include "identifyresults.h"

#include <JQHttpServer>

#include <QWebSocket>

#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkRequest>
#include <QtNetwork/QNetworkReply>
#include <QWebSocketServer>
#include <QWebSocket>

enum{
    PAGE_STANDY = 0,
    PAGE_GUIDERIGHT = 1,
    PAGE_LISCENT= 3,
    PAGE_GUIDELEFT = 5
};

enum{
    GIF_HelpKey = 1,
    GIF_InsertCard ,
    GIF_Pay,
    GIF_PushKey,
    GIF_TakeCard,
    GIF_TakeEtc,
    GIF_TakeTicket,
    GIF_YELLOW_WARN,
    GIF_PassCar
};

class ASvrHandler : public QThread
{
    Q_OBJECT
public:
    ASvrHandler(QObject *parent = nullptr);
    void run();

private:

    void initAtBegin();
    void deinitAtEnd();
    void initSerialPort();
    void handleRecvCardSerialData(const QByteArray &baRecvData);
    void handleUnitCmdEn(QByteArray baUnitCmd);
    void handleUnitCmdEx(QByteArray baUnitCmd);
    void readIniCfg();
    void createRobotHandler();

    void deinitSerialPort();

    bool setSysTime(QDateTime dtSynTime);

    bool sendSrvRespond(int nIDX);

    char getBcc(QByteArray baData);

    bool CorrectAnswer(int nRsctlNo);  //正应答

    void initSpeaker();
    void initTempPlate();//临牌

    void startHttpServer();

    void Power_On();

    void ShowPageText(int nPos, int nPageNo, QString sSoundData, QString sShowData);

    bool SendActionRequestToDigitalMan(int nAnim,QString sText);

    bool SendShowTextToDigitalMan(int nPos,QStringList lsTexts);

    bool ClearTextToDigitalMan();

    bool ReportPrintFault();

    bool setWaitingPrint(int nPos);

    void resetPrintWarning();
    //websocket
    void startWebSocketServer();

public slots:
    void sltSerialPortReadyRead();
    void sltSendSvrData(QByteArray baData);
    void sltSendTmpPlateSvrData(QByteArray baTmpPlateData);

    void sltTriggerTmpPlateReg(int nCtrl,int nPos);

    void sltHandGuiMsg(QString sGuiMsg);

    void sltRecvDigitalManMsg(QString msg);

    void onDigitalConnected();

    void sltRequestFinished(QNetworkReply* reply);

    void sltTmpPlateReadyRead();

    void onTmpPlateDisconnected();

    void onTmpPlateError(QAbstractSocket::SocketError);

    void tryToConnectTmpPlate();

    void onTmpPlateConnected();

    void sltCheckTmpHeart();

    void sltWaitingPrintTimeout();

    void sltSoundWarningPrint();

    void sltStopWaitingPrint();

    void sltHandHelpKey(int nPos);

    void onNewWebSocketConnection();

    void onWebSocketServerClosed();

    void onWebSocketMessageReceived(const QString& message);

    bool sendMessageToDigitalHuman(const QJsonObject& obj);
    void sendMessageToDigitalHuman(const QString& message);
signals:
    void sigShowPageText(int,int,QString);

    void sigShowPage1(int nLaneType);
    void sigShowPage2(QString sTitile,QString sBottom,int nGifNo);
    void sigShowPage3(QString sTitile,QStringList lsCarInfo,QString sBottom,int nGifNo);
    void sigShowPage4(QString sText, QString sBottom);



private:

    QSerialPort * m_pSerialPort;       //上位机串口

    QString m_sSerialPort;
    int m_nBaudRate;
    int m_nTmpPlatePort;
    int m_nWebsocketPort;

    //QString m_sTmpPlateSvrIp;
    //int m_nTmpPlateSvrPort;
    QNetworkAccessManager *m_pTmpPlateHttpClient;

    int m_nLaneType;

    aRobotCtrl* m_pRobotCtrl;

    QByteArray m_baRecvData;

    ASpeakerThread* m_pSpeaker;

    QByteArray m_baLaneDataPrefix;
    QByteArray m_baTmpPlateSvrData;

    JQHttpServer::TcpServerManage* m_pTcpServerManage;
    int m_nSvrPort;

    int m_nIsDigitalMan;
    QWebSocket* m_pDigitalManSocket;
    QTimer *m_pReconnectDigitalTimer;
    QString m_sDigitalManSvr;

    QString m_sLastGuiText;
    QDateTime m_tLastGuiTime;

    int m_nIsBIgScreen;


    QTcpSocket* m_pRegPlateSocket;
    QString m_sRegPlateIp;
    int m_nRegPlatePort;
    QTimer *m_pReconnectTimer;
    QTimer *m_pTmpHeartCkeckTimer;
    QDateTime m_tTmpRegHeartTime;

    QString m_nTmpPlateSvrUrl;

    bool m_bIsGetPlate;  //标识是否识别到车牌

    bool m_bIsCarArrive;

    bool m_bIsWork;

    QTimer *m_pWaitingPrintTimer;
    QTimer *m_pSoundWarningPrintTimer;

    bool m_bIsWaitingPrint;

    bool m_bIsPrintWarning;

    int m_nPrintPos;

    //websocket
    QWebSocket* m_pDigitalHumanSocket = nullptr;
    QWebSocket* m_pAIFaySocket = nullptr;
    QWebSocketServer* m_pWebSocketServer = nullptr;
    QList<QWebSocket*> m_clientList;

public:
    PlateIdentify* m_pTempPlate;
    VideoWidget *m_videoWidget;
    identifyResults *m_pResults;

};

#endif // ASVRHANDLER_H
