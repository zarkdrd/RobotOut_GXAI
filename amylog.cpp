#include "amylog.h"

#include <QDir>
#include <QDebug>
#include <QMutexLocker>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include "amydellogthread.h"
//------------------------------------------------------------------
unsigned char DesKey1[8]={0x10,0x03,0xfa,0xdd,0xfe,0xbc,0x55,0x7f};
//const int LOG_BUF_SIZE=10240;
AMylog::TYPE_WriteLogCallBack AMylog::m_fWriteLog = nullptr;

AMylog::AMylog():
    QObject(nullptr),
    m_iWriteLevel(0),
    m_isLogToFile(false),
    m_sLogPath(QCoreApplication::applicationDirPath()+"/log/"),
    m_aMutex(QMutex::Recursive)
{
    m_thread.setObjectName("AMylogThread");


	makeSureLogDir();

    connect(&m_thread, &QThread::started, this, &AMylog::sltInit);
    connect(&m_thread, &QThread::finished, this, &AMylog::sltDeinit);

    moveToThread(&m_thread);
    connect(this,SIGNAL(sigToWriteLog()),this,SLOT(sltOnWriteLog()), Qt::QueuedConnection);    
    m_thread.start();
}
//------------------------------------------------------------------
AMylog::~AMylog()
{
	m_thread.quit();
	m_thread.wait();

	doWriteLogToFile();
    for(auto& pair:m_qmFiles)
        pair.second.close();

}
//------------------------------------------------------------------
AMylog & AMylog::getInstance()
{
    static AMylog instance;
    return instance;
}

//------------------------------------------------------------------
char AMylog::getLogLevelChar(LOGLEVEL loglevel)
{
    char c = ' ';
	switch (loglevel)
	{
	case LL_TRACE:
		c = 'T';
		break;
	case LL_DEBUG:
		c = 'D';
		break;
	case LL_INFO:
		c = 'I';
		break;
	case LL_WARN:
		c = 'W';
		break;
	case LL_ERROR:
		c = 'E';
		break;
	case LL_FATAL:
		c = 'F';
		break;
	case LL_NUL:
		c = ' ';
	}

	return c;
}
//------------------------------------------------------------------
void AMylog::setPrefix(QString sPrefix)
{
	m_sPrefix = sPrefix;
}

void AMylog::setContentPrefix(const QString sContentPrefix)
{
	m_sContentPrefix = sContentPrefix;
}
//------------------------------------------------------------------
void AMylog::setLogPath(QString sLogPath)
{
	m_sLogPath = sLogPath;
	if(m_sLogPath.endsWith("/")==false || m_sLogPath.endsWith("\\"))
		m_sLogPath += "/";

	makeSureLogDir();
}
//------------------------------------------------------------------
void AMylog::setWriteLevel(int iLevel)
{
    m_iWriteLevel = iLevel;
}
//------------------------------------------------------------------
void AMylog::setWritePlace(bool isLogToFile)
{
    m_isLogToFile = isLogToFile;
}
//------------------------------------------------------------------
void AMylog::sltOnWriteLog()
{
    doWriteLogToFile();
}

void AMylog::sltInit()
{

}

void AMylog::sltDeinit()
{

}
//------------------------------------------------------------------
void AMylog::doWriteLogToFile()
{
	QList<QMap<QString,QString> > qmLogMsg;
	{
        QMutexLocker locker(&m_aMutex);
        qmLogMsg.swap(m_qmLogMsg);
    }
    for(const auto& MapLogMsg:qmLogMsg)
	{
        writeLogToFile(MapLogMsg);
	}
}
//------------------------------------------------------------------
void AMylog::writeLogToFile(const QMap<QString,QString> &qmLogMsg)
{
    QString sFileName = m_sLogPath;    
    QDateTime dtNow = QDateTime::fromString(qmLogMsg["LogTime"],"yyyy-MM-dd hh:mm:ss.zzz");
    if(!m_sPrefix.isEmpty())
        sFileName = sFileName + m_sPrefix + "_" + dtNow.toString("yyyy-MM-dd") + ".log";
    else
        sFileName = sFileName + "Log_" + dtNow.toString("yyyy-MM-dd") + ".log";

    QString sLogMsg = dtNow.toString("hh:mm:ss.zzz");
    sLogMsg += QString(" [%1]").arg(qmLogMsg["LogLevel"]);
    QString sThreadName = QThread::currentThread()->objectName();
    if(sThreadName.isEmpty()) {
        sThreadName = QString("0x%1").arg(reinterpret_cast<ulong>(QThread::currentThreadId()),8,16,QLatin1Char('0'));
    }
    sLogMsg += QString("[%1] ").arg(qmLogMsg["TInfo"]);
    sLogMsg += qmLogMsg["LogContent"]+"\r\n";

    QFile &qfLog = m_qmFiles[sFileName];
    if(qfLog.fileName().isEmpty())
    {
        qfLog.setFileName(sFileName);
    }
	if(!qfLog.open(QIODevice::Append|QIODevice::Unbuffered))
        return;
    qfLog.write(sLogMsg.toLocal8Bit().data(),sLogMsg.toLocal8Bit().length());

	qfLog.close();
}
//------------------------------------------------------------------
void AMylog::makeSureLogDir()
{
	QDir dir(m_sLogPath);
	if(dir.exists()==false)
	{
		QDir dircur;
		dircur.mkpath(m_sLogPath);
	}
}

