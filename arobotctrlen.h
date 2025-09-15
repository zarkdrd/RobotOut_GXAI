#ifndef AROBOTCTRLEN_H
#define AROBOTCTRLEN_H

#include <QThread>
#include "arobotctrl.h"
#include <QTimer>
#include <QDateTime>

typedef struct MachineStatusEn
{
    int nStatus;						//卡机状态：0 正常；1 故障；3非工作状态
    int nCardNum;						//卡数
    int nCardInGate;					//卡片在出入口：1；卡片不在出入口：0
    int nCardInAntenna;					//卡片在天线区：1；卡片不在天线区：0
    int nHasCardBox;					//储卡箱状态：0 无卡箱；1 有卡箱
    int nMaxCardNum;					//最大装卡数
    char sCardBoxNo[8];					//卡夹编号
} T_MachineStatusEn;


class aRobotCtrlEn : public aRobotCtrl
{
    Q_OBJECT
public:
    explicit aRobotCtrlEn(QObject *parent = nullptr);

    virtual void handleUnitCmd(QByteArray baUnitCmd);

    bool SimulatePresskey(int nPos);

    bool SetCardNum(int nPos,int nCount,int nMaxCount,char* sCardBox);

    void handleHeartBeatData(QByteArray baRobotData);

    bool UploadRobotStatus();

    bool UploadCradBoxInfo();

    int getChannelPos(int nPos);

    bool CancelPresskey(int nPos);

protected:
    virtual void readIniCfg();

private:
    //short a;
    T_MachineStatusEn m_stMachineStatus[4];  //4个通道的状态

    QDateTime n_lastHeartbeatTime;
    QByteArray n_lastHeartbeatData;
};

#endif // AROBOTCTRLEN_H
