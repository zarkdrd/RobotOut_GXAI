#ifndef AMYDELLOGTHREAD_H
#define AMYDELLOGTHREAD_H
#include <QThread>

#include <QTimer>

class AMyDelLogThread : public QThread
{
    Q_OBJECT
private:
    AMyDelLogThread();

public:
    ~AMyDelLogThread();
    void run();
    static AMyDelLogThread &getInstance();

    void setDelLogInfo(QString sLogPath,QString sPrefix,int nStayDay);

public slots:
    void sltDelLogFile();

private:
    void initAtBegin();
    void deinitAtEnd();

private:
    QTimer *m_pTimer;

    int m_nStayDay;
    QString m_sLogPath;
    QString m_sPrefix;
};

#endif // AMYDELLOGTHREAD_H