//------------------------------------------------------------------
QString AMylog::getLogPath()
{
	return getInstance().m_sLogPath;
}
//------------------------------------------------------------------
void AMylog::WriteStdLog(LOGLEVEL level, const char *key1, const char *key2, const char *msg)
{
    getInstance().log(LL_STD, level, key1, GBK(key2), GBK(msg));
}
//------------------------------------------------------------------
void AMylog::WriteStdLog(LOGLEVEL level, const QString &key1, const QString &key2, const QString &msg)
{
    getInstance().log(LL_STD, level, key1, key2, msg);
}

void AMylog::WriteMonitorLog(LOGLEVEL level, const char *event, const char *laneNo, const char *msg)
{
    getInstance().log(LL_MONITOR, level, event, laneNo, GBK(msg));
}

void AMylog::WriteMonitorLog(LOGLEVEL level, const QString &event, const QString &laneNo, const QString &msg)
{
    getInstance().log(LL_MONITOR, level, event, laneNo, msg);
}
//------------------------------------------------------------------
void AMylog::log(LOGLEVEL logLevel, const char * sCPPFileName, int ilineNo, const char *msg)
{
    Q_UNUSED(sCPPFileName)
    Q_UNUSED(ilineNo)
    if(logLevel < m_iWriteLevel)
        return;
    QMap<QString,QString> stLogMsg;
    stLogMsg["LogType"] = "0";//自定义日志
    stLogMsg["PInfo"] = QCoreApplication::applicationName();
    if(stLogMsg["PInfo"].endsWith(".exe"))
        stLogMsg["PInfo"] = stLogMsg["PInfo"].left(stLogMsg["PInfo"].length()-4);
    QString sThreadName = QThread::currentThread()->objectName();
    if(sThreadName.isEmpty()) {
        sThreadName = QString("0x%1").arg(reinterpret_cast<ulong>(QThread::currentThreadId()),8,16,QLatin1Char('0'));
    }
    stLogMsg["TInfo"] = sThreadName;
    stLogMsg["Prefix"] = m_sPrefix;
    QDateTime dtNow = QDateTime::currentDateTime();
    stLogMsg["LogTime"] = dtNow.toString("yyyy-MM-dd hh:mm:ss.zzz");
    stLogMsg["LogLevel"] = getLogLevelChar(logLevel);
    stLogMsg["Keyword1"] = "";
    stLogMsg["Keyword2"] = "";
    QString sMsgTmp = GBK(msg);
    stLogMsg["LogContent"] = sMsgTmp;

    QMutexLocker locker(&m_aMutex);
    m_qmLogMsg.push_back(stLogMsg);

    emit sigToWriteLog();
}

