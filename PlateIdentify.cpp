#include "PlateIdentify.h"
#include <QDebug>
#include "amylog.h"
#include <QtConcurrent>
#include <QObject>
#include "amylog.h"

PlateIdentify::PlateIdentify()
{
    runningStatus = false;
    count = false;
}

PlateIdentify::~PlateIdentify()
{
    delete myOcr;
}

bool PlateIdentify::Init()
{
    myOcr =new Ocr();
    //LOG_INIT("ArtcLog");
    logInfo(GBK("ArtcLog"));
    bool runningStatus = myOcr->Init();
    if(runningStatus == false){
        //qDebug() << "myOcr初始化失败: ";
        logError(GBK("myOcr初始化失败"));
        return false;
    }

    connect(this,&PlateIdentify::sigTriggerToAnalysis,this,&PlateIdentify::sltTriggerToAnalysis);

    return true;
}

// 创建相机分析线程的槽函数
void PlateIdentify::createCameraAnalysisThread()
{
    runningStatus = true;

    myOcr->CameraSite = urlChoose;

    // 创建QSettings对象，指定配置文件路径和格式
    QSettings settings("./RobotCfg.ini", QSettings::IniFormat);


    if(urlChoose == 0x01)
    {
        //usb = "/dev/video0";
        usb = settings.value("TmpPlate/CameraIndexUp").toString();
        logInfo(GBK("CameraIndexUp:%1").arg(usb));
    }else if(urlChoose == 0x02)
    {
        usb = settings.value("TmpPlate/CameraIndexDown").toString();
        logInfo(GBK("CameraIndexDown:%1").arg(usb));
    }
    logInfo(GBK("usb:%1").arg(usb));

    emit showVideo(urlChoose);

    QtConcurrent::run(this, &PlateIdentify::displayCamera);
    //QtConcurrent::run(this, &PlateIdentify::playCameraCV);//opencv打开
}


