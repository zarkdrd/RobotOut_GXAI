/*************************************************************************
    > File Name: include/PlateIdentify.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-12-14
 ************************************************************************/

#ifndef _INCLUDE_PLATEIDENTIFY_H_
#define _INCLUDE_PLATEIDENTIFY_H_

#include "Ocr.h"
#include <signal.h>
#include <opencv2/opencv.hpp>
#include <opencv2/video/video.hpp>
#include <opencv2/imgproc/types_c.h>
#include <opencv2/imgproc/imgproc_c.h>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/highgui/highgui.hpp>

#include <QWaitCondition>
#include <QMutex>
#include <QWidget>

// 调用FFmpeg的头文件
extern "C"{
#include <libavdevice/avdevice.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
#include <libavutil/imgutils.h>
#include <libavutil/time.h>
}

//前向声明 ASvrHandler 类
//class ASvrHandler;

using namespace cv;
using namespace std;


class PlateIdentify : public QObject{
    Q_OBJECT
public:
    PlateIdentify();
    ~PlateIdentify();
    bool Init();
    Mat PlateLocation(Mat Images);
    Mat ImagesBrightness(Mat Images);

    bool runningStatus;

    void createCameraAnalysisThread();
    void displayCamera();
    void playCameraCV();//opencv打开摄像头

    void CameraAnalysis();

signals:
    void sendTempPlate(QByteArray baData);
    void sigTriggerToAnalysis(QImage qimage);

    void updateImage(QPixmap);
    void showVideo(int nPos);
    void hideVideo();
public slots:
    void sltTriggerToAnalysis(QImage qimage);

public:
    //Mat srcImage;
    QImage srcImage;
    string Plate;
    Ocr *myOcr;
    int urlChoose;
    bool count;

    QString usb;
private:
    QWaitCondition cond;
    QMutex mutex;

    QImage qimage;
    //QWaitCondition condition;

};

#endif //_INCLUDE_PLATEIDENTIFY_H_