void AMylog::log(LOGLEVEL logLevel, const char * sCPPFileName, int ilineNo, const char *msg, va_list ap)
{
	Q_UNUSED(sCPPFileName)
	Q_UNUSED(ilineNo)
    if(logLevel < m_iWriteLevel)
        return;
	QMap<QString,QString> stLogMsg;
	stLogMsg["LogType"] = "0";//自定义日志
	stLogMsg["PInfo"] = QCoreApplication::applicationName();
	if(stLogMsg["PInfo"].endsWith(".exe"))
		stLogMsg["PInfo"] = stLogMsg["PInfo"].left(stLogMsg["PInfo"].length()-4);
    QString sThreadName = QThread::currentThread()->objectName();
    if(sThreadName.isEmpty()) {
        sThreadName = QString("0x%1").arg(reinterpret_cast<ulong>(QThread::currentThreadId()),8,16,QLatin1Char('0'));
    }
	stLogMsg["TInfo"] = sThreadName;
    stLogMsg["Prefix"] = m_sPrefix;
    QDateTime dtNow = QDateTime::currentDateTime();
    stLogMsg["LogTime"] = dtNow.toString("yyyy-MM-dd hh:mm:ss.zzz");
	stLogMsg["LogLevel"] = getLogLevelChar(logLevel);
	stLogMsg["Keyword1"] = "";
	stLogMsg["Keyword2"] = "";
	QString sMsgTmp = GBK(msg);
    stLogMsg["LogContent"] = QString::vasprintf(sMsgTmp.toUtf8().data(),ap);

	QMutexLocker locker(&m_aMutex);
	m_qmLogMsg.push_back(stLogMsg);

    emit sigToWriteLog();
}
//------------------------------------------------------------------
void AMylog::log(LOGTYPE logType, LOGLEVEL level, const QString &key1, const QString &key2, const QString &msg)
{
    if(level < m_iWriteLevel)
        return;
    QMap<QString,QString> stLogMsg;
    stLogMsg["LogType"] = QString::number(logType);//自定义日志
    stLogMsg["PInfo"] = QCoreApplication::applicationName();
    if(stLogMsg["PInfo"].endsWith(".exe"))
        stLogMsg["PInfo"] = stLogMsg["PInfo"].left(stLogMsg["PInfo"].length()-4);
    QString sThreadName = QThread::currentThread()->objectName();
    if(sThreadName.isEmpty()) {
        sThreadName = QString("0x%1").arg(reinterpret_cast<ulong>(QThread::currentThreadId()),8,16,QLatin1Char('0'));
    }
    stLogMsg["TInfo"] = sThreadName;
    stLogMsg["Prefix"] = m_sPrefix;
    QDateTime dtNow = QDateTime::currentDateTime();
    stLogMsg["LogTime"] = dtNow.toString("yyyy-MM-dd hh:mm:ss.zzz");
    stLogMsg["LogLevel"] = getLogLevelChar(level);
    stLogMsg["Keyword1"] = key1;
    stLogMsg["Keyword2"] = key2;
    stLogMsg["LogContent"] = msg;
    QMutexLocker locker(&m_aMutex);
    m_qmLogMsg.push_back(stLogMsg);

    emit sigToWriteLog();
}
//------------------------------------------------------------------
void AMylog::WriteLogLevel(LOGLEVEL loglevel, const char* msg )
{
	if(nullptr != m_fWriteLog)
	{
		m_fWriteLog(static_cast<int>(loglevel),msg);
		return;
	}
	switch (loglevel) {
	case LL_TRACE:
		AMylog::getInstance().log(LL_TRACE, __FILE__, __LINE__, msg);
		break;
	case LL_DEBUG:
		AMylog::getInstance().log(LL_DEBUG, __FILE__, __LINE__, msg);
		break;
	case LL_INFO:
		AMylog::getInstance().log(LL_INFO, __FILE__, __LINE__, msg);
		break;
	case LL_WARN:
		AMylog::getInstance().log(LL_WARN, __FILE__, __LINE__, msg);
		break;
	case LL_ERROR:
		AMylog::getInstance().log(LL_ERROR, __FILE__, __LINE__, msg);
		break;
	case LL_NUL:
        break;
    default:
        break;
    }
}
//------------------------------------------------------------------
void AMylog::WriteLogLevel(LOGLEVEL loglevel, const QString &msg)
{
	if(nullptr != m_fWriteLog)
	{
		m_fWriteLog(static_cast<int>(loglevel),msg.toLocal8Bit().data());
		return;
	}
    AMylog::getInstance().log(LL_APP, loglevel, QString(""), QString(""), msg);
}
//------------------------------------------------------------------
void AMylog::WriteLog(const char* msg)
{
	AMylog::getInstance().log(LL_NUL, __FILE__, __LINE__, msg);
}
//------------------------------------------------------------------
void AMylog::writeLogLevel(LOGLEVEL loglevel,const char* msg )
{

	switch (loglevel) {
	case LL_TRACE:
		log(LL_TRACE, __FILE__, __LINE__, msg);
		break;
	case LL_DEBUG:
		log(LL_DEBUG, __FILE__, __LINE__, msg);
		break;
	case LL_INFO:
		log(LL_INFO, __FILE__, __LINE__, msg);
		break;
	case LL_WARN:
		log(LL_WARN, __FILE__, __LINE__, msg);
		break;
	case LL_ERROR:
		log(LL_ERROR, __FILE__, __LINE__, msg);
		break;
	case LL_NUL:
        break;
    default:
        break;
    }
}
//------------------------------------------------------------------
void AMylog::writeLogLevel(LOGLEVEL level, const QString &msg)
{

    if(level>=LL_TRACE && level<LL_NUL)
        log(LL_APP, level, QString(""), QString(""), msg);
}
//------------------------------------------------------------------
void AMylog::SetPath(const char *path)
{
	AMylog::getInstance().setLogPath(path);
}
//------------------------------------------------------------------
void AMylog::SetStayDay(int nStayDay)
{
    QString sLogPath = getLogPath();
    AMyDelLogThread::getInstance().setDelLogInfo(sLogPath,getInstance().m_sPrefix,nStayDay);
    AMyDelLogThread::getInstance().start();
}
//------------------------------------------------------------------
void AMylog::SetPrefix(const QString& prefix)
{
	AMylog::getInstance().setPrefix(prefix);
}
//------------------------------------------------------------------
void AMylog::SetWriteLevel(LOGLEVEL iLevel)
{
    AMylog::getInstance().setWriteLevel(iLevel);
}
//------------------------------------------------------------------
void AMylog::SetWritePlace(bool isWriteToFile)
{
	AMylog::getInstance().setWritePlace(isWriteToFile);
}