Mat PlateIdentify::PlateLocation(Mat Images)
{
    //判断变量重赋值
    bool flag = false;

    //用于旋转车牌
    int    imageWidth, imageHeight;            //输入图像的长和宽
    imageWidth = Images.rows;                 //获取图片的宽
    imageHeight = Images.cols;                 //获取图像的长
    Mat blueROI = Images.clone();

    cvtColor(blueROI, blueROI, CV_BGR2HSV);
    medianBlur(blueROI, blueROI, 3);

    //log_message(INFO, "中值滤波: %s", "中值滤波.jpg");
    cv::imwrite("中值滤波.jpg", blueROI);


    //将蓝色区域二值化
    inRange(blueROI, Scalar(100, 130, 50), Scalar(124, 255, 255), blueROI);

    //log_message(INFO, "二值图化: %s", "二值图化.jpg");
    cv::imwrite("二值图化.jpg", blueROI);



    Mat element1 = getStructuringElement(MORPH_RECT, Size(2, 2));
    morphologyEx(blueROI, blueROI, MORPH_OPEN, element1);

    Mat element0 = getStructuringElement(MORPH_ELLIPSE, Size(10, 10));
    morphologyEx(blueROI, blueROI, MORPH_CLOSE, element0);

    vector<vector<Point>> contours;

    findContours(blueROI, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    int cnt = contours.size();
    //log_message(INFO, "获取图片轮廓个数为: %d", cnt);
    if (cnt == 0){
        //log_message(WARN, "图中未找到车牌轮廓");
        return Images;
    }
    double area;
    double longside, temp, shortside, long2short;
    float  angle = 0;
    Rect rect;
    RotatedRect box;
    Point2f vertex[4];

    Mat image = Images.clone();
    Mat  rgbCutImg;                       //车牌裁剪图

    for (int i = 0; i < cnt; i++)
    {
        area = contourArea(contours[i]);              //获取轮廓面积
        if (area > 600 && area < 15000)     //矩形区域面积大小判断
        {
            rect = boundingRect(contours[i]);    //计算矩形边界
            box = minAreaRect(contours[i]);      //获取轮廓的矩形
            box.points(vertex);                  //获取矩形四个顶点坐标
            angle = box.angle;                   //得到车牌倾斜角度

            longside = sqrt(pow(vertex[1].x - vertex[0].x, 2) + pow(vertex[1].y - vertex[0].y, 2));
            shortside = sqrt(pow(vertex[2].x - vertex[1].x, 2) + pow(vertex[2].y - vertex[1].y, 2));
            if (shortside > longside){
                //短轴大于长轴，交换数据
                temp = longside;
                longside = shortside;
                shortside = temp;
                //log_message(INFO, "交换车牌位置");
            }else{
                angle += 90;
            }
            long2short = longside / shortside;
            if (long2short > 1.5 && long2short < 4.5)
            {
                flag = true;
                for (int i = 0; i < 4; ++i){
                    //划线框出车牌区域
                    line(image, vertex[i], vertex[((i + 1) % 4) ? (i + 1) : 0], Scalar(0, 255, 0), 1, CV_AA);
                }
                //log_message(INFO, "画出车牌位置: %s", "车牌线框图.jpg");
                cv::imwrite("车牌线框图.jpg", image);

                rgbCutImg = Images(rect);
                break;
            }
        }
    }
    //log_message(INFO, "车牌倾斜角度为: %f", angle);
    if (flag  &&  fabs(angle) > 0.8)
    {
        Mat RotractImg(imageWidth, imageHeight, CV_8UC1, Scalar(0, 0, 0));
        Point2f center = box.center;
        Mat M2 = getRotationMatrix2D(center, angle, 1);
        warpAffine(Images, RotractImg, M2, Images.size(), 1, 0, Scalar(0));
        rgbCutImg = RotractImg(rect);
        //log_message(INFO, "车牌图片: %s", "车牌图.jpg");
        cv::imwrite("车牌图.jpg", rgbCutImg);
        return  rgbCutImg;
    }
    if (flag == false) {
        //log_message(INFO, "获取车牌图片失败");
        return Images;
    }
    return rgbCutImg;
}

Mat PlateIdentify::ImagesBrightness(Mat Images)
{
    cv::imwrite("原图.jpg", Images);
    Mat new_image = Mat::zeros(Images.size(), Images.type());
    double alpha = 1.0;
    int beta = 0;
    for (int y = 0; y < Images.rows; y++) {
        for (int x = 0; x < Images.cols; x++) {
            for (int c = 0; c < Images.channels(); c++) {
                new_image.at<Vec3b>(y, x)[c] =
                    saturate_cast<uchar>(alpha*Images.at<Vec3b>(y, x)[c] + beta);
            }
        }
    }
    cv::imwrite("调亮.jpg", new_image);

    return new_image;
}

void PlateIdentify::sltTriggerToAnalysis(QImage qimage)
{
    qDebug() << "PlateIdentify::sltTriggerToAnalysis(qimage);";
    logInfo(GBK("PlateIdentify::sltTriggerToAnalysis(qimage);"));
    mutex.tryLock();
    count = true;
    srcImage = qimage;
    // 唤醒等待的线程
    cond.wakeOne();
    mutex.unlock();
}

void PlateIdentify::displayCamera()
{
    //qDebug() << "获取临牌摄像头视频流，开始进行临牌识别...";
    logInfo(GBK("获取临牌摄像头视频流，开始进行临牌识别..."));
    qDebug() << "Widget::displayCamera";
    AVFormatContext *pFormatCtx = nullptr;
    AVCodecContext *pCodecCtx = nullptr;
    AVFrame *pFrame = nullptr;
    AVFrame *pFrameRGB = nullptr;
    struct SwsContext *sws_ctx = nullptr;
    uint8_t *buffer = nullptr;
    int videoStream = -1;
    int numBytes;

    do {
        pFormatCtx = avformat_alloc_context(); // 分配格式上下文
        if (!pFormatCtx) {
            qDebug() << "Could not allocate format context";
            logInfo(GBK("Could not allocate format context"));
            break;
        }

        AVDictionary* options = NULL;
        av_dict_set(&options, "stimeout", "20000000", 0);
        av_dict_set(&options, "video_size", "640x480", 0);
        av_dict_set(&options, "framerate", "30", 0);
        av_dict_set(&options, "pixel_format", "yuyv422", 0);

        avdevice_register_all();
        //AVInputFormat *pInputFmt = av_find_input_format("v4l2"); // 使用 v4l2 格式
        AVInputFormat *pInputFmt = av_find_input_format("video4linux2");
        if (!pInputFmt) {
            std::cout << "Error: Could not find v4l2 input format" << std::endl;
            logInfo(GBK("Error: Could not find v4l2 input format"));
            break;
        }

        qDebug()<<"usb:"<<usb.toStdString().c_str();
        logInfo(GBK("usb:%1").arg(usb));
        int ret =avformat_open_input(&pFormatCtx, usb.toStdString().c_str(),pInputFmt, &options); // 打开第一个摄像头
        if (ret < 0) {
            char errorbuf[1024];
            av_strerror(ret, errorbuf, sizeof(errorbuf));
            fprintf(stderr, "Could not open input device: %s\n", errorbuf);
            logInfo(GBK("Could not open input device: %1").arg(GBK(errorbuf)));
            break;
        }


        if (avformat_find_stream_info(pFormatCtx, NULL) < 0) { // 获取流信息
            qDebug() << "Could not find stream info";
            logInfo(GBK("Could not find stream info"));
            break;
        }

        for (int i = 0; i < pFormatCtx->nb_streams; i++) {
            if (pFormatCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) { // 查找视频流
                videoStream = i;
                break;
            }
        }

        if (videoStream == -1) {
            qDebug() << "Could not find a video stream";
            logInfo(GBK("Could not find a video stream"));
            break;
        }

        AVCodecParameters *pLocalCodecParameters =  nullptr;
        pLocalCodecParameters = pFormatCtx->streams[videoStream]->codecpar; // 获取编解码器参数
        AVCodec *pCodec = avcodec_find_decoder(pLocalCodecParameters->codec_id); // 查找解码器
        if (!pCodec) {
            qDebug() << "H264 Codec not found";
            logInfo(GBK("H264 Codec not found"));
            break;
        }

        pCodecCtx = avcodec_alloc_context3(pCodec);
        if (!pCodecCtx) {
            qDebug() << "Could not allocate video codec context";
            logInfo(GBK("Could not allocate video codec context"));
            break;
        }

        if (avcodec_parameters_to_context(pCodecCtx, pLocalCodecParameters) < 0) { // 将编解码器参数复制到编解码器上下文
            qDebug() << "Could not copy the codec parameters to context";
            logInfo(GBK("Could not copy the codec parameters to context"));
            break;
        }

        if (avcodec_open2(pCodecCtx, pCodec, NULL) < 0) { // 打开编解码器
            qDebug() << "Could not open codec";
            logInfo(GBK("Could not open codec"));
            break;
        }

        pFrame = av_frame_alloc(); // 分配帧
        pFrameRGB = av_frame_alloc();
        if (!pFrameRGB) {
            qDebug() << "Could not allocate RGB frame";
            logInfo(GBK("Could not allocate RGB frame"));
            break;
        }

        QtConcurrent::run(this, &PlateIdentify::CameraAnalysis);//临牌识别图片解析线程

        numBytes = avpicture_get_size(AV_PIX_FMT_RGB24, pCodecCtx->width, pCodecCtx->height);
        buffer = (uint8_t *)av_malloc(numBytes * sizeof(uint8_t));
        avpicture_fill((AVPicture *)pFrameRGB, buffer, AV_PIX_FMT_RGB24, pCodecCtx->width, pCodecCtx->height);


        sws_ctx = sws_getContext(pCodecCtx->width, pCodecCtx->height, pCodecCtx->pix_fmt, pCodecCtx->width, pCodecCtx->height, AV_PIX_FMT_RGB24, SWS_BICUBIC, NULL, NULL, NULL); // 获取缩放上下文

        AVPacket packet;

        while (av_read_frame(pFormatCtx, &packet) >= 0) { // 读取帧
            if (packet.stream_index == videoStream) {

                if (avcodec_send_packet(pCodecCtx, &packet) == 0) { // 发送包到解码器
                    while (avcodec_receive_frame(pCodecCtx, pFrame) == 0) { // 从解码器接收帧

                        sws_scale(sws_ctx, pFrame->data, pFrame->linesize, 0, pCodecCtx->height, pFrameRGB->data, pFrameRGB->linesize);// 缩放帧

                        // 创建 QImage 对象
                        qimage = QImage(pFrameRGB->data[0], pCodecCtx->width, pCodecCtx->height, QImage::Format_RGB888);

                        // 在这里添加其他操作，例如图像处理、分析或保存
                        if(count == false){
                            emit sigTriggerToAnalysis(qimage);
                        }

                        emit updateImage(QPixmap::fromImage(qimage));

                    }
                }
            }

            av_packet_unref(&packet); // 释放包

            if(runningStatus == false){
                break;
            }
        }

    } while (false);

    if (buffer) av_free(buffer);
    if (pFrameRGB) av_free(pFrameRGB);
    if (pFrame) av_free(pFrame);
    if (pCodecCtx) avcodec_free_context(&pCodecCtx);
    if (pFormatCtx) avformat_close_input(&pFormatCtx);

    //qDebug() << "临牌识别摄像头显示线程关闭....";
    logInfo(GBK("临牌识别摄像头显示线程关闭...."));
    runningStatus = false;
    count = false;
    cond.wakeAll();
    if (!srcImage.isNull()) {
        srcImage = QImage(); // 清空srcImage
    }

    emit hideVideo();
}

void PlateIdentify::playCameraCV()
{
    logInfo(GBK("获取临牌摄像头视频流，开始进行临牌识别..."));
    qDebug() << "Widget::playCameraCV";

    qDebug() << QString::fromLocal8Bit("Widget::initVideoCamera playVideoCV");
    VideoCapture * m_pVideoCapture = new cv::VideoCapture();

    m_pVideoCapture->open(urlChoose == 0x01 ? 0:1); // 打开默认摄像头，0是设备索引号

    do{

        if (!m_pVideoCapture->isOpened())
        {
            qDebug() << QString::fromLocal8Bit("无法打开摄像头");
            logError("无法打开临牌摄像头");
            break;
        }

        QtConcurrent::run(this, &PlateIdentify::CameraAnalysis);//临牌识别图片解析线程

        while (true)
        { // 读取帧
            cv::Mat frame;
            //(*m_pVideoCapture) >> frame; // 读取新的帧
            m_pVideoCapture->read(frame);
            if (!frame.empty())
            {
                cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB); // 转换颜色空间
                qimage = QImage((const unsigned char*)(frame.data),
                                frame.cols, frame.rows,
                                static_cast<int>(frame.step),
                                QImage::Format_RGB888);

                // 在这里添加其他操作，例如图像处理、分析或保存
                if(count == false){
                    qDebug() << "emit sigTriggerToAnalysis(qimage);";
                    emit sigTriggerToAnalysis(qimage);
                }

                emit updateImage(QPixmap::fromImage(qimage));
            }

            if(runningStatus == false){
                break;
            }
        }

    }while(false);

    // 释放资源
    m_pVideoCapture->release();

    //qDebug() << "临牌识别摄像头显示线程关闭....";
    logInfo(GBK("临牌识别摄像头显示线程关闭...."));
    runningStatus = false;
    count = false;
    if (!srcImage.isNull()) {
        srcImage = QImage(); // 清空srcImage
    }

    emit hideVideo();
}




