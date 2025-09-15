#include "asvrhandler.h"
#include "amylog.h"
#include "ainisetting.h"
#include <QProcess>
#include <QCoreApplication>

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QJsonArray>
#include <QUrl>
#include <QNetworkRequest>
#include <QTextCodec>
#ifdef Q_OS_WIN

#elif defined Q_OS_LINUX
#include <sys/time.h>
#include <time.h>
#include <ctime>
#include <unistd.h>
#endif
#define CRC_POLYNOM 0x8408
void transferredData(QByteArray &baData);

bool detransferredData(QByteArray &baData);

ASvrHandler *g_pSvrHandler = nullptr;

const static QMap<QString, QString> g_qmVehTypeText = {
    {"1", GBK("客一")},
    {"2", GBK("客二")},
    {"3", GBK("客三")},
    {"4", GBK("客四")},
    {"11", GBK("货一")},
    {"12", GBK("货二")},
    {"13", GBK("货三")},
    {"14", GBK("货四")},
    {"15", GBK("货五")},
    {"16", GBK("货六")},
    {"21", GBK("专一")},
    {"22", GBK("专二")},
    {"23", GBK("专三")},
    {"24", GBK("专四")},
    {"25", GBK("专五")},
    {"26", GBK("专六")}};

QString GBK2UTF8(QByteArray inStr)
{
    QTextCodec *gbk = QTextCodec::codecForName("GBK");
    QTextCodec *utf8 = QTextCodec::codecForName("UTF-8");

    char *p = inStr.data();
    QString str = gbk->toUnicode(p);

    QByteArray utf8_bytes = utf8->fromUnicode(str);
    p = utf8_bytes.data();
    str = p;

    return str;
}

void onHttpAccepted(const QPointer<JQHttpServer::Session> &session)
{
    // 回调发生在专用的处理线程内，不是主线程，也不是socket的生存线程，请注意线程安全
    // 若阻塞了此回调，那么新的连接将被阻塞（默认情况下有2个线程可以阻塞2次，第3个连接将被阻塞）
    // 注1：因为一个session对应一个单一的HTTP请求，所以session只能reply一次
    // 注2：在reply后，session的生命周期不可控，所以reply后不要再调用session的接口了

    QString sRequestUrl = session->requestUrl();
    if (sRequestUrl == "/laneservice-msg")
    {
        QString sRequestBody = session->requestBody();
        // logDebug()<<"sRequestBody==="<<sRequestBody;
        logInfo(QString("------>sRequestBody:%1").arg(sRequestBody));
        QMetaObject::invokeMethod(g_pSvrHandler, "sltHandGuiMsg", Qt::QueuedConnection, Q_ARG(QString, sRequestBody));

        QJsonObject joRsp;
        joRsp.insert("errorCode", "0");
        joRsp.insert("errorMsg", "success");
        session->replyJsonObject(joRsp, 200);
    }
}

ASvrHandler::ASvrHandler(QObject *parent) : QThread(parent)
{
    logDebug(GBK("ASvrHandler::ASvrHandler"));
    m_pSerialPort = nullptr;
    g_pSvrHandler = this;
    m_tTmpRegHeartTime = QDateTime::currentDateTime();
    m_pDigitalHumanSocket = nullptr;
    m_pAIFaySocket = nullptr;
    m_pWebSocketServer = nullptr;
    m_bIsGetPlate = false;
    m_bIsCarArrive = false;
    m_bIsWork = false;
    m_bIsWaitingPrint = false;
    m_bIsPrintWarning = false;
}

void ASvrHandler::run()
{

    logDebug(GBK("ASvrHandler::run"));
    initAtBegin();
    logInfo(QString("thread %1 is started.").arg(objectName()));
    exec();
    deinitAtEnd();
    logInfo(QString("thread %1 is finished.").arg(objectName()));
}

void ASvrHandler::initAtBegin()
{
    logDebug(GBK("ASvrHandler::initAtBegin"));
    readIniCfg();
    initSerialPort();
    createRobotHandler();
    Power_On(); // 重启软件先上报一个上电信息
    initSpeaker();
    initTempPlate();
    startHttpServer();
    if (m_nIsDigitalMan > 0)
    {
        startWebSocketServer();
    }
}

void ASvrHandler::readIniCfg()
{
    logDebug(GBK("ASvrHandler::readIniCfg"));
    AIniSetting aSetting("./RobotCfg.ini");
    m_sSerialPort = aSetting.getCfgValue("Base", "COM", "/dev/ttyS0");
    m_nBaudRate = aSetting.getCfgValue("Base", "BaudRate", "9600").toInt();
    m_nLaneType = aSetting.getCfgValue("Base", "LaneType", "1").toInt();
    logInfo(QString("LaneType: %1.").arg(m_nLaneType));

    m_nRegPlatePort = aSetting.getCfgValue("TmpPlate", "RegPlatePort", "10001").toInt();
    m_sRegPlateIp = aSetting.getCfgValue("TmpPlate", "RegPlateIp", "127.0.0.1");
    m_nTmpPlateSvrUrl = aSetting.getCfgValue("TmpPlate", "TmpPlateSvrUrl", "127.0.0.1:7000/license-plate");
    m_nTmpPlateSvrUrl.prepend("http://");
    logInfo(QString("m_nTmpPlateSvrUrl:%1.").arg(m_nTmpPlateSvrUrl));

    m_nSvrPort = aSetting.getCfgValue("Gui", "GuiSvrPort", "7001").toInt();
    m_nWebsocketPort = aSetting.getCfgValue("WebSocket", "ServerPort", "9002").toInt();
    m_nIsDigitalMan = aSetting.getCfgValue("Base", "IsDigitalMan", "1").toInt();
    logInfo(QString("IsDigitalMan:%1.").arg(m_nIsDigitalMan));

    int nLogStayDays = aSetting.getCfgValue("Log", "StayDays", "15").toInt();
    AMylog::getInstance().SetStayDay(nLogStayDays);

    m_nIsBIgScreen = aSetting.getCfgValue("Base", "IsBIgScreen", "0").toInt();
}

void ASvrHandler::initSerialPort()
{

    if (NULL != m_pSerialPort)
        deinitSerialPort();

    logInfo(GBK("initSerialPort m_sSerialPort:%1").arg(m_sSerialPort));
    m_pSerialPort = new QSerialPort();
    m_pSerialPort->setPortName(m_sSerialPort);
    if (m_pSerialPort->open(QIODevice::ReadWrite) == false)
    {
        logError(QString("Open serialport :%1 fail!").arg(m_sSerialPort));
        deinitSerialPort();
        return;
    }

    m_pSerialPort->setBaudRate(m_nBaudRate);
    m_pSerialPort->setParity(QSerialPort::NoParity);
    m_pSerialPort->setDataBits(QSerialPort::Data8);
    m_pSerialPort->setStopBits(QSerialPort::OneStop);
    m_pSerialPort->setFlowControl(QSerialPort::NoFlowControl);

    m_pSerialPort->clearError();
    m_pSerialPort->clear();
    m_baRecvData.clear();

    connect(m_pSerialPort, SIGNAL(readyRead()), this, SLOT(sltSerialPortReadyRead()));
}

