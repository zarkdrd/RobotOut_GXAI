
#include "arobotctrlex.h"
#include "amylog.h"


aRobotCtrlEx::aRobotCtrlEx(QObject *parent) : aRobotCtrl(parent)
{
    logInfo(QString("aRobotCtrlEx::aRobotCtrlEx"));
    memset(&m_stMachineStatus,0,sizeof(m_stMachineStatus));
}

void aRobotCtrlEx::readIniCfg()
{
    aRobotCtrl::readIniCfg();
}

void aRobotCtrlEx::handleUnitCmd(QByteArray baUnitCmd)
{
    logInfo(QString("aRobotCtrlEx::handleUnitCmd:%1").arg(GBK(baUnitCmd.toHex().toUpper())));

    unsigned char cRsctlNo=baUnitCmd[0];
    unsigned char ucCmd=baUnitCmd[1];
    if (ucCmd != 0x30 && ucCmd != 0x31 && ucCmd != 0x42)
    {
        CorrectAnswer(cRsctlNo);
    }

    logInfo(QString("aRobotCtrlEx::handleUnitCmd  --ucCmd:%1").arg(ucCmd));

    switch (ucCmd) {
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
        case 0x43:  //有卡插入信息
        {
            m_nCurPos = 0xFF & baUnitCmd[2];
            logInfo(QString("有卡插入信息:%1").arg(m_nCurPos));
            SwitchAnna(m_nCurPos);
            QByteArray baRobotData;
            baRobotData.resize(3);
            baRobotData[0]=0x44;
            if(m_nCurPos == 0x31)
                baRobotData[1]=0x31;
            else
                baRobotData[1]=0x32;
            baRobotData[2]=0XFF & m_nCurPos;
            emit sigSendSvrData(baRobotData);
            m_nMoveCardPos = CardPos_Front;
        }
        break;
        case 0x44:  //吐卡应答信息
        {
            int nStatus = 0xFF & baUnitCmd[2];
            int nPos = 0xFF & baUnitCmd[3];
            logInfo(QString("吐卡应答信息:%1").arg(nPos));
            QByteArray baRobotData;
            baRobotData.resize(3);
            baRobotData[0]=0x43;
            baRobotData[1]=0XFF & nStatus;
            baRobotData[2]=0XFF & nPos;
            emit sigSendSvrData(baRobotData);
            m_nMoveCardPos = CardPos_Front;
        }
        break;
        case 0x46:  //收卡应答信息
        {
            int nStatus = 0xFF & baUnitCmd[2];
            int nPos = 0xFF & baUnitCmd[3];
            logInfo(QString("收卡应答信息:%1").arg(nPos));
            m_nCurPos = 0x30;
            SwitchAnna(0x30);
            QByteArray baRobotData;
            baRobotData.resize(3);
            baRobotData[0]=0x49;
            baRobotData[1]=0XFF & nStatus;
            baRobotData[2]=0XFF & nPos;
            emit sigSendSvrData(baRobotData);
            m_nMoveCardPos = CardPos_Front;
        }
        break;
        case 0x48:  //伸缩应答信息
        {
            int nStatus = 0xFF & baUnitCmd[2];
            int nPos = 0xFF & baUnitCmd[3];
            int nLength = 0xFF & baUnitCmd[4];
            logInfo(QString("伸缩应答信息:%1").arg(nPos));
            QByteArray baRobotData;
            baRobotData.resize(3);
            if(nLength>0)
                baRobotData[0]=0x4D;  //伸出
            else
                baRobotData[0]=0x4E;  //缩回

            baRobotData[1]=0XFF & nStatus;
            baRobotData[2]=0XFF & nPos;
            emit sigSendSvrData(baRobotData);
        }
        break;
        case 0x49:  //缩回应答信息
        {
            int nStatus = 0xFF & baUnitCmd[2];
            int nPos = 0xFF & baUnitCmd[3];
            logInfo(QString("缩回应答信息:%1").arg(nPos));
            QByteArray baRobotData;
            baRobotData.resize(3);
            baRobotData[0]=0x4E;
            baRobotData[1]=0XFF & nStatus;
            baRobotData[2]=0XFF & nPos;
            emit sigSendSvrData(baRobotData);
        }
        break;
        case 0x50:  //卡被取走
        {
            logInfo(QString("卡被取走:%1").arg(ucCmd));
            int nPos = 0xFF & baUnitCmd[2];
            m_nCurPos = 0x30;
            SwitchAnna(0x30);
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
            int nPos = 0xFF & baUnitCmd[2];
            emit sigHandHelpKey(nPos);
        }
        break;
        case 0x57:  //
        {
            int nStatus = 0xFF & baUnitCmd[2];
            if(nStatus == 0x30)
            {
                emit sigStopWaitingPrint();
            }

        }
        break;
        default:
        aRobotCtrl::handleUnitCmd(baUnitCmd);
        break;
    }
    emit sigSendSvrData(baUnitCmd);
}

void aRobotCtrlEx::handleHeartBeatData(QByteArray baRobotData)
{
    if (baRobotData.length() < 39)
    {
        logError(GBK("handleHeartBeatData 数据长度错误， 数据长度=%1").arg(baRobotData.length()));
        return;
    }
    int nRsctlNo=0xFF & baRobotData[0];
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
        }
        m_stMachineStatus[i].nHasCardBox = 0xFF & baRobotData[i * 6 + 7];
    }
    UploadRobotStatus();

    n_lastHeartbeatData=baRobotData;
    // 记录当前时间为收到心跳的时间
    n_lastHeartbeatTime = QDateTime::currentDateTime();
}

bool aRobotCtrlEx::UploadRobotStatus()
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
    QString sCardNum = QString::fromLocal8Bit("000");
    baRobotData.append(sCardNum.toLocal8Bit().left(3));
    baRobotData.append((m_stMachineStatus[0].nCardInAntenna==1) ? 0x31 : 0x30);

    baRobotData.append(0x30);
    baRobotData.append(0x30);
    baRobotData.append(sCardNum.toLocal8Bit().left(3));
    baRobotData.append((m_stMachineStatus[1].nCardInAntenna==1) ? 0x31 : 0x30);

    baRobotData.append(0x30);
    baRobotData.append(0x30);
    baRobotData.append(sCardNum.toLocal8Bit().left(3));
    baRobotData.append((m_stMachineStatus[2].nCardInAntenna==1) ? 0x31 : 0x30);

    baRobotData.append(0x30);
    baRobotData.append(0x30);
    baRobotData.append(sCardNum.toLocal8Bit().left(3));
    baRobotData.append((m_stMachineStatus[2].nCardInAntenna==1) ? 0x31 : 0x30);

    emit sigSendSvrData(baRobotData);
    return true;
}


bool aRobotCtrlEx::MoveInCard(int nPos)
{
    logDebug("aRobotCtrlEn::MoveInCard");
    QByteArray baData;
    baData.append(0xFF & m_nCurPos);
    ComposeMachineDataAndSend(0x6C, baData);
    return true;
}


bool aRobotCtrlEx::RecycleBill()
{
    QByteArray baData;
    baData.append(0x31);
    ComposeMachineDataAndSend(0x78, baData);
    baData[0]=0x33;
    ComposeMachineDataAndSend(0x78, baData);
    return true;
}

