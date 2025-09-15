#ifndef AROBOTCTRL_H
#define AROBOTCTRL_H

#include <QThread>
#include <QtSerialPort/QSerialPort>
#include <QTimer>

enum E_CardPos								//卡片位置，用来控制搓卡
{
    CardPos_Mid = 0,                   //中间
    CardPos_Front = 1,                        //前面
    CardPos_Behind = 2,					   //后面
};

class aRobotCtrl : public QThread
{
    Q_OBJECT
public:
    explicit aRobotCtrl(QObject *parent = nullptr);

    void run();

    virtual void handleUnitCmd(QByteArray baUnitCmd);

    bool Alarm(int nAlarmType);
    bool DoAlarm();

    bool MoveCard();

    bool SwitchAnna(int nPos);

    bool SendOutCard(int nPos);

    bool RecycleBadCard(int nPos);

    bool MoveInCard(int nPos);

    int GetCurPosition();

    int GetCurrentPos();

protected:
    virtual void readIniCfg();

public slots:
    void sltSerialPortReadyRead();
    void sltSendSerialData(QByteArray baData);

signals:
    void sigSendSerialData(QByteArray baData);
    void sigSendSvrData(QByteArray baData);
    void sigresort(int camera , int type);
    void sigTriggerTmpPlateReg(int nCtrl,int nPos);
    void sigHandHelpKey(int nPos);
    void sigStopWaitingPrint();

private:
    void initAtBegin();
    void deinitAtEnd();

    void initSerialPort();
    void deinitSerialPort();

public:
    void handleRecvCardSerialData(const QByteArray &baRecvData);

    char getBcc(QByteArray baData);

    void ComposeMachineDataAndSend(QChar cCmd,QByteArray baData,int nRsctlNo=0);

    bool SetMachineWorkMode(bool isWorkStatus);

    bool ExpandPanelCtrl(int nExpandLen);

    bool CorrectAnswer(int nRsctlNo);  //正应答

    QByteArray IntToLittleEndian(int nData,int nRetLen);

    bool UploadMachineVersion();

    bool UploadMoveCardFinish();


private:
    QSerialPort * m_pRobotSerialPort;       //卡机串口

    QString m_sSerialPort;
    int m_nBaudRate;

    QByteArray m_baRecvData;

protected:
    int m_nCurPos;

    time_t m_lastPushTime;

    int m_nMoveCardPos;

};

#endif // AROBOTCTRL_H