void ASvrHandler::initSpeaker()
{
    logDebug(GBK("ASvrHandler::initSpeaker"));
    logInfo(GBK("initSpeaker"));
    m_pSpeaker = new ASpeakerThread();
    m_pSpeaker->SetpeechSpeed(15);
    m_pSpeaker->SetpeechPitch(0);
    m_pSpeaker->SetpeechOverlap(0);
    m_pSpeaker->Init();
    m_pSpeaker->start();

    QTimer::singleShot(50, this, [&]()
                       {

        if(m_nIsDigitalMan>0)
        {
            if(m_nLaneType==1)
            {
                logInfo(GBK("欢迎使用自助发卡系统"));
                ShowPageText(m_pRobotCtrl->GetCurPosition(),PAGE_STANDY,GBK("欢迎使用自助发卡系统"),GBK("欢迎使用自助发卡系统"));
            }
            else
            {
                logInfo(GBK("欢迎使用自助缴费系统"));
                ShowPageText(m_pRobotCtrl->GetCurPosition(),PAGE_STANDY,GBK("欢迎使用自助缴费系统"),GBK("欢迎使用自助缴费系统"));
            }
        }
        else if(m_nIsBIgScreen>0)
        {

        }
        else
        {

            if(m_nLaneType==1)
            {
                logInfo(GBK("欢迎使用自助发卡系统"));
                m_pSpeaker->SpeechText(GBK("欢迎使用自助发卡系统"));
            }
            else
            {
                logInfo(GBK("欢迎使用自助缴费系统"));
                m_pSpeaker->SpeechText(GBK("欢迎使用自助缴费系统"));
            }
            emit sigShowPage1(m_nLaneType);
        } });
}

void ASvrHandler::startWebSocketServer()
{
    m_pWebSocketServer = new QWebSocketServer(QStringLiteral("Robot WebSocket Server"),
                                              QWebSocketServer::NonSecureMode, this);
    if (m_pWebSocketServer->listen(QHostAddress::Any, m_nWebsocketPort))
    {
        logInfo("WebSocket Server started on port %d.", m_nWebsocketPort);
        connect(m_pWebSocketServer, &QWebSocketServer::newConnection,
                this, &ASvrHandler::onNewWebSocketConnection);
        connect(m_pWebSocketServer, &QWebSocketServer::closed,
                this, &ASvrHandler::onWebSocketServerClosed);
    }
    else
    {
        logError("WebSocket Server failed to start.");
    }
}

void ASvrHandler::onNewWebSocketConnection()
{
    QWebSocket *socket = m_pWebSocketServer->nextPendingConnection();

    QUrl url = socket->requestUrl(); // 获取完整URL
    QString path = url.path();       // 仅获取路径部分，如 /DigitalHuman

    logInfo(QString("New WebSocket connection path: %1").arg(path));

    if (path == "/DigitalHuman")
    {
        if (m_pDigitalHumanSocket)
            m_pDigitalHumanSocket->close(); // 替换旧连接

        m_pDigitalHumanSocket = socket;
        logInfo("DigitalHuman connected.");
    }
    else if (path == "/Fay")
    {
        if (m_pAIFaySocket)
            m_pAIFaySocket->close(); // 替换旧连接

        m_pAIFaySocket = socket;
        logInfo("AIIntercom connected.");
    }
    else
    {
        logError("Unknown WebSocket client path: %s", qUtf8Printable(path));
        socket->close();
        socket->deleteLater();
        return;
    }

    connect(socket, &QWebSocket::textMessageReceived,
            this, &ASvrHandler::onWebSocketMessageReceived);

    connect(socket, &QWebSocket::disconnected, this, [=]()
            {
        if (socket == m_pDigitalHumanSocket)
        {
            logInfo("DigitalHuman disconnected.");
            m_pDigitalHumanSocket = nullptr;
        }
        else if (socket == m_pAIFaySocket)
        {
            logInfo("AIIntercom disconnected.");
            m_pAIFaySocket = nullptr;
        }
        socket->deleteLater(); });
}

void ASvrHandler::onWebSocketServerClosed()
{
    if (m_pWebSocketServer)
    {
        m_pWebSocketServer->close(); // 没有 stop() 方法，请使用 close()
        delete m_pWebSocketServer;
        m_pWebSocketServer = nullptr;
        logInfo("WebSocket Server has Closed!");
    }
}

void ASvrHandler::onWebSocketMessageReceived(const QString &message)
{
    QWebSocket *senderSocket = qobject_cast<QWebSocket *>(sender());

    logInfo(QString("WebSocket received from %1: %2")
                .arg(senderSocket == m_pDigitalHumanSocket ? "DigitalHuman" : senderSocket == m_pAIFaySocket ? "Fay"
                                                                                                             : "Unknown")
                .arg(message));

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
    {
        logError("Invalid JSON received.");
        return;
    }

    QJsonObject obj = doc.object();

    // 示例处理命令
    if (obj.contains("command"))
    {
        QString command = obj["command"].toString();
        if (command == "cardout")
        {
            if (m_pRobotCtrl)
            {
                logInfo("Executing command处理语音指令: 发卡");
                ((aRobotCtrlEn *)m_pRobotCtrl)->SimulatePresskey(0x33);
            }
        }
        else if (command == "help")
        {
            logInfo("Executing command处理语音指令: 求助");
        }
        else
        {
            logInfo(QString("Unknown command received: %1").arg(command));
        }
    }
}

bool ASvrHandler::sendMessageToDigitalHuman(const QJsonObject &jsonObj)
{
    if (m_nIsDigitalMan == 0 || m_pDigitalHumanSocket == nullptr)
        return false;

    QJsonObject sendObj = jsonObj;

    // 只处理 sign 为 textToShow 的情况
    if (sendObj.contains("sign") && sendObj["sign"].toString() == "textToShow" &&
        sendObj.contains("text"))
    {
        QString textContent;

        // 如果是字符串数组，先拼接成一个完整字符串
        if (sendObj["text"].isArray())
        {
            QJsonArray arr = sendObj["text"].toArray();
            QStringList lines;
            for (const QJsonValue &v : arr)
            {
                if (v.isString())
                    lines << v.toString();
            }
            textContent = lines.join(""); // 不加 \r，留给下一步统一换行处理
        }
        // 如果是单个字符串
        else if (sendObj["text"].isString())
        {
            textContent = sendObj["text"].toString();
        }

        // 按每7个字符加一个 \r
        if (!textContent.isEmpty())
        {
            QString formattedText;
            for (int i = 0; i < textContent.length(); i += 7)
            {
                formattedText += textContent.mid(i, 7);
                if (i + 7 < textContent.length())
                    formattedText += "\r";
            }
            sendObj["text"] = formattedText;
        }
    }

    QJsonDocument doc(sendObj);
    QString msg = doc.toJson(QJsonDocument::Compact);
    logInfo(GBK("发送数字人请求：") + msg);

    if (m_pDigitalHumanSocket->sendTextMessage(msg) > 0)
    {
        logInfo(GBK("发送数字人请求成功"));
        return true;
    }
    else
    {
        logInfo(GBK("发送数字人请求失败"));
        return false;
    }
}

void ASvrHandler::sendMessageToDigitalHuman(const QString &message)
{
    if (m_pDigitalHumanSocket && m_pDigitalHumanSocket->isValid())
    {
        m_pDigitalHumanSocket->sendTextMessage(message);
        logInfo(QString("Sent message to DigitalHuman: %1").arg(message));
    }
    else
    {
        logError("Failed to send message: DigitalHuman is not connected.");
    }
}