void AMylog::SetContentPrefix(const QString sContentPrefix)
{
	AMylog::getInstance().setContentPrefix(sContentPrefix);
}

void AMylog::SetWriteLogCallBack(AMylog::TYPE_WriteLogCallBack fWriteLog)
{
	m_fWriteLog = fWriteLog;
}
//------------------------------------------------------------------
void AMylog::writeLog(const char* msg)
{
    log(LL_NUL, __FILE__, __LINE__, msg);
}
//------------------------------------------------------------------
//------------------------------------------------------------------
 ALoger::ALoger(LOGLEVEL loglevel)
 {
     m_LogLevel=loglevel;
 }
 ALoger::~ALoger()
 {
     AMylog::getInstance().writeLogLevel(m_LogLevel,m_strMsg.toLocal8Bit().data());
 }
 void ALoger::pushLog(const QString& str)
 {
     if(m_strMsg.isEmpty())
        m_strMsg += str;
     else
        m_strMsg +=(" "+str);
 }

 QSharedPointer<ALoger> operator <<(QSharedPointer<ALoger> log,const QString& str)
 {
     log->pushLog(str);
     return log;
 }

 QSharedPointer<ALoger> operator <<(QSharedPointer<ALoger> log,const QByteArray& str)
 {
     log->pushLog(str);
     return log;
 }

 QSharedPointer<ALoger> operator <<(QSharedPointer<ALoger> log,const char* str)
 {
     log->pushLog(QString::fromLocal8Bit(str));
     return log;
 }
 QSharedPointer<ALoger> operator <<(QSharedPointer<ALoger> log,int value)
 {
     log->pushLog(QString::number(value));
     return log;
 }

 QSharedPointer<ALoger> operator <<(QSharedPointer<ALoger> log, const QVariantMap &mapData)
 {
     QString sMsg;
     for(auto it=mapData.cbegin();it!=mapData.cend();++it)
     {
         if(sMsg.length()>0) sMsg += ",";
         sMsg += it.key() + "=" + it.value().toString();
     }
     log->pushLog(sMsg);
     return log;
 }

 QSharedPointer<ALoger> operator <<(QSharedPointer<ALoger> log, const QMap<QString, QString>&mapData)
 {
     QString sMsg;
     for(auto it=mapData.cbegin();it!=mapData.cend();++it)
     {
         if(sMsg.length()>0) sMsg += ",";
         sMsg += it.key() + "=" + it.value();
     }
     log->pushLog(sMsg);
     return log;
 }

 QSharedPointer<ALoger> logTrace()
 {
     return QSharedPointer<ALoger>(new ALoger(LL_TRACE));
 }

 QSharedPointer<ALoger> logDebug()
 {
     return QSharedPointer<ALoger>(new ALoger(LL_DEBUG));
 }

 QSharedPointer<ALoger> logInfo()
 {
     return QSharedPointer<ALoger>(new ALoger(LL_INFO));
 }

 QSharedPointer<ALoger> logWarn()
 {
     return QSharedPointer<ALoger>(new ALoger(LL_INFO));
 }

 QSharedPointer<ALoger> logError()
 {
     return QSharedPointer<ALoger>(new ALoger(LL_ERROR));
 }
