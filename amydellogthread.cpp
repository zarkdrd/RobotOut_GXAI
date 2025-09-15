#include "amydellogthread.h"
#include <QDir>
#include <QDate>


AMyDelLogThread::AMyDelLogThread()
{

}

AMyDelLogThread::~AMyDelLogThread()
{

}

//------------------------------------------------------------------
AMyDelLogThread & AMyDelLogThread::getInstance()
{
    static AMyDelLogThread instance;
    return instance;
}

void AMyDelLogThread::initAtBegin()
{
    m_pTimer = new QTimer(this);
    //m_pTimer->setInterval(3600000);
    m_pTimer->setInterval(1000);
    connect(m_pTimer,SIGNAL(timeout()),this,SLOT(sltDelLogFile()));
    m_pTimer->start();
}

void AMyDelLogThread::deinitAtEnd()
{

}

void AMyDelLogThread::run()
{
    this->setObjectName(QString::fromLocal8Bit("AMyDelLogThread"));
    initAtBegin();
    exec();
    deinitAtEnd();
}

void AMyDelLogThread::setDelLogInfo(QString sLogPath,QString sPrefix,int nStayDay)
{
    m_sLogPath = sLogPath;
    m_nStayDay = nStayDay;
    m_sPrefix = sPrefix;
    moveToThread(this);
}

void AMyDelLogThread::sltDelLogFile()
{
    QDir dir(m_sLogPath);

    // 过滤器，这里设置为所有文件
    dir.setFilter(QDir::Files | QDir::NoDotAndDotDot);

    // 以文件名的字母顺序排序
    dir.setSorting(QDir::Name);
    QDate dtTmp = QDate::currentDate();

    foreach (QFileInfo fileInfo, dir.entryInfoList())
    {
        QString sFileName = fileInfo.fileName();
        int nBeginPos = sFileName.indexOf('_');
        int nEndPos = sFileName.indexOf('.');
        if(nEndPos<0 || nBeginPos<0)
            continue;
        QString sFileDate = sFileName.mid(nBeginPos+1,nEndPos-nBeginPos-1);
        QDate dtFileDate = QDate::fromString(sFileDate ,"yyyy-MM-dd");
        if(dtFileDate.daysTo(dtTmp)>m_nStayDay)
        {
            fileInfo.dir().remove(fileInfo.fileName());
        }

    }
}