// 临牌识别初始化
void ASvrHandler::initTempPlate()
{
    logDebug(GBK("ASvrHandler::initTempPlate"));

    if (m_nIsDigitalMan == 1)
    {
        logInfo(GBK("开始连接临牌--"));
        m_pRegPlateSocket = new QTcpSocket();
        connect(m_pRegPlateSocket, SIGNAL(readyRead()), this, SLOT(sltTmpPlateReadyRead()));
        connect(m_pRegPlateSocket, SIGNAL(connected()), this, SLOT(onTmpPlateConnected()));
        connect(m_pRegPlateSocket, SIGNAL(disconnected()), this, SLOT(onTmpPlateDisconnected()));
        connect(m_pRegPlateSocket, SIGNAL(error(QAbstractSocket::SocketError)), this, SLOT(onTmpPlateError(QAbstractSocket::SocketError)));

        m_pReconnectTimer = new QTimer(this);
        connect(m_pReconnectTimer, SIGNAL(timeout()), this, SLOT(tryToConnectTmpPlate()));
        m_pReconnectTimer->setInterval(5000);   // 设置重连间隔为2秒
        m_pReconnectTimer->setSingleShot(true); // 定时器只触发一次

        m_pTmpHeartCkeckTimer = new QTimer(this);
        connect(m_pTmpHeartCkeckTimer, SIGNAL(timeout()), this, SLOT(sltCheckTmpHeart()));
        m_pTmpHeartCkeckTimer->setInterval(15000); // 设置重连间隔为2秒
        m_pTmpHeartCkeckTimer->start();

        logInfo(QString("m_sRegPlateIp:%1.").arg(m_sRegPlateIp));
        logInfo(QString("m_nRegPlatePort:%1.").arg(m_nRegPlatePort));
        m_pRegPlateSocket->connectToHost(m_sRegPlateIp, m_nRegPlatePort);
        m_pRegPlateSocket->waitForConnected(3000);
        logInfo(GBK("连接临牌成功--"));
        qDebug() << GBK("连接临牌成功--");

        QTimer::singleShot(1000, this, [&]()
                           { sltTriggerTmpPlateReg(1, 2); });
        QTimer::singleShot(6000, this, [&]()
                           { sltTriggerTmpPlateReg(0, 2); });
        QTimer::singleShot(7000, this, [&]()
                           { sltTriggerTmpPlateReg(1, 1); });
        QTimer::singleShot(12000, this, [&]()
                           { sltTriggerTmpPlateReg(0, 1); });
    }
    else
    {
        m_pTempPlate = new PlateIdentify();

        m_pTempPlate->Init();

        m_videoWidget = new VideoWidget();
        connect(m_pTempPlate, &PlateIdentify::updateImage, m_videoWidget, &VideoWidget::dateImage);
        connect(m_pTempPlate, &PlateIdentify::showVideo, m_videoWidget, &VideoWidget::VideoShow);
        connect(m_pTempPlate, &PlateIdentify::hideVideo, m_videoWidget, &VideoWidget::VideoHide);
        connect(m_pTempPlate->myOcr, SIGNAL(sigSendPlateData(QByteArray)), this, SLOT(sltSendTmpPlateSvrData(QByteArray)));
        // connect(m_pTempPlate->myOcr, SIGNAL(sigDisplayTempPlate(QString)), this, SLOT(sltDisplayTempPlate(QString)));
    }
    // 初始化UDP上传端口
    m_pTmpPlateHttpClient = new QNetworkAccessManager(this);
    connect(m_pTmpPlateHttpClient, SIGNAL(finished(QNetworkReply *)), this, SLOT(sltRequestFinished(QNetworkReply *)));
}

void ASvrHandler::sltTmpPlateReadyRead()
{
    QByteArray baData = m_pRegPlateSocket->readAll();
    logInfo(GBK("收到临牌消息:%1").arg(GBK(baData.toHex().toUpper())));

    int nCmd = baData[1] & 0XFF;
    int nPos = baData[2] & 0XFF;
    if (nCmd == 0x30)
    {
        m_tTmpRegHeartTime = QDateTime::currentDateTime();
    }
    else if (nCmd == 0x31)
    {
        if (baData.length() < 11)
            return;
        QByteArray baPlate = baData.mid(3, 8);
        logInfo(GBK("上报临时车牌:%1").arg(GBK(baPlate.toHex().toUpper())));
        SendActionRequestToDigitalMan(PAGE_LISCENT, GBK("识别到临时车牌：%1").arg(GBK2UTF8(baPlate)));
        sltSendTmpPlateSvrData(baPlate);
    }
}

void ASvrHandler::onTmpPlateConnected()
{
    logInfo(GBK("onTmpPlateConnected:Connected to server. "));
    m_tTmpRegHeartTime = QDateTime::currentDateTime();
}

void ASvrHandler::onTmpPlateDisconnected()
{
    logInfo(GBK("onTmpPlateError:Disconnected from server. Attempting to reconnect..."));
    // m_pReconnectTimer->start(); // 开始重连定时器
}

void ASvrHandler::onTmpPlateError(QAbstractSocket::SocketError)
{
    logInfo(GBK("onTmpPlateError: %1").arg(m_pRegPlateSocket->errorString()));
    // m_pReconnectTimer->start(); // 开始重连定时器
}

void ASvrHandler::tryToConnectTmpPlate()
{
    logInfo(GBK("ASvrHandler::tryToConnectTmpPlate"));
    m_pRegPlateSocket->abort(); // 断开当前连接
    QEventLoop loop;
    QTimer::singleShot(1000, &loop, SLOT(quit()));
    loop.exec();
    m_pRegPlateSocket->connectToHost(m_sRegPlateIp, m_nRegPlatePort);
}

void ASvrHandler::sltCheckTmpHeart()
{
    logInfo(GBK("ASvrHandler::sltCheckTmpHeart: %1").arg(m_tTmpRegHeartTime.toString()));
    if (m_tTmpRegHeartTime.secsTo(QDateTime::currentDateTime()) > 10)
    {
        m_pReconnectTimer->start(); // 开始重连定时器
    }
    /*static int nCount = 0;
    if(nCount % 14 == 0)
    {
        sltTriggerTmpPlateReg(1,1);
    }
    else if(nCount % 7 == 0)
    {
        sltTriggerTmpPlateReg(1,2);
    }
    nCount = (nCount+1)%14;*/
}

void ASvrHandler::sltTriggerTmpPlateReg(int nCtrl, int nPos)
{

    logInfo(QString("ASvrHandler::sltTriggerTmpPlateReg"));
    if (nCtrl == 1)
    {
        // m_pSpeaker->SpeechText(GBK("请将临时车牌对准临牌摄像头"));
        SendActionRequestToDigitalMan(PAGE_GUIDELEFT, GBK("请将临时车牌对准临牌摄像头"));
    }

    if (m_nIsDigitalMan == 1)
    {
        QByteArray baRobotData;
        baRobotData.append(0xFF);
        baRobotData.append(nCtrl & 0xFF);
        baRobotData.append(nPos & 0xFF);
        baRobotData.append(baRobotData[1] ^ baRobotData[2]);
        baRobotData.append(0xFF);
        if (m_pRegPlateSocket->isValid())
        {
            logDebug(GBK("发送临牌请求：%1").arg(QString(baRobotData.toHex().toUpper())));
            m_pRegPlateSocket->write(baRobotData);
        }
        else
        {
            logDebug(GBK("临牌套接字非法"));
        }
    }
    else
    {
        if (nCtrl == 0)
        {
            m_pTempPlate->runningStatus = false;
        }
        else if (nCtrl == 1)
        {
            if (m_pTempPlate->runningStatus)
            {
                logInfo(QString("临牌识别is Running"));
            }
            else
            {
                m_pTempPlate->urlChoose = nPos;
                m_pTempPlate->createCameraAnalysisThread();
            }
        }
    }
}

void ASvrHandler::sltSendTmpPlateSvrData(QByteArray baTmpPlateData)
{
    QNetworkRequest request;
    request.setUrl(QUrl(m_nTmpPlateSvrUrl));
    logInfo(QString("m_nTmpPlateSvrUrl:%1.").arg(m_nTmpPlateSvrUrl));
    // 设置请求的内容类型头为"application/json"
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    // 使用QJsonDocument将QJsonObject转换为QByteArray
    QJsonObject jsonObj;
    QDateTime m_dtTmpPlateTime = QDateTime::currentDateTime();
    QString staDateTime = m_dtTmpPlateTime.toString("yyyy-MM-dd HH:mm:ss");
    jsonObj["time"] = staDateTime; // 识别时间
    jsonObj["plateNumber"] = GBK2UTF8(baTmpPlateData);
    jsonObj["plateColor"] = 7; // 7临牌

    QByteArray data = QJsonDocument(jsonObj).toJson();
    logInfo(GBK("发送临时http车牌:%1").arg(GBK(data)));
    m_pTmpPlateHttpClient->post(request, data);
}

