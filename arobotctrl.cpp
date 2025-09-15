#include "arobotctrl.h"
#include "amylog.h"
#include "ainisetting.h"

void transferredData(QByteArray &baData)
{
    for(int i=0;i<baData.length();i++)
    {
        if(baData[i]==(char)0x3C)
        {
            baData[i]=0x3D;
            i++;
            baData.insert(i,0x5C);
        }
        else if(baData[i]==(char)0x3E)
        {
            baData[i]=0x3D;
            i++;
            baData.insert(i,0x5E);
        }
        else if(baData[i]==(char)0x3D)
        {
            i++;
            baData.insert(i,0x5D);
        }
    }
}



//bool detransferredData(QByteArray &baData)
//{
//    int nPos=0;
//    while((nPos=baData.indexOf(0x3D,nPos))>=0)
//    {
//        if(nPos==baData.length()-1)
//            return false;

//        switch (baData[nPos])
//        {
//        case 0x5C:
//            baData[nPos]=0x3C;
//            nPos++;
//            baData.remove(nPos,1);
//            break;
//        case 0x5D:
//            baData[nPos]=0x3D;
//            nPos++;
//            baData.remove(nPos,1);
//            break;
//        case 0x5E:
//            baData[nPos]=0x3E;
//            nPos++;
//            baData.remove(nPos,1);
//            break;
//        default:
//            return false;
//            break;
//        }
//    }
//    return true;
//}

bool detransferredData(QByteArray &baData)
{
    int nPos=0;
    while((nPos=baData.indexOf(0x3D,nPos))>=0)
    {
        if(nPos==baData.length()-1)
            return false;
        nPos++;
        switch (baData[nPos])
        {
        case 0x5C:
            baData[nPos-1]=0x3C;
            baData.remove(nPos,1);
            break;
        case 0x5D:
            baData[nPos-1]=0x3D;
            baData.remove(nPos,1);
            break;
        case 0x5E:
            baData[nPos-1]=0x3E;
            baData.remove(nPos,1);
            break;
        default:
            return false;
            break;
        }
    }
    return true;
}


aRobotCtrl::aRobotCtrl(QObject *parent) : QThread(parent)
{
    m_pRobotSerialPort = nullptr;
    m_lastPushTime = 0;
    m_nMoveCardPos = CardPos_Front;
}

void aRobotCtrl::run()
{
    QThread::currentThread()->setObjectName("RobotCtrl");
    logInfo(QString("aRobotCtrl::run"));
    initAtBegin();
    logInfo(QString("thread %1 is started.").arg(objectName()));
    exec();
    deinitAtEnd();
    logInfo(QString("thread %1 is finished.").arg(objectName()));
}

void aRobotCtrl::initAtBegin()
{
    readIniCfg();
    initSerialPort();
}

void aRobotCtrl::deinitAtEnd()
{
    if(NULL != m_pRobotSerialPort)
        deinitSerialPort();
}



void aRobotCtrl::initSerialPort()
{

    if(NULL != m_pRobotSerialPort)
        deinitSerialPort();

    logInfo(GBK("initSerialPort m_sSerialPort:%1").arg(m_sSerialPort));
    m_pRobotSerialPort = new QSerialPort();
    m_pRobotSerialPort->setPortName(m_sSerialPort);
    if(m_pRobotSerialPort->open(QIODevice::ReadWrite)==false)
    {
        logError(QString("Open serialport :%1 fail!").arg(m_sSerialPort));
        deinitSerialPort();
        return;
    }

    m_pRobotSerialPort->setBaudRate(m_nBaudRate);
    m_pRobotSerialPort->setParity(QSerialPort::NoParity);
    m_pRobotSerialPort->setDataBits(QSerialPort::Data8);
    m_pRobotSerialPort->setStopBits(QSerialPort::OneStop);
    m_pRobotSerialPort->setFlowControl(QSerialPort::NoFlowControl);

    m_pRobotSerialPort->clearError();
    m_pRobotSerialPort->clear();
    m_baRecvData.clear();

    connect(m_pRobotSerialPort, SIGNAL(readyRead()), this, SLOT(sltSerialPortReadyRead()));

    connect(this, SIGNAL(sigSendSerialData(QByteArray)), this, SLOT(sltSendSerialData(QByteArray)));


    ExpandPanelCtrl(0);
}

void aRobotCtrl::deinitSerialPort()
{
    if(m_pRobotSerialPort!=nullptr)
    {
        m_pRobotSerialPort->close();
        delete m_pRobotSerialPort;
        m_pRobotSerialPort = nullptr;
    }
}

void aRobotCtrl::readIniCfg()
{
    AIniSetting aSetting("./RobotCfg.ini");
    m_sSerialPort = aSetting.getCfgValue("Robot","RobotSerialPort","/dev/ttyS1");
    m_nBaudRate = aSetting.getCfgValue("Robot","BaudRate","115200").toInt();
}