//------------------------------------------------------------------
//以下为全局log函数
//------------------------------------------------------------------
void logDebug(const QString &msg)
{
    AMylog::WriteLogLevel(LL_DEBUG,msg);
#ifdef HG_DEBUG
    qDebug()<<msg.toUtf8().data()<<"\n";
#endif
}


void logDebug(const char *msg,...)
{
	va_list ap;
	va_start(ap,msg);
	QString sMsgTmp = GBK(msg);
	QString sLogMsg = QString::vasprintf(sMsgTmp.toUtf8().data(),ap);
	va_end(ap);

	logDebug(sLogMsg);
}


void logInfo(const QString &msg)
{
    AMylog::WriteLogLevel(LL_INFO,msg);
#ifdef HG_DEBUG
#ifdef GDB
    qDebug()<<msg.toStdWString().c_str()<<"\n";
#else
    qDebug()<<msg.toUtf8().data()<<"\n";
#endif
#endif

}


void logInfo(const char *msg,...)
{
	va_list ap;
	va_start(ap,msg);
	QString sMsgTmp = GBK(msg);
	QString sLogMsg = QString::vasprintf(sMsgTmp.toUtf8().data(),ap);
	va_end(ap);

	logInfo(sLogMsg);
}


void logWarn(const QString &msg)
{
    AMylog::WriteLogLevel(LL_WARN,msg);
#ifdef HG_DEBUG
    qDebug()<<msg.toUtf8().data()<<"\n";
#endif
}


void logWarn(const char *msg,...)
{
	va_list ap;
	va_start(ap,msg);
	QString sMsgTmp = GBK(msg);
	QString sLogMsg = QString::vasprintf(sMsgTmp.toUtf8().data(),ap);
	va_end(ap);

	logWarn(sLogMsg);
}

void logError(const QString &msg)
{
    AMylog::WriteLogLevel(LL_ERROR,msg);
#ifdef HG_DEBUG
    qDebug()<<msg.toUtf8().data()<<"\n";
#endif
}


void logError(const char *msg,...)
{
    va_list ap;
    va_start(ap,msg);
	QString sMsgTmp = GBK(msg);
	QString sLogMsg = QString::vasprintf(sMsgTmp.toUtf8().data(),ap);
    va_end(ap);

	logError(sLogMsg);
}
void outputMessage(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
	Q_UNUSED(context)

	switch(type)
	{
	case QtDebugMsg:
        LL_DEBUG(msg);
		break;
	case QtInfoMsg:
		LL_INFO(msg);
		break;
	case QtWarningMsg:
        LL_WARN(msg);
		break;
	case QtCriticalMsg:
	case QtFatalMsg:
        LL_ERROR(msg);
		break;
	default:
        LL_TRACE(msg);
		break;
	}
}

void myConsoleOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
	Q_UNUSED(type)
	Q_UNUSED(context)

	static QMutex mutex;
	QMutexLocker locker(&mutex);

	fprintf(stderr,"%s\r\n", msg.toLocal8Bit().data());

	LL_DEBUG(msg.toLocal8Bit().data());
}
//------------------------------------------------------------------

void logTrace(const QString &msg)
{
	AMylog::WriteLogLevel(LL_TRACE,msg);
#ifdef HG_DEBUG
	qDebug()<<msg.toUtf8().data()<<"\n";
#endif
}

void logTrace(const char *msg,...)
{
	va_list ap;
	va_start(ap,msg);
	QString sMsgTmp = GBK(msg);
	QString sLogMsg = QString::vasprintf(sMsgTmp.toUtf8().data(),ap);
	va_end(ap);

	logTrace(sLogMsg);
}


void writeLogCallBack(int loglevel, const char *msg)
{
	LOGLEVEL level = LL_DEBUG;
	switch (loglevel)
	{
		case LL_TRACE:
		{
			level = LL_TRACE;
		}
		break;
		case LL_DEBUG:
		{
			level = LL_DEBUG;
		}
		break;
		case LL_INFO:
		{
			level = LL_INFO;
		}
		break;
		case LL_WARN:
		{
			level = LL_WARN;
		}
		break;
		case LL_ERROR:
		{
			level = LL_ERROR;
		}
		break;
		case LL_FATAL:
		{
			level = LL_FATAL;
		}
		break;
		case LL_NUL:
		{
			level = LL_NUL;
		}
		break;
		default:
		break;
	}
	AMylog::WriteLogLevel(level,msg);
}