void ASvrHandler::sltRequestFinished(QNetworkReply *reply)
{
    if (reply->error() == QNetworkReply::NoError)
    {
        QString replyData = QString(reply->readAll());
        logInfo(GBK("sltRequestFinished  Send TmpPlate Success: %1").arg(replyData));
    }
    else
    {
        QString replyData = QString(reply->errorString());
        // qDebug() << "Error" << reply->errorString();
        logError(GBK("sltRequestFinished  Send TmpPlate Error: %1").arg(replyData));
    }
    reply->deleteLater();
}

void ASvrHandler::deinitAtEnd()
{
    if (NULL != m_pSerialPort)
        deinitSerialPort();
    m_pWebSocketServer->close();
}

void ASvrHandler::deinitSerialPort()
{
    if (m_pSerialPort != nullptr)
    {
        m_pSerialPort->close();
        delete m_pSerialPort;
        m_pSerialPort = nullptr;
    }
}

void ASvrHandler::sltSerialPortReadyRead()
{
    if (nullptr == m_pSerialPort)
        return;

    QByteArray baRecv = m_pSerialPort->readAll();
    handleRecvCardSerialData(baRecv);
}

void ASvrHandler::handleRecvCardSerialData(const QByteArray &baRecvData)
{
    m_baRecvData.append(baRecvData);
    int nStartPos = m_baRecvData.indexOf(0x3C);
    int nEndPos = m_baRecvData.indexOf(0x3E);
    int nStartPosMid = 0;
    logInfo(GBK("handleRecvCardSerialData baRecvData:%1").arg(QString(baRecvData.toHex().toUpper())));
    while (nStartPos >= 0 && nEndPos >= 0)
    {
        if (nEndPos < nStartPos)
        {
            m_baRecvData = m_baRecvData.right(m_baRecvData.length() - nStartPos);
            nStartPos = m_baRecvData.indexOf(0x3C);
            nEndPos = m_baRecvData.indexOf(0x3E);
            continue;
        }
        QByteArray baDataUnit = m_baRecvData.mid(nStartPos, nEndPos - nStartPos + 1);
        nStartPosMid = baDataUnit.indexOf(0x3C);
        if (nStartPosMid != 0) // 说明中间还有0x3C，丢弃前半部分不完整的信息帧
        {
            baDataUnit = baDataUnit.right(baDataUnit.length() - nStartPosMid);
        }

        baDataUnit = baDataUnit.mid(1, baDataUnit.length() - 2); // 去掉两端的0x3C和0x3E
        if (detransferredData(baDataUnit) == false)
        {
            logError(GBK("[%1] 转义失败，数据格式不合法").arg(QString(baDataUnit.toHex().toUpper())));
            // return;
        }
        else
        {
            logInfo(GBK("处理客户端请求:%1").arg(QString(baDataUnit.toHex().toUpper())));
            if (m_nLaneType == 1)
            {
                handleUnitCmdEn(baDataUnit);
            }
            else
            {
                handleUnitCmdEx(baDataUnit);
            }
        }

        if (nEndPos < m_baRecvData.length() - 1)
        {
            m_baRecvData = m_baRecvData.right(m_baRecvData.length() - nStartPos - 1);
            nStartPos = m_baRecvData.indexOf(0x3C);
            nEndPos = m_baRecvData.indexOf(0x3E);
        }
        else
        {
            m_baRecvData.clear();
            break;
        }
    }
}

void ASvrHandler::handleUnitCmdEn(QByteArray baUnitCmd)
{
    logInfo(QString("aRobotCtrl::handleUnitCmd baUnitCmd:%1").arg(GBK(baUnitCmd.toHex().toUpper())));

    int nRsctlNo = baUnitCmd[0] & 0xFF;
    unsigned char ucCmd = baUnitCmd[1];
    if (ucCmd != 0x30 && ucCmd != 0x31 && ucCmd != 0x42)
    {
        CorrectAnswer(nRsctlNo);
    }
    aRobotCtrlEn *pRobotCtrl = (aRobotCtrlEn *)m_pRobotCtrl;
    switch (ucCmd)
    {
    case 0x61:
    {
        QByteArray baData;
        baData.append(0x31);
        pRobotCtrl->ComposeMachineDataAndSend(0x61, baData); // 设置工作状态
        pRobotCtrl->UploadCradBoxInfo();

        QString SDateTime = QString::fromLocal8Bit(baUnitCmd.mid(5, 14));
        logDebug(GBK("时间SDateTime:%1").arg(SDateTime));
        QDateTime dtSynTime = QDateTime::fromString(SDateTime, "yyyyMMddhhmmss");
        logDebug(GBK("时间dtSynTime:%1").arg(dtSynTime.toString()));
        setSysTime(dtSynTime);
    }
    break;
    case 0x62: // 发卡
    {
        int nPos = 0xFF & baUnitCmd[2];

        pRobotCtrl->SendOutCard(nPos);
    }
    break;
    case 0x63: // 回收坏卡
    {
        int nPos = 0xFF & baUnitCmd[2];
        pRobotCtrl->RecycleBadCard(nPos);
    }
    break;
    case 0x64: // 播报语言
    {
        /*int nSoundIndex = QString::fromLocal8Bit(baUnitCmd.mid(2,2)).toInt(nullptr,10);
        logInfo(QString("aRobotCtrl::handleUnitCmd 播报音频:%1").arg(nSoundIndex));
        m_pSpeaker->SpeechText(nSoundIndex);*/
    }
    break;
    case 0x65: // 查询卡机状态
    {
        pRobotCtrl->UploadRobotStatus();
    }
    break;
    case 0x66: // 查询卡夹状态
    {
        pRobotCtrl->UploadCradBoxInfo();
    }
    break;
    case 0x67: // 按键取消
    {
        int nPos = 0xFF & baUnitCmd[2];
        pRobotCtrl->CancelPresskey(nPos);
    }
    break;
    case 0x68: // 控制卡道伸出
    {
        /*int nPos = 0xFF & baUnitCmd[2];
        if(nPos == 0x33)
            pRobotCtrl->ExpandPanelCtrl(0x14);*/
        // pRobotCtrl->ExpandPanelCtrl(0x14);
    }
    break;
    case 0x69: // 控制卡道回缩
    {
        /*int nPos = 0xFF & baUnitCmd[2];
        if(nPos == 0x33)
            pRobotCtrl->ExpandPanelCtrl(0);*/
        pRobotCtrl->ExpandPanelCtrl(0);
    }
    break;
    case 0x6A: // 卡盒讯息设置
    {
        int nPos = 0xFF & baUnitCmd[2];
        if (nPos >= 0x31 && nPos <= 0x34)
        {

            QByteArray baCardBox = baUnitCmd.mid(3, 8);
            QString sCardNum = QString::fromLocal8Bit(baUnitCmd.mid(11, 3));
            int nCardNum = sCardNum.toInt(nullptr, 10);
            QString sMaxCardNum = QString::fromLocal8Bit(baUnitCmd.mid(14, 3));
            int nMaxCardNum = sMaxCardNum.toInt(nullptr, 10);
            pRobotCtrl->SetCardNum(nPos, nCardNum, nMaxCardNum, baCardBox.data());
        }
    }
    break;
    case 0x6B: // 模拟按键
    {
        int nPos = 0xFF & baUnitCmd[2];
        pRobotCtrl->SimulatePresskey(nPos);
    }
    break;
    case 0x72: // 闪黄灯报警
    {
        int nCtrl = 0xFF & baUnitCmd[2];
        if (nCtrl == 0x31)
        {
            pRobotCtrl->DoAlarm();
        }
        else
        {
            pRobotCtrl->Alarm(0x30);
        }
    }
    break;
    case 0x76: // 查询设备版本信息
    {
        pRobotCtrl->UploadMachineVersion();
    }
    break;
    case 0x78: // 搓卡
    {
        logDebug(GBK("收到卡机命令：搓卡"));
        pRobotCtrl->MoveCard();
        QTimer::singleShot(500, this, [&]()
                           { pRobotCtrl->UploadMoveCardFinish(); });
    }
    break;
    case 0x79: // 从出卡口回收卡
    {
        int nPos = 0xFF & baUnitCmd[2];
        pRobotCtrl->MoveInCard(nPos);
        QTimer::singleShot(800, this, [&]()
                           { pRobotCtrl->RecycleBadCard(0x30); });
    }
    break;
    default:
        break;
    }
}

