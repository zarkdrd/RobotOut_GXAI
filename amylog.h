/*! ********************************************************
** \brief 通用写日志类
**
** 功能详细描述：封装了简单的写日志接口，在类中启动线程写日志。
** \copyright Copyright  2016，广州华工信息软件有限公司 \n
** All rights reserved
** \file ..\pub\MyLog\amylog.h/cpp
** \author Ljg
** \date 2016-05-17
**********************************************************/
/*********************************************************
** 修改记录：
** 序号	修改时间	作者 修改内容描述
**
*********************************************************/

//------------------------------------------------------------------
#ifndef AMYLOG_H
#define AMYLOG_H
//------------------------------------------------------------------
#include <QFile>
#include <QFileInfo>
#include <QThread>
#include <QList>
#include <QMap>
#include <QDateTime>
#include <QMutex>
#include <QObject>
#include <QTimer>
#include <QSharedPointer>
#include <map>

//------------------------------------------------------------------


enum LOGLEVEL
{
	LL_TRACE=0, LL_DEBUG, LL_INFO, LL_WARN, LL_ERROR,LL_FATAL,LL_NUL
};

enum LOGTYPE
{
    LL_APP=0, LL_STD, LL_MONITOR
};

#define LL_TRACE(x)			AMylog::WriteLogLevel(LL_TRACE, x)
#define LL_DEBUG(x)			AMylog::WriteLogLevel(LL_DEBUG, x)
#define LL_INFO(x)			AMylog::WriteLogLevel(LL_INFO, x)
#define LL_WARN(x)			AMylog::WriteLogLevel(LL_WARN, x)
#define LL_ERROR(x)			AMylog::WriteLogLevel(LL_ERROR, x)

//#define HG_DEBUG
#define GBK(x) QString::fromLocal8Bit(x)
#define TOGBKDATA(x) x.toLocal8Bit().data()
#define DELINSTANCE(x) if(x){delete x; x = nullptr;}
#ifndef Q_OS_WIN
#define  __stdcall
#endif
//------------------------------------------------------------------
/*!
 * \class AMylog
 * \brief 通用写日志类
 *
 * 类功能详细描述:封装了简单的写日志接口，在类中启动线程写日志。
 */
class AMylog :public QObject
{
	Q_OBJECT
public:
	typedef void (__stdcall *TYPE_WriteLogCallBack)(int loglevel,const char* msg);
	AMylog();
	AMylog(QString sFileName);
	virtual ~AMylog();

    static AMylog &getInstance();
	static void WriteLogLevel(LOGLEVEL loglevel, const char* msg );
    static void WriteLogLevel(LOGLEVEL loglevel, const QString &msg );
	static void WriteLog(const char* msg);
	static void SetPath(const char* path);
	static void SetStayDay(int stayDay);
    static void SetPrefix(const QString& prefix);
    static void SetWriteLevel(LOGLEVEL iLevel);
    static void SetWritePlace(bool isLogToFile);
	static void SetContentPrefix(const QString sContentPrefix);
	static void SetWriteLogCallBack(TYPE_WriteLogCallBack fWriteLog);

	void writeLogLevel(LOGLEVEL level, const char* msg );
    void writeLogLevel(LOGLEVEL level, const QString &msg);
    void writeLog(const char* msg);
    void log(LOGLEVEL logLevel, const char *sCPPFileName, int ilineNo, const char *msg);
    void log(LOGLEVEL logLevel, const char *sCPPFileName, int ilineNo, const char *msg, va_list ap);
    void log(LOGTYPE logType, LOGLEVEL level,const QString &key1,const QString &key2,const QString &msg);

    static QString getLogPath();

	static void WriteStdLog(LOGLEVEL level,const char* key1,const char* key2,const char* msg);
	static void WriteStdLog(LOGLEVEL level,const QString &key1,const QString &key2,const QString &msg);

    static void WriteMonitorLog(LOGLEVEL level,const char* event,const char* laneNo,const char* msg);
    static void WriteMonitorLog(LOGLEVEL level,const QString &event,const QString &laneNo,const QString &msg);

protected:
    void doWriteLogToFile();
    void writeLogToFile(const QMap<QString,QString> &qmLogMsg);
	void makeSureLogDir();
	void loadLogCfg();
    QString getFileName(const QDateTime& dt);
	static char getLogLevelChar(LOGLEVEL loglevel);

	void setPrefix(QString sPrefix);
	void setContentPrefix(const QString sContentPrefix);
	void setLogPath(QString sLogPath);
    void setWriteLevel(int iLevel);
    void setWritePlace(bool isLogToFile);

private:
	static TYPE_WriteLogCallBack m_fWriteLog;
private:
    QThread m_thread;
	int m_iWriteLevel;    
    bool m_isLogToFile;
//    bool m_isEncrypt;
    QString m_sLogPath;
    QString m_sPrefix;
	QString m_sContentPrefix;
    QMutex m_aMutex;
    QList<QMap<QString,QString> > m_qmLogMsg;
    std::map<QString, QFile> m_qmFiles;
    QMap<QString,QDateTime> m_qmOpenTime;
signals:
	void sigToWriteLog();
private slots:
	void sltOnWriteLog();
    void sltInit();
    void sltDeinit();
};
class ALoger
{
public:
    ALoger(LOGLEVEL loglevel);
    ~ALoger();
    void pushLog(const QString& str);
private:
    LOGLEVEL m_LogLevel;
    QString m_strMsg;
};
extern  QSharedPointer<ALoger> operator <<(QSharedPointer<ALoger> log,const QString& str);
extern  QSharedPointer<ALoger> operator <<(QSharedPointer<ALoger> log,const QByteArray& str);
extern  QSharedPointer<ALoger> operator <<(QSharedPointer<ALoger> log,const char* str);
extern  QSharedPointer<ALoger> operator <<(QSharedPointer<ALoger> log,int value);
extern  QSharedPointer<ALoger> operator <<(QSharedPointer<ALoger> log,const QVariantMap& mapData);
extern  QSharedPointer<ALoger> operator <<(QSharedPointer<ALoger> log,const QMap<QString, QString>&mapData);
extern  QSharedPointer<ALoger> logTrace();
extern  QSharedPointer<ALoger> logDebug();
extern  QSharedPointer<ALoger> logInfo();
extern  QSharedPointer<ALoger> logWarn();
extern  QSharedPointer<ALoger> logError();
//------------------------------------------------------------------
extern void logTrace(const QString &msg);
extern void logTrace(const char* msg,...);
extern void logDebug(const QString &msg);
extern void logDebug(const char* msg,...);
extern void logInfo(const QString &msg);
extern void logInfo(const char* msg,...);
extern void logWarn(const QString &msg);
extern void logWarn(const char* msg,...);
extern void logError(const QString &msg);
extern void logError(const char* msg,...);
extern void outputMessage(QtMsgType type, const QMessageLogContext &context, const QString &msg);
extern void myConsoleOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg);
extern void __stdcall writeLogCallBack(int loglevel, const char* msg);
//------------------------------------------------------------------
#endif // AMYLOG_H