void PlateIdentify::CameraAnalysis()
{
    logInfo(GBK("创建临牌图片解析线程，开始进行临牌识别..."));

    QImage Image;
    unsigned int pictureNum = 1;

    while(runningStatus)
    {
        mutex.lock();     //加锁
        while(!count && runningStatus)
        {
            cond.wait(&mutex);
        }
        Image = srcImage;
        mutex.unlock();     //解锁

        if(!runningStatus)
        {
            logInfo(GBK("临牌识别图片解析线程关闭..."));
            return;
        }

        if (Image.height() >= Image.width()) {
            Image = Image.scaledToHeight(640);
        } else {
            Image = Image.scaledToWidth(400);
        }
        logInfo(GBK("开始保存图片"));
        Image.save("resource/images/Ocr.png");
        logInfo(GBK("完成保存图片"));
        system("sync");
        logInfo(GBK("sync"));

        if(myOcr->Detect("resource/images/", "Ocr.png")){//识别成功
            runningStatus = false;
            QThread::sleep(1);
            logInfo(GBK("临牌识别图片解析线程关闭..."));
            return;// 结束线程
        }else{//识别失败
            QThread::msleep(333);
            count = false;
        }
    }
}



// 延时函数
//void delay(int msec)
//{
//    QTime dieTime = QTime::currentTime().addMSecs(msec);
//    while( QTime::currentTime() < dieTime )
//        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
//}