void ASvrHandler::handleUnitCmdEx(QByteArray baUnitCmd)
{
    logInfo(QString("aRobotCtrl::handleUnitCmd baUnitCmd:%1").arg(GBK(baUnitCmd.toHex().toUpper())));

    int nRsctlNo = baUnitCmd[0] & 0xFF;
    unsigned char ucCmd = baUnitCmd[1];
    if (ucCmd != 0x30 && ucCmd != 0x31 && ucCmd != 0x42)
    {
        CorrectAnswer(nRsctlNo);
    }
    aRobotCtrlEx *pRobotCtrl = (aRobotCtrlEx *)m_pRobotCtrl;
    switch (ucCmd)
    {
    case 0x61:
    {
        QString SDateTime = QString::fromLocal8Bit(baUnitCmd.mid(5, 14));
        logDebug(GBK("时间SDateTime:%1").arg(SDateTime));
        QDateTime dtSynTime = QDateTime::fromString(SDateTime, "yyyyMMddhhmmss");
        logDebug(GBK("时间dtSynTime:%1").arg(dtSynTime.toString()));
        setSysTime(dtSynTime);
    }
    break;
    case 0x63: // 退卡
    {
        int nPos = 0xFF & baUnitCmd[2];
        pRobotCtrl->SendOutCard(nPos);
    }
    break;
    case 0x64: // 收卡
    {
        int nPos = 0xFF & baUnitCmd[2];

        pRobotCtrl->RecycleBadCard(nPos);
    }
    break;
    case 0x65: // 查询缴费机状态
    {
        pRobotCtrl->UploadRobotStatus();
    }
    break;
    case 0x6D: // 控制卡道伸出
    {
        /*int nPos = 0xFF & baUnitCmd[2];
        if(nPos == 0x33)
            pRobotCtrl->ExpandPanelCtrl(0x14);*/
        // pRobotCtrl->ExpandPanelCtrl(0x14);
    }
    break;
    case 0x6E: // 控制卡道回缩
    {
        int nPos = 0xFF & baUnitCmd[2];
        if (nPos == pRobotCtrl->GetCurrentPos() || nPos == 0x32)
        {
            pRobotCtrl->ExpandPanelCtrl(0);
        }
    }
    break;
    case 0x67: // 从出卡口回收卡
    {
        int nPos = 0xFF & baUnitCmd[2];

        pRobotCtrl->RecycleBadCard(nPos);
    }
    break;
    case 0x72: // 闪黄灯报警
    {
        int nCtrl = 0xFF & baUnitCmd[2];
        if (nCtrl == 0x31)
        {
            pRobotCtrl->DoAlarm();
        }
        else
        {
            pRobotCtrl->Alarm(0x30);
        }
    }
    break;
    case 0x76: // 查询设备版本信息
    {
        pRobotCtrl->UploadMachineVersion();
    }
    break;
    case 0x78: // 搓卡
    {
        logDebug(GBK("收到卡机命令：搓卡"));
        pRobotCtrl->MoveCard();
        QTimer::singleShot(500, this, [&]()
                           { pRobotCtrl->UploadMoveCardFinish(); });
    }
    break;
    case 0x79: // 开始打印发票帧
    {
        int nPos = 0xFF & baUnitCmd[2];
        setWaitingPrint(nPos);
    }
    break;
    default:
        break;
    }
}

bool ASvrHandler::CorrectAnswer(int nRsctlNo) // 正应答
{
    if (m_pSerialPort == nullptr)
        return false;

    QByteArray baComposeData;
    baComposeData.resize(2);
    baComposeData[0] = 0xFF & nRsctlNo;
    baComposeData[1] = 0x30;
    baComposeData.append(getBcc(baComposeData));
    transferredData(baComposeData);
    baComposeData.prepend(0x3C);
    baComposeData.append(0x3E);

    logInfo(QString("ASvrHandler::CorrectAnswer baComposeData:%1").arg(GBK(baComposeData.toHex().toUpper())));
    int rc = m_pSerialPort->write(baComposeData);
    m_pSerialPort->flush();
    return true;
}

//------------------------------------------------------------------
char ASvrHandler::getBcc(QByteArray baData)
{
    int i;
    char bcc = 0;
    for (i = 0; i < baData.length(); i++)
    {
        bcc ^= baData[i];
    }

    return bcc;
}

bool ASvrHandler::setSysTime(QDateTime dtSynTime)
{
    logDebug(GBK("ASvrHandler::setSysTime"));
#ifdef Q_OS_WIN
    SYSTEMTIME st;
    // GetSystemTime(&st);

    st.wYear = dtSynTime.date().year();
    st.wMonth = dtSynTime.date().month();
    st.wDay = dtSynTime.date().day();
    st.wDayOfWeek = dtSynTime.date().dayOfWeek();

    st.wHour = dtSynTime.time().hour();
    st.wMinute = dtSynTime.time().minute();
    st.wSecond = dtSynTime.time().second();
    st.wMilliseconds = dtSynTime.time().msec();

    // if(SetSystemTime(&st)==false)
    if (SetLocalTime(&st) == false)
    {
        qInfo() << "[TimeSyn] TimeSyn to:" << dtSynTime << " Fail!";
        m_dtLastSync = QDateTime::currentDateTime();
        timeSynLogToGUI(TOGBK("设置本地时间失败，时间同步失败！"));
        return false;
    }
#elif defined Q_OS_LINUX
    struct timeval tv;
    tv.tv_sec = dtSynTime.toTime_t();
    tv.tv_usec = 0;
    if (settimeofday(&tv, NULL) == -1)
    {
        // qInfo()<<"[TimeSyn] TimeSyn to:"<< dtSynTime <<"Fail!";
        return false;
    }
#endif
    return true;
}

void ASvrHandler::createRobotHandler()
{
    logDebug(GBK("ASvrHandler::createRobotHandle"));

    if (m_nLaneType == 1)
    {
        logInfo(GBK("入口"));
        m_pRobotCtrl = new aRobotCtrlEn();
    }
    else
    {
        logInfo(GBK("出口"));
        m_pRobotCtrl = new aRobotCtrlEx();
    }

    if (m_pRobotCtrl)
    {
        logInfo(GBK("m_pRobotCtrl 对象已正确初始化"));
    }
    else
    {
        logInfo(GBK("m_pRobotCtrl 对象初始化失败"));
    }
    connect(m_pRobotCtrl, SIGNAL(sigSendSvrData(QByteArray)), this, SLOT(sltSendSvrData(QByteArray)));
    connect(m_pRobotCtrl, SIGNAL(sigTriggerTmpPlateReg(int, int)), this, SLOT(sltTriggerTmpPlateReg(int, int)));
    connect(m_pRobotCtrl, SIGNAL(sigHandHelpKey(int)), this, SLOT(sltHandHelpKey(int)));
    connect(m_pRobotCtrl, SIGNAL(sigStopWaitingPrint()), this, SLOT(sltStopWaitingPrint()));
    m_pRobotCtrl->moveToThread(m_pRobotCtrl);
    m_pRobotCtrl->start();

    m_pWaitingPrintTimer = new QTimer(this);
    connect(m_pWaitingPrintTimer, SIGNAL(timeout()), this, SLOT(sltWaitingPrintTimeout()));
    m_pWaitingPrintTimer->setInterval(6000);   // 设置重连间隔为2秒
    m_pWaitingPrintTimer->setSingleShot(true); // 定时器只触发一次

    m_pSoundWarningPrintTimer = new QTimer(this);
    connect(m_pSoundWarningPrintTimer, SIGNAL(timeout()), this, SLOT(sltSoundWarningPrint()));
    m_pSoundWarningPrintTimer->setInterval(10000); // 设置重连间隔为2秒
}

