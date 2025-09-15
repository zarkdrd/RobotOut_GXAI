#ifndef AROBOTCTRLEX_H
#define AROBOTCTRLEX_H

#include <QThread>
#include "arobotctrl.h"
#include <QTimer>
#include <QDateTime>

typedef struct MachineStatusEx
{
    int nStatus;						//卡机状态：0 正常；1 故障；3非工作状态
    int nCardNum;						//卡数
    int nCardInGate;					//卡片在出入口：1；卡片不在出入口：0
    int nCardInAntenna;					//卡片在天线区：1；卡片不在天线区：0
    int nHasCardBox;					//储卡箱状态：0 无卡箱；1 有卡箱
} T_MachineStatusEx;

class aRobotCtrlEx : public aRobotCtrl
{
    Q_OBJECT
public:
    explicit aRobotCtrlEx(QObject *parent = nullptr);

    virtual void handleUnitCmd(QByteArray baUnitCmd);

    void handleHeartBeatData(QByteArray baRobotData);

    bool UploadRobotStatus();

    bool MoveInCard(int nPos);

    bool RecycleBill();

protected:
    virtual void readIniCfg();




private:
    QDateTime n_lastHeartbeatTime;
    QByteArray n_lastHeartbeatData;
    T_MachineStatusEx m_stMachineStatus[4];  //4个通道的状态

};

#endif // AROBOTCTRLEN_H
