
#include "arobotctrlen.h"
#include "amylog.h"


aRobotCtrlEn::aRobotCtrlEn(QObject *parent) : aRobotCtrl(parent)
{
    memset(&m_stMachineStatus,0,sizeof(m_stMachineStatus));

    strcpy(m_stMachineStatus[0].sCardBoxNo,"00000001");
    strcpy(m_stMachineStatus[1].sCardBoxNo,"00000002");
    strcpy(m_stMachineStatus[2].sCardBoxNo,"00000003");
    strcpy(m_stMachineStatus[3].sCardBoxNo,"00000004");
}

void aRobotCtrlEn::readIniCfg()
{
    aRobotCtrl::readIniCfg();
}

void aRobotCtrlEn::handleUnitCmd(QByteArray baUnitCmd)
{
    logInfo(QString("aRobotCtrlEn::handleUnitCmd:%1").arg(GBK(baUnitCmd.toHex().toUpper())));

    unsigned char cRsctlNo=baUnitCmd[0];
    unsigned char ucCmd=baUnitCmd[1];
    /*if(baUnitCmd.length()<3)
    {
        logError(GBK("数据长度不正确，忽略该数据"));
        return;
    }*/
    if (ucCmd != 0x30 && ucCmd != 0x31 && ucCmd != 0x42)
    {
        CorrectAnswer(cRsctlNo);
    }
    logInfo(QString("aRobotCtrlEn::handleUnitCmd  --ucCmd:%1").arg(ucCmd));
    switch (ucCmd) {
    break;
    case 0x41:
    {
        logInfo(QString("上电信息:%1").arg(ucCmd));
        QByteArray baRobotData;
        baRobotData.resize(1);
        baRobotData[0]=0x41;
        emit sigSendSvrData(baRobotData);

        QByteArray baData;
        baData.append(0x31);
        ComposeMachineDataAndSend(0x61,baData);   //设置工作状态
    }
    break;
    case 0x42:  //状态信息
        handleHeartBeatData(baUnitCmd);
    break;
    case 0x44:  //吐出卡应答信息
    {
        logInfo(QString("吐出卡应答信息:%1").arg(ucCmd));
        int nStatus = 0xFF & baUnitCmd[2];
        int nPos = 0xFF & baUnitCmd[3];
        QByteArray baRobotData;
        baRobotData.resize(3);
        baRobotData[0]=0x43;
        if(nStatus == 0x30)
        {
            if(nPos == 0x31||nPos == 0x31)
                baRobotData[1]=0x31;
            else
                baRobotData[1]=0x32;
        }
        else
        {
            baRobotData[1]=0x33;
        }

        baRobotData[2]=0XFF & nPos;
        emit sigSendSvrData(baRobotData);
        m_nMoveCardPos = CardPos_Front;
    }
    break;
    case 0x46:  //收出卡应答信息
    {
        logInfo(QString("收卡应答信息:%1").arg(ucCmd));
        int nStatus = 0xFF & baUnitCmd[2];
        int nPos = 0xFF & baUnitCmd[3];
        QByteArray baRobotData;
        baRobotData.resize(3);
        baRobotData[0]=0x47;
        if(nStatus == 0x30)
        {
            if(nPos == 0x31||nPos == 0x31)
                baRobotData[1]=0x31;
            else
                baRobotData[1]=0x32;
        }
        else
        {
            baRobotData[1]=0x33;
        }

        baRobotData[2]=0XFF & nPos;
        emit sigSendSvrData(baRobotData);
        m_nMoveCardPos = CardPos_Front;
    }
    break;
    case 0x47:  //按键取卡信息
    {
        logInfo(QString("收到按键信息:%1").arg(ucCmd));
        m_nCurPos = 0xFF & baUnitCmd[2];
        //m_nCurPos=getChannelPos(nPos);
        int nKeyType = 0xFF & baUnitCmd[3];
        SwitchAnna(m_nCurPos);

        QByteArray baRobotData;
        baRobotData.resize(3);
        if(nKeyType == 0x32)//模拟按键
            baRobotData[0]=0x49;
        else
            baRobotData[0]=0x44;

        if(m_nCurPos == 0x31||m_nCurPos == 0x32)
            baRobotData[1]=0x31;
        else
            baRobotData[1]=0x32;

        baRobotData[2]=0XFF & m_nCurPos;
        emit sigSendSvrData(baRobotData);
    }
    break;
    case 0x4B:  //收到不具备发卡条件时按键发卡信息
    {
        logInfo(QString("收到不具备发卡条件时按键发卡信息:%1").arg(ucCmd));


    }
    break;
    case 0x50:  //卡被取走
    {
        logInfo(QString("卡被取走:%1").arg(ucCmd));
        int nPos = 0xFF & baUnitCmd[2];

        QByteArray baRobotData;
        baRobotData.resize(3);
        baRobotData[0]=0x45;
        if(nPos == 0x31||nPos == 0x32)
            baRobotData[1]=0x31;
        else
            baRobotData[1]=0x32;
        baRobotData[2]=0XFF & nPos;
        emit sigSendSvrData(baRobotData);
    }
    break;
    case 0x4A:  //求助按键消息
    {
        logInfo(QString("收到求助键信息:%1").arg(ucCmd));
        DoAlarm();
        int nPos = 0xFF & baUnitCmd[2];
        SimulatePresskey(nPos);    //车道软件按了临牌键之后，不再等取卡键消息就发卡，所以要发模拟按键
        QByteArray baRobotData;
        baRobotData.resize(2);
        baRobotData[0]=0x4A;
        if(nPos == 0x31)
            baRobotData[1]=0x31;
        else
            baRobotData[1]=0x32;
        emit sigSendSvrData(baRobotData);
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
        aRobotCtrl::handleUnitCmd(baUnitCmd);
        break;
    }
}

int aRobotCtrlEn::getChannelPos(int nPos)
{
    static int m_nLastUpChannel=0x31;

    static int m_nLastDownChannel=0x33;
    if(nPos==0x31)
    {
        if(m_nLastUpChannel==0x31)
        {
            if(m_stMachineStatus[0].nCardInAntenna != 1)
            {
                m_nLastUpChannel = 0x32;

            }
        }
        else
        {
            if(m_stMachineStatus[1].nCardInAntenna != 1)
            {
                m_nLastUpChannel = 0x31;

            }
        }
        return m_nLastUpChannel;
    }
    else if(nPos==0x33)
    {
        if(m_nLastDownChannel==0x33)
        {
            if(m_stMachineStatus[2].nCardInAntenna != 1)
            {
                m_nLastDownChannel = 0x34;

            }
        }
        else
        {
            if(m_stMachineStatus[3].nCardInAntenna != 1)
            {
                m_nLastDownChannel = 0x33;

            }
        }
        return m_nLastDownChannel;
    }
    return nPos;
}

void aRobotCtrlEn::handleHeartBeatData(QByteArray baRobotData)
{
    if (baRobotData.length() < 39)
    {
        logError(GBK("handleHeartBeatData 数据长度错误， 数据长度=%1").arg(baRobotData.length()));
        return;
    }
    int nCardNum_Low = 0;
    int nCardNum_High = 0;
    int nCardNum = 0;
    int nStatus = 0;
    for (int i = 0; i < 4; i++)
    {
        nStatus = 0xFF & baRobotData[i * 6 + 2];
        m_stMachineStatus[i].nStatus = nStatus;
        m_stMachineStatus[i].nCardInGate = 0xFF & baRobotData[i * 6 + 3];
        m_stMachineStatus[i].nCardInAntenna = 0xFF & baRobotData[i * 6 + 4];
        nCardNum_Low = 0xFF & baRobotData[i * 6 + 5];
        nCardNum_High = 0xFF & baRobotData[i * 6 + 6];
        nCardNum = (nCardNum_High << 8) | nCardNum_Low;
        if (m_stMachineStatus[i].nCardNum != nCardNum)
        {
            m_stMachineStatus[i].nCardNum = nCardNum;
            UploadCradBoxInfo();
        }
        m_stMachineStatus[i].nHasCardBox = 0xFF & baRobotData[i * 6 + 7];
    }
    UploadRobotStatus();

    n_lastHeartbeatData=baRobotData;
    // 记录当前时间为收到心跳的时间
    n_lastHeartbeatTime = QDateTime::currentDateTime();
}

bool aRobotCtrlEn::SimulatePresskey(int nPos)
{
    QByteArray baData;
    if(nPos == 0)
        baData.append(0xFF & m_nCurPos);
    else
    {
        if(nPos == 0x31)
            baData.append(0x31);
        else
            baData.append(0x33);
    }
    ComposeMachineDataAndSend(0x67, baData);
    return true;
}

bool aRobotCtrlEn::SetCardNum(int nPos,int nCount,int nMaxCount,char* sCardBox)
{
    nPos = nPos - 0x31;
    m_stMachineStatus[nPos].nCardNum = nCount;
    m_stMachineStatus[nPos].nMaxCardNum = nMaxCount;
    strncpy(m_stMachineStatus[nPos].sCardBoxNo,sCardBox,8);
    char buffer[16] = { "\0" };
    for (int i = 0; i < 4; i++)
    {

        sprintf(buffer+(i*3),"%03d",m_stMachineStatus[i].nCardNum);
    }

    ComposeMachineDataAndSend(0x72, QByteArray(buffer));
    return true;
}

bool aRobotCtrlEn::UploadRobotStatus()
{
    QByteArray baRobotData;
    baRobotData.append(0x42);
    if(m_nCurPos == 0x31 || m_nCurPos ==0x32)
    {
        baRobotData.append(0xFF & m_nCurPos);
        baRobotData.append(0x30);
    }
    else if(m_nCurPos == 0x33 || m_nCurPos ==0x34)
    {
        baRobotData.append(0x30);
        baRobotData.append(0xFF & m_nCurPos);
    }
    else
    {
        baRobotData.append(0x30);
        baRobotData.append(0x30);
    }
    baRobotData.append(0x30);
    baRobotData.append(0x30);
    QString sCardNum = QString::asprintf("%03d",m_stMachineStatus[0].nCardNum);
    logDebug(QString::fromLocal8Bit("sCardNum 1：%1").arg(sCardNum));
    baRobotData.append(sCardNum.toLocal8Bit().left(3));
    baRobotData.append((m_stMachineStatus[0].nCardInAntenna==1) ? 0x31 : 0x30);

    baRobotData.append(0x30);
    baRobotData.append(0x30);
    sCardNum = QString::asprintf("%03d",m_stMachineStatus[1].nCardNum);
    logDebug(QString::fromLocal8Bit("sCardNum 2：%1").arg(sCardNum));
    baRobotData.append(sCardNum.toLocal8Bit().left(3));
    baRobotData.append((m_stMachineStatus[1].nCardInAntenna==1) ? 0x31 : 0x30);

    baRobotData.append(0x30);
    baRobotData.append(0x30);
    sCardNum = QString::asprintf("%03d",m_stMachineStatus[2].nCardNum);
    logDebug(QString::fromLocal8Bit("sCardNum 3：%1").arg(sCardNum));
    baRobotData.append(sCardNum.toLocal8Bit().left(3));
    baRobotData.append((m_stMachineStatus[2].nCardInAntenna==1) ? 0x31 : 0x30);

    baRobotData.append(0x30);
    baRobotData.append(0x30);
    sCardNum = QString::asprintf("%03d",m_stMachineStatus[3].nCardNum);
    logDebug(QString::fromLocal8Bit("sCardNum 4：%1").arg(sCardNum));
    baRobotData.append(sCardNum.toLocal8Bit().left(3));
    baRobotData.append((m_stMachineStatus[2].nCardInAntenna==1) ? 0x31 : 0x30);

    emit sigSendSvrData(baRobotData);
    return true;
}

bool aRobotCtrlEn::UploadCradBoxInfo()
{
    logDebug("UploadCradBoxInfo");
    QByteArray baRobotData;
    baRobotData.append(0x46);

    QString sCardBoxNo = QString(QByteArray(m_stMachineStatus[0].sCardBoxNo,8));
    baRobotData.append(sCardBoxNo.toLocal8Bit().left(6));
    QString sCardNum = QString::asprintf("%03d",m_stMachineStatus[0].nCardNum);
    logDebug(QString::fromLocal8Bit("sCardNum 1：%1").arg(sCardNum));
    baRobotData.append(sCardNum.toLocal8Bit().left(3));


    sCardBoxNo = QString(QByteArray(m_stMachineStatus[1].sCardBoxNo,8));
    baRobotData.append(sCardBoxNo.toLocal8Bit().left(6));
    sCardNum = QString::asprintf("%03d",m_stMachineStatus[1].nCardNum);
    logDebug(QString::fromLocal8Bit("sCardNum 2：%1").arg(sCardNum));
    baRobotData.append(sCardNum.toLocal8Bit().left(3));


    sCardBoxNo = QString(QByteArray(m_stMachineStatus[2].sCardBoxNo,8));
    baRobotData.append(sCardBoxNo.toLocal8Bit().left(6));
    sCardNum = QString::asprintf("%03d",m_stMachineStatus[2].nCardNum);
    logDebug(QString::fromLocal8Bit("sCardNum 3：%1").arg(sCardNum));
    baRobotData.append(sCardNum.toLocal8Bit().left(3));

    sCardBoxNo = QString(QByteArray(m_stMachineStatus[3].sCardBoxNo,8));
    baRobotData.append(sCardBoxNo.toLocal8Bit().left(6));
    sCardNum = QString::asprintf("%03d",m_stMachineStatus[3].nCardNum);
    logDebug(QString::fromLocal8Bit("sCardNum 4：%1").arg(sCardNum));
    baRobotData.append(sCardNum.toLocal8Bit().left(3));

    emit sigSendSvrData(baRobotData);
    return true;
}

bool aRobotCtrlEn::CancelPresskey(int nPos)
{
    m_nCurPos = 0;
    m_nMoveCardPos = CardPos_Mid;
    MoveCard();
}