void ASvrHandler::sltSendSvrData(QByteArray baData)
{

    if (m_pSerialPort == nullptr)
        return;

    QByteArray baComposeData;
    static unsigned int nRSCTL = 0;
    baComposeData.append(0xFF & (nRSCTL + 0x30));
    nRSCTL = ((nRSCTL + 1) % 10);
    if (baData.length() > 0)
        baComposeData.append(baData);
    baComposeData.append(getBcc(baComposeData));
    transferredData(baComposeData);
    baComposeData.prepend(0x3C);
    baComposeData.append(0x3E);

    logInfo(QString("ASvrHandler::sltSendSvrData baComposeData:%1").arg(GBK(baComposeData.toHex().toUpper())));
    int rc = m_pSerialPort->write(baComposeData);
    m_pSerialPort->flush();
}

void ASvrHandler::Power_On()
{
    logDebug("启动软件时发上电信息");
    QByteArray baData;
    baData.resize(1);
    baData[0] = 0x41;
    sltSendSvrData(baData);
}

void ASvrHandler::startHttpServer()
{
    m_pTcpServerManage = new JQHttpServer::TcpServerManage(6); // 设置最大处理线程数，默认2个
    m_pTcpServerManage->setHttpAcceptedCallback(onHttpAccepted);
    bool listenSucceed = m_pTcpServerManage->listen(QHostAddress::Any, m_nSvrPort);
    logInfo(GBK("界面HTTP服务端口：%1。").arg(m_nSvrPort));
    if (!listenSucceed)
    {
        logError(GBK("启动HTTP服务失败。"));
        exit(0);
    }
    else
    {
        logInfo(GBK("启动HTTP服务成功。"));
    }
}