void aRobotCtrl::sltSerialPortReadyRead()
{
    if(nullptr == m_pRobotSerialPort)
        return;

    QByteArray baRecv = m_pRobotSerialPort->readAll();
    handleRecvCardSerialData(baRecv);
}

void aRobotCtrl::handleRecvCardSerialData(const QByteArray &baRecvData)
{
    m_baRecvData.append(baRecvData);
    int nStartPos = m_baRecvData.indexOf(0x3C);
    int nEndPos = m_baRecvData.indexOf(0x3E);
    int nStartPosMid = 0;
    logInfo(GBK("handleRecvCardSerialData baRecvData:%1").arg(QString(baRecvData.toHex().toUpper())));
        while(nStartPos>=0 && nEndPos>=0)
        {
            if(nEndPos<nStartPos)
            {
                m_baRecvData = m_baRecvData.right(m_baRecvData.length() - nStartPos);
                nStartPos = m_baRecvData.indexOf(0x3C);
                nEndPos = m_baRecvData.indexOf(0x3E);
                continue;
            }
            QByteArray baDataUnit=m_baRecvData.mid(nStartPos,nEndPos-nStartPos+1);
            nStartPosMid = baDataUnit.indexOf(0x3C,nStartPos+1);
            if(nStartPosMid!=0)//说明中间还有0x3C，丢弃前半部分不完整的信息帧
            {
                baDataUnit=baDataUnit.right(baDataUnit.length() - nStartPosMid);
            }

            baDataUnit = baDataUnit.mid(1,baDataUnit.length()-2);//去掉两端的0x3C和0x3E
            if(detransferredData(baDataUnit)==false)
            {
                logError(GBK("[%1] 转义失败，数据格式不合法").arg(QString(baDataUnit.toHex().toUpper())));
                //return;
            }
            else
            {
                logInfo(GBK("处理客户端请求:%1").arg(QString(baDataUnit.toHex().toUpper())));
                unsigned char cBcc=baDataUnit[baDataUnit.length()-1];

                baDataUnit = baDataUnit.left(baDataUnit.length()-1);
                unsigned char cBccSelf = getBcc(baDataUnit);
                if(cBccSelf!=cBcc)
                {
                    logError(GBK("BCC校验失败，本地BCC:%1 远程BCC:%2")
                             .arg(QString::asprintf("%02X",(int)cBccSelf))
                             .arg(QString::asprintf("%02X",(int)cBcc)));
                }
                else
                {
                    handleUnitCmd(baDataUnit);
                }
            }

            if(nEndPos<m_baRecvData.length()-1)
            {
                m_baRecvData=m_baRecvData.right(m_baRecvData.length() - nStartPos-1);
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

void aRobotCtrl::handleUnitCmd(QByteArray baUnitCmd)
{
    logInfo(QString("aRobotCtrl::handleUnitCmd baUnitCmd:%1").arg(GBK(baUnitCmd.toHex().toUpper())));
    unsigned char ucCmd=baUnitCmd[1];
    //baUnitCmd=baUnitCmd.mid(2,baUnitCmd.length()-3);

    switch (ucCmd) {
    case 0x30:
    case 0x31:
    {
        //emit sigSendSvrData(baUnitCmd);
    }
        break;
    case 0x53:  //临牌按键消息
    {
        int nTmpPlatePos = 0xFF & baUnitCmd[2];

        if(nTmpPlatePos == 0x31)
            emit sigTriggerTmpPlateReg(1,1);
        else
            emit sigTriggerTmpPlateReg(1,2);
    }
        break;
    default:
        break;
    }
}

char aRobotCtrl::getBcc(QByteArray baData)
{
    int i;
    char bcc = 0;
    for ( i = 0; i < baData.length(); i++ )
    {
        bcc ^= baData[i];
    }

    return bcc;
}

void aRobotCtrl::ComposeMachineDataAndSend(QChar cCmd,QByteArray baData,int nRsctlNo)
{
    QByteArray baComposeData;
    static unsigned int nRSCTL = 0;
    if (nRsctlNo != 0)
    {
        baComposeData.append(0xFF & nRsctlNo);
    }
    else
    {
        baComposeData.append(0xFF & (nRSCTL+0x30));
    }
    nRSCTL= ((nRSCTL+1)%10);
    baComposeData.append(cCmd);
    if(baData.length()>0)
        baComposeData.append(baData);
    baComposeData.append(getBcc(baComposeData));
    transferredData(baComposeData);
    baComposeData.prepend(0x3C);
    baComposeData.append(0x3E);

    logInfo(QString("aRobotCtrl::ComposeMachineDataAndSend baComposeData:%1").arg(GBK(baComposeData.toHex().toUpper())));
    emit sigSendSerialData(baComposeData);
}

void aRobotCtrl::sltSendSerialData(QByteArray baData)
{
    logInfo(QString("aRobotCtrl::sltSendSerialData baData:%1").arg(GBK(baData.toHex().toUpper())));

    int rc = m_pRobotSerialPort->write(baData);
    m_pRobotSerialPort->flush();
}

bool aRobotCtrl::ExpandPanelCtrl(int nExpandLen)
{
    logDebug(GBK("aRobotCtrl::ExpandPanelCtrl"));
    QByteArray baData;
    baData.append(0x33);
    baData.append(0xFF & nExpandLen);
    ComposeMachineDataAndSend(0x68, baData);
    return true;
}

bool aRobotCtrl::CorrectAnswer(int nRsctlNo)  //正应答
{
    QByteArray baData;
    ComposeMachineDataAndSend(0x30, baData,nRsctlNo);
    return true;
}

QByteArray aRobotCtrl::IntToLittleEndian(int nData,int nRetLen)
{
    QByteArray baBigEndian=QByteArray(nRetLen, '0');
    baBigEndian.append(QString::asprintf("%X",nData).toLocal8Bit());
    baBigEndian = baBigEndian.right(nRetLen);
    int nBitCount = nRetLen/2;
    QByteArray baLittleEndian;
    for(int i = 0 ; i < nBitCount ; i++)
    {
        baLittleEndian.append(baBigEndian[nRetLen-i*2-2]);
        baLittleEndian.append(baBigEndian[nRetLen-i*2-1]);
    }
    return QByteArray::fromHex(baLittleEndian);
}

//nAlarmStatus:报警类型：30H 无报警；31H 声报警;32H 光报警;33H声光报警。
bool aRobotCtrl::Alarm(int nAlarmType)
{
    QByteArray baData;
    baData.append(0xFF & nAlarmType);
    baData.append(0x39);

    ComposeMachineDataAndSend(0x79, baData);
    return true;
}

bool aRobotCtrl::DoAlarm()
{
    logInfo(QString("机器人报警"));
    Alarm(0x33);
    QTimer::singleShot(8000, this, [&](){
        Alarm(0x30);
    });

    return true;
}


bool aRobotCtrl::MoveCard()
{
    QByteArray baData;
    baData.append(0xFF & m_nCurPos);
    if(CardPos_Front == m_nMoveCardPos)
    {
        baData.append(0x31);
    }
    else if(CardPos_Mid == m_nMoveCardPos)
    {
        baData.append(0x32);
    }
    else if(CardPos_Behind == m_nMoveCardPos)
    {
        baData.append(0x33);
    }
    m_nMoveCardPos = (m_nMoveCardPos + 1) % 3;


    ComposeMachineDataAndSend(0x6B, baData);
    return true;
}

bool aRobotCtrl::UploadMachineVersion()
{
    logDebug("UploadMachineVersion");
    QByteArray baRobotData;
    baRobotData.append(0x46);

    QString sVersionInfo = QString("CCBT250303");
    baRobotData.append(sVersionInfo.toLocal8Bit().left(10));

    emit sigSendSvrData(baRobotData);
    return true;
}

bool aRobotCtrl::UploadMoveCardFinish()
{
    logDebug("UploadMoveCardFinish");
    QByteArray baRobotData;
    baRobotData.resize(3);
    baRobotData.append(0x50);
    if(m_nCurPos == 0x31||m_nCurPos == 0x32)
        baRobotData[1]=0x31;
    else
        baRobotData[1]=0x32;

    baRobotData[2]=0XFF & m_nCurPos;

    emit sigSendSvrData(baRobotData);
    return true;
}


bool aRobotCtrl::SwitchAnna(int nPos)
{
    logDebug("aRobotCtrl::SwitchAnna");
    QByteArray baData;
    if(nPos == 0)
    {
        baData.append(0xFF&m_nCurPos);
    }
    else
    {
        baData.append(0xFF&nPos);
    }
    ComposeMachineDataAndSend(0x6A, baData);
    return true;
}

bool aRobotCtrl::SendOutCard(int nPos)
{
    logDebug("aRobotCtrl::SendOutCard");
    QByteArray baData;
    baData.append(0xFF & m_nCurPos);
    ComposeMachineDataAndSend(0x64, baData);
    return true;
}

bool aRobotCtrl::RecycleBadCard(int nPos)
{
    logDebug("aRobotCtrl::RecycleBadCard");
    QByteArray baData;
    baData.append(0xFF & m_nCurPos);
    ComposeMachineDataAndSend(0x66,baData);
    return true;
}

bool aRobotCtrl::MoveInCard(int nPos)
{
    logDebug("aRobotCtrl::MoveInCard");
    QByteArray baData;
    baData.append(0xFF & m_nCurPos);
    ComposeMachineDataAndSend(0x6C, baData);
    return true;
}

int aRobotCtrl::GetCurPosition()
{
    if(m_nCurPos==0x31 || m_nCurPos==0x32)
        return 1;
    else
        return 2;
}

int aRobotCtrl::GetCurrentPos()
{
    return m_nCurPos;
}