void ASvrHandler::sltHandGuiMsg(QString sGuiMsg)
{
    try
    {
        QJsonDocument jsonDoc = QJsonDocument::fromJson(sGuiMsg.toUtf8());
        QJsonObject joCmdInfo = jsonDoc.object();
        QString sMsgType = joCmdInfo["msgType"].toString();
        int nMsgType = sMsgType.toInt();
        switch (nMsgType)
        {
        case 0: // 上班
        {
            QString sText;
            if (m_nLaneType == 1)
                sText = GBK("欢迎使用自助发卡系统");
            else
                sText = GBK("欢迎使用自助缴费系统");
            if (m_nIsDigitalMan > 0)
            {
                ShowPageText(2, PAGE_STANDY, sText, sText);
            }
            else if (m_nIsBIgScreen > 0)
            {
            }
            else
            {
                m_pSpeaker->SpeechText(sText);
                emit sigShowPage1(m_nLaneType);
            }
            m_pRobotCtrl->ExpandPanelCtrl(0);
            m_bIsWork = true;
        }
        break;
        case 1: // 下班
        {
            QString sText;
            if (m_nLaneType == 1)
                sText = GBK("欢迎使用自助发卡系统");
            else
                sText = GBK("欢迎使用自助缴费系统");
            if (m_nIsDigitalMan > 0)
            {

                ShowPageText(2, PAGE_STANDY, sText, sText);
            }
            else if (m_nIsBIgScreen > 0)
            {
            }
            else
            {
                m_pSpeaker->SpeechText(sText);
                emit sigShowPage1(m_nLaneType);
            }
            m_pRobotCtrl->ExpandPanelCtrl(0);
            m_bIsWork = false;
        }
        break;
        case 2: // 车辆到达
        {
            QString sText;
            if (m_nLaneType == 1)
                sText = GBK("请按键取卡");
            else
                sText = GBK("请插入通行卡");
            if (m_nIsDigitalMan > 0)
            {
                ShowPageText(m_pRobotCtrl->GetCurPosition(), PAGE_GUIDELEFT, sText, sText);
            }
            else if (m_nIsBIgScreen > 0)
            {
            }
            else
            {
                m_pSpeaker->SpeechText(sText);
                if (m_nLaneType == 1)
                {
                    emit sigShowPage2(GBK("车辆到达"), sText, GIF_PushKey);
                }
                else
                {
                    emit sigShowPage2(GBK("车辆到达"), sText, GIF_InsertCard);
                }
            }
            m_bIsCarArrive = true;

            // 3秒后判断有没有识别到车牌
            m_bIsGetPlate = false;
            QTimer::singleShot(3000, this, [&]()
                               {
                    if(!m_bIsGetPlate)
                    {

                        if(m_nIsDigitalMan>0)
                        {
                            ShowPageText(m_pRobotCtrl->GetCurPosition(),PAGE_GUIDELEFT,GBK("临时车牌请按临牌按键并展示临时车牌"),GBK("临时车牌请按临牌按键\n并展示临时车牌"));
                        }
                        else if(m_nIsBIgScreen>0)
                        {

                        }
                        else
                        {
                            m_pSpeaker->SpeechText(GBK("临时车牌请按临牌按键并展示临时车牌"));
                            emit sigShowPage4(GBK("临时车牌请按临牌按键并展示临时车牌"),GBK("如需帮助，请按求助键"));

                        }
                    } });
        }
        break;
        case 3: // 车辆离开
        {

            if (m_nIsDigitalMan > 0)
            {
                QString sText;
                if (m_nLaneType == 1)
                    sText = GBK("欢迎使用自助发卡系统");
                else
                    sText = GBK("欢迎使用自助缴费系统");
                ShowPageText(m_pRobotCtrl->GetCurPosition(), PAGE_STANDY, "", sText);
            }
            else if (m_nIsBIgScreen > 0)
            {
            }
            else
            {
                emit sigShowPage1(m_nLaneType);
            }

            aRobotCtrlEx *pRobotCtrl = (aRobotCtrlEx *)m_pRobotCtrl;
            pRobotCtrl->RecycleBill();

            m_bIsCarArrive = false;
        }
        break;
        case 4: // 已按键取卡
        {
            QString sText = GBK("处理中，请稍后");

            if (m_nIsDigitalMan > 0)
            {
                ShowPageText(m_pRobotCtrl->GetCurPosition(), PAGE_STANDY, sText, sText);
            }
            else if (m_nIsBIgScreen > 0)
            {
            }
            else
            {
                m_pSpeaker->SpeechText(sText);
                emit sigShowPage4(sText, GBK("如需帮助，请按求助键"));
            }
        }
        break;
        case 5: // 写卡成功
        {

            QString sCarPlate = joCmdInfo["carPlate"].toString();
            QString sCarType = joCmdInfo["carType"].toString();
            if (g_qmVehTypeText.contains(sCarType))
            {
                sCarType = g_qmVehTypeText[sCarType];
            }
            QString sStationName = joCmdInfo["stationName"].toString();

            if (m_nIsDigitalMan > 0)
            {

                QString sText = GBK("车牌：%1\n车型：%2\n入口：%3\n请取走您的通行卡").arg(sCarPlate).arg(sCarType).arg(sStationName);
                ShowPageText(m_pRobotCtrl->GetCurPosition(), PAGE_GUIDELEFT, GBK("请取走您的通行卡"), sText);
            }
            else if (m_nIsBIgScreen > 0)
            {
            }
            else
            {
                m_pSpeaker->SpeechText(GBK("请取走您的通行卡"));
                QStringList carInfo;
                carInfo.append(QString("车牌：%1").arg(sCarPlate));
                carInfo.append(QString("车型：%1").arg(sCarType));
                carInfo.append(QString("入口：%1").arg(sStationName));
                emit sigShowPage3(GBK("发卡成功"), carInfo, GBK("请取走您的通行卡"), GIF_TakeCard);
            }
        }
        break;
        case 6: // 计费成功
        {

            QString sFee = joCmdInfo["fee"].toString();
            QString sCarPlate = joCmdInfo["carPlate"].toString();
            QString sCarType = joCmdInfo["carType"].toString();
            if (g_qmVehTypeText.contains(sCarType))
            {
                sCarType = g_qmVehTypeText[sCarType];
            }
            QString sStationName = joCmdInfo["entryStationName"].toString();

            if (m_nIsDigitalMan > 0)
            {
                QString sText = GBK("车牌：%1\n车型：%2\n入口：%3\n请缴费%4元").arg(sCarPlate).arg(sCarType).arg(sStationName).arg(sFee);
                ShowPageText(m_pRobotCtrl->GetCurPosition(), PAGE_GUIDELEFT, GBK("收费%1元，请出示付款码").arg(sFee), sText);
            }
            else if (m_nIsBIgScreen > 0)
            {
            }
            else
            {
                m_pSpeaker->SpeechText(GBK("请出示付款码"));
                QStringList carInfo;
                carInfo.append(QString("车牌：%1").arg(sCarPlate));
                carInfo.append(QString("车型：%1").arg(sCarType));
                carInfo.append(QString("入口：%1").arg(sStationName));
                carInfo.append(QString("金额：%1元").arg(sFee));
                emit sigShowPage3(GBK("计费成功"), carInfo, GBK("请出示付款码"), GIF_Pay);
            }
        }
        break;
        case 7: // 支付成功
        {

            QString sCarPlate = joCmdInfo["carPlate"].toString();
            QString sCarType = joCmdInfo["carType"].toString();
            if (g_qmVehTypeText.contains(sCarType))
            {
                sCarType = g_qmVehTypeText[sCarType];
            }
            QString sStationName = joCmdInfo["entryStationName"].toString();
            QString sPayType = joCmdInfo["payType"].toString();
            float nFee = joCmdInfo["fee"].toString().toFloat();

            if (m_nIsDigitalMan > 0)
            {
                if (sPayType == "0" && nFee > 0)
                {
                    QString sText = GBK("车牌：%1\n车型：%2\n入口：%3\n支付成功，请取发票").arg(sCarPlate).arg(sCarType).arg(sStationName);
                    ShowPageText(m_pRobotCtrl->GetCurPosition(), PAGE_GUIDELEFT, GBK("支付成功，请取发票"), sText);
                }
                else
                {
                    QString sText = GBK("车牌：%1\n车型：%2\n入口：%3\n支付成功，请通行").arg(sCarPlate).arg(sCarType).arg(sStationName);
                    ShowPageText(m_pRobotCtrl->GetCurPosition(), PAGE_GUIDELEFT, GBK("支付成功，请通行"), sText);
                }
            }
            else if (m_nIsBIgScreen > 0)
            {
            }
            else
            {
                m_pSpeaker->SpeechText(GBK("支付成功，请取发票"));
                QStringList carInfo;
                carInfo.append(QString("车牌：%1").arg(sCarPlate));
                carInfo.append(QString("车型：%1").arg(sCarType));
                carInfo.append(QString("入口：%1").arg(sStationName));
                if (sPayType == "0" && nFee > 0)
                {
                    emit sigShowPage3(GBK("支付成功"), carInfo, GBK("支付成功，请取发票"), GIF_TakeTicket);
                }
                else
                {
                    emit sigShowPage3(GBK("支付成功"), carInfo, GBK("支付成功，请通行"), GIF_PassCar);
                }
            }
        }
        break;
        case 8: // 异常情况信息提示
        {
            QString sText = joCmdInfo["errorMsg"].toString();
            int nDetails = joCmdInfo["details"].toString().toInt();

            if (m_nIsDigitalMan > 0)
            {
                if (nDetails == 0)
                    ShowPageText(m_pRobotCtrl->GetCurPosition(), PAGE_STANDY, sText, sText);
                else
                    ShowPageText(m_pRobotCtrl->GetCurPosition(), PAGE_LISCENT, sText, sText);
            }
            else if (m_nIsBIgScreen > 0)
            {
            }
            else
            {
                m_pSpeaker->SpeechText(sText);
                emit sigShowPage4(sText, GBK("如需帮助，请按求助键"));
            }
        }
        break;
        case 9: // 已取卡
        {
            QString sText = GBK("请通行，祝您一路平安");

            if (m_nIsDigitalMan > 0)
            {
                ShowPageText(m_pRobotCtrl->GetCurPosition(), PAGE_GUIDERIGHT, sText, sText);
            }
            else if (m_nIsBIgScreen > 0)
            {
            }
            else
            {
                m_pSpeaker->SpeechText(sText);
                emit sigShowPage2(GBK("交易成功"), sText, GIF_PassCar);
            }
        }
        break;
        case 13: // 天线交易成功
        {
            if (m_nLaneType == 1)
            {
                QString sCarPlate = joCmdInfo["carPlate"].toString();
                QString sCarType = joCmdInfo["carType"].toString();
                if (g_qmVehTypeText.contains(sCarType))
                {
                    sCarType = g_qmVehTypeText[sCarType];
                }

                if (m_nIsDigitalMan > 0)
                {
                    QString sText = GBK("车牌：%1\n车型：%2\n天线交易成功，请通行").arg(sCarPlate).arg(sCarType);
                    ShowPageText(m_pRobotCtrl->GetCurPosition(), PAGE_GUIDELEFT, GBK("天线交易成功，请通行，祝您一路平安"), sText);
                }
                else if (m_nIsBIgScreen > 0)
                {
                }
                else
                {
                    m_pSpeaker->SpeechText(GBK("天线交易成功，请通行，祝您一路平安"));
                    QStringList carInfo;
                    carInfo.append(QString("车牌：%1").arg(sCarPlate));
                    carInfo.append(QString("车型：%1").arg(sCarType));
                    emit sigShowPage3(GBK("交易成功"), carInfo, GBK("天线交易成功，请通行，祝您一路平安"), GIF_PassCar);
                }
            }
            else
            {
                QString sCarPlate = joCmdInfo["carPlate"].toString();
                QString sStationName = joCmdInfo["entryStationName"].toString();
                QString sFee = joCmdInfo["fee"].toString();
                QString sCarType = joCmdInfo["carType"].toString();

                if (m_nIsDigitalMan > 0)
                {
                    QString sText = GBK("车牌：%1\n入口：%2\n金额：%3元\n天线交易成功，请通行").arg(sCarPlate).arg(sStationName).arg(sFee);
                    ShowPageText(m_pRobotCtrl->GetCurPosition(), PAGE_GUIDELEFT, GBK("天线交易成功，请通行，祝您一路平安"), sText);
                }
                else if (m_nIsBIgScreen > 0)
                {
                }
                else
                {
                    m_pSpeaker->SpeechText(GBK("天线交易成功，请通行，祝您一路平安"));
                    QStringList carInfo;
                    carInfo.append(QString("车牌：%1").arg(sCarPlate));
                    carInfo.append(QString("车型：%1").arg(sCarType));
                    carInfo.append(QString("入口：%1").arg(sStationName));
                    carInfo.append(QString("金额：%1元").arg(sFee));
                    emit sigShowPage3(GBK("交易成功"), carInfo, GBK("天线交易成功，请通行，祝您一路平安"), GIF_PassCar);
                }
            }
        }
        break;
        case 14: // 报警
        {
            int nState = joCmdInfo["state"].toString().toInt();
            if (nState == 0x31)
            {
                m_pRobotCtrl->Alarm(0x33);
            }
            else
            {
                m_pRobotCtrl->Alarm(0x30);
            }
        }
        break;
        case 15: // 车牌上报
        {
            /*QString sText;
            if(m_nLaneType == 1)
                sText = GBK("请按键取卡");
            else
                sText = GBK("请插入通行卡");
            ShowPageText(m_pRobotCtrl->GetCurPosition(),PAGE_GUIDELEFT,sText,sText);*/
            QString sPlateColor = joCmdInfo["plateColor"].toString();
            QString sCarType = joCmdInfo["carType"].toString();
            logInfo(GBK("m_bIsCarArrive：%1。").arg(m_bIsCarArrive));
            logInfo(GBK("m_bIsWork%1。").arg(m_bIsWork));
            if (m_bIsCarArrive)
            {
                if (true)
                {
                    if (sCarType == "1" || sCarType == "11")
                    {
                        m_pRobotCtrl->ExpandPanelCtrl(0x14);
                    }
                    else if (sCarType == "" && (sPlateColor == "0" || sPlateColor == "4" || sPlateColor == "3"))
                    {
                        m_pRobotCtrl->ExpandPanelCtrl(0x14);
                    }
                }
                m_bIsGetPlate = true;
            }
        }
        break;
        default:
            break;
        }
    }
    catch (...)
    {
        logError(GBK("解析GUI请求失败"));
    }
}

void ASvrHandler::sltRecvDigitalManMsg(QString msg)
{
    logInfo(GBK("接收到数字人数据：") + msg);
}

void ASvrHandler::onDigitalConnected()
{
    logInfo(GBK("onDigitalConnected:Connected  server."));
    if (m_nLaneType == 1)
    {
        logInfo(GBK("欢迎使用自助发卡系统"));
        ShowPageText(m_pRobotCtrl->GetCurPosition(), PAGE_STANDY, GBK("欢迎使用自助发卡系统"), GBK("欢迎使用自助发卡系统"));
    }
    else
    {
        logInfo(GBK("欢迎使用自助缴费系统"));
        ShowPageText(m_pRobotCtrl->GetCurPosition(), PAGE_STANDY, GBK("欢迎使用自助缴费系统"), GBK("欢迎使用自助缴费系统"));
    }
}

void ASvrHandler::ShowPageText(int nPos, int nPageNo, QString sSoundData, QString sShowData)
{
    if (m_nIsDigitalMan > 0)
    {
        if (sSoundData.length() > 0)
        {
            SendActionRequestToDigitalMan(nPageNo, sSoundData);
        }
        QStringList lsTexts = sShowData.split("\n");
        SendShowTextToDigitalMan(nPos, lsTexts);
    }
    else
    {

        if (sSoundData.length() > 0)
        {
            m_pSpeaker->SpeechText(sSoundData);
        }
        emit sigShowPageText(nPos, nPageNo, sShowData);
    }
}

bool ASvrHandler::SendShowTextToDigitalMan(int nPos, QStringList lsTexts)
{
    logInfo(QString(">> SendShowTextToDigitalMan called. Pos: %1, Text count: %2").arg(nPos).arg(lsTexts.size()));

    if (lsTexts.isEmpty())
    {
        logInfo(">> SendShowTextToDigitalMan aborted: text list is empty.");
        return false;
    }

    ClearTextToDigitalMan();

    QJsonObject jsonObj;
    jsonObj["sign"] = "textToShow";
    jsonObj["text"] = QJsonArray::fromStringList(lsTexts);
    jsonObj["size"] = -6;
    jsonObj["location"] = (nPos == 1) ? 0 : 1;

    logInfo(QString(">> Sending text to DigitalHuman. Location: %1, Text: %2").arg(jsonObj["location"].toInt()).arg(lsTexts.join(" | ")));

    return sendMessageToDigitalHuman(jsonObj);
}

bool ASvrHandler::SendActionRequestToDigitalMan(int nAnim, QString sText)
{
    logInfo(QString(">> SendActionRequestToDigitalMan called. Anim: %1, Text: %2").arg(nAnim).arg(sText));

    m_sLastGuiText = sText;
    m_tLastGuiTime = QDateTime::currentDateTime();

    sText.replace("ETC", "E T C");
    sText.replace("etc", "e t c");
    sText.replace("CPC", "C P C");
    sText.replace("cpc", "c p c");

    QJsonObject jsonObj;
    jsonObj["sign"] = "actionRequest";
    jsonObj["anim"] = nAnim;
    jsonObj["text"] = sText;
    jsonObj["volume"] = 100;
    jsonObj["speed"] = 60;

    return sendMessageToDigitalHuman(jsonObj);
}

bool ASvrHandler::ClearTextToDigitalMan()
{
    logInfo(">> ClearTextToDigitalMan called.");

    QJsonObject jsonLeft;
    jsonLeft["sign"] = "textToShow";
    jsonLeft["text"] = QJsonArray();
    jsonLeft["size"] = 6;
    jsonLeft["location"] = 0;

    bool leftSent = sendMessageToDigitalHuman(jsonLeft);
    logInfo(QString(">> Cleared text on left screen: %1").arg(leftSent));

    QEventLoop loop;
    QTimer::singleShot(10, &loop, SLOT(quit()));
    loop.exec();

    QJsonObject jsonRight = jsonLeft;
    jsonRight["location"] = 1;

    bool rightSent = sendMessageToDigitalHuman(jsonRight);
    logInfo(QString(">> Cleared text on right screen: %1").arg(rightSent));

    return leftSent && rightSent;
}

bool ASvrHandler::setWaitingPrint(int nPos)
{
    if (m_bIsPrintWarning == false)
    {
        m_bIsWaitingPrint = true;
        m_nPrintPos = nPos;
        m_pWaitingPrintTimer->start();
    }
}

void ASvrHandler::sltWaitingPrintTimeout()
{
    if (m_bIsWaitingPrint)
    {
        m_pRobotCtrl->Alarm(0x33);
        m_pSoundWarningPrintTimer->start();
        ReportPrintFault();
    }
}

void ASvrHandler::sltSoundWarningPrint()
{
    if (m_nPrintPos == 0x31)
        m_pSpeaker->SpeechText(GBK("上工位出票异常，打印机故障"));
    else
        m_pSpeaker->SpeechText(GBK("下工位出票异常，打印机故障"));
}

void ASvrHandler::resetPrintWarning()
{
    m_bIsWaitingPrint = false;
    m_pSoundWarningPrintTimer->stop();
    m_pRobotCtrl->Alarm(0x30);
}

void ASvrHandler::sltStopWaitingPrint()
{
    m_bIsWaitingPrint = false;
    m_pWaitingPrintTimer->stop();
}

bool ASvrHandler::ReportPrintFault()
{
    QByteArray baRobotData;
    baRobotData.resize(3);
    baRobotData[0] = 0x51;

    int nCurPos = m_pRobotCtrl->GetCurrentPos();
    if (nCurPos == 0x31)
        baRobotData[1] = 0x31;
    else
        baRobotData[1] = 0x32;
    baRobotData[2] = 0X31;
    sltSendSvrData(baRobotData);
}

void ASvrHandler::sltHandHelpKey(int nPos)
{
    if (m_pSoundWarningPrintTimer->isActive())
    {
        resetPrintWarning();
    }
    else
    {
        m_pRobotCtrl->DoAlarm();
        QByteArray baRobotData;
        baRobotData.resize(2);
        baRobotData[0] = 0x46;
        if (nPos == 0x31)
            baRobotData[1] = 0x31;
        else
            baRobotData[1] = 0x32;
        sltSendSvrData(baRobotData);
    }
}
