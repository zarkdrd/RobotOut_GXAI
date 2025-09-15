/*************************************************************************
    > File Name: src/Ocr.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-12-14
 ************************************************************************/
#include <regex>
#include <QtCore>
#include <QDebug>
#include <QTextCodec>
#include "Ocr.h"
#include "amylog.h"


QByteArray UTF82GBK(QByteArray inStr)
{
    QTextCodec *gbk = QTextCodec::codecForName("GBK");
    QTextCodec *utf8 = QTextCodec::codecForName("UTF-8");

    char *p = inStr.data();
    QString str = utf8->toUnicode(p);

    QByteArray gbk_bytes=gbk->fromUnicode(str);
    return gbk_bytes;
}

Ocr::Ocr()
{
    handle = NULL;
}

Ocr::~Ocr()
{
    Exit();
}

bool Ocr::Init()
{
    Exit();
    try{
        int THREAD_NUM = 3;
        handle = OcrInit(DET_MODEL, CLS_MODEL, REC_MODEL, KEY_FILE, THREAD_NUM);
        if(handle != NULL){
            //log_message(INFO, "加载字形识别模型成功");
            PlateProvinceInit();
            return true;
        }
    }catch (const std::exception&){}

    //log_message(ERROR, "加载字形识别模型失败");
    return false;
}


void Ocr::PlateNumCharInit()
{
    int i = 0;
    PlateNumChar[i++] = '0';
    PlateNumChar[i++] = '1';
    PlateNumChar[i++] = '2';
    PlateNumChar[i++] = '3';
    PlateNumChar[i++] = '4';
    PlateNumChar[i++] = '5';
    PlateNumChar[i++] = '6';
    PlateNumChar[i++] = '7';
    PlateNumChar[i++] = '8';
    PlateNumChar[i++] = '9';
    PlateNumChar[i++] = 'A';
    PlateNumChar[i++] = 'B';
    PlateNumChar[i++] = 'C';
    PlateNumChar[i++] = 'D';
    PlateNumChar[i++] = 'E';
    PlateNumChar[i++] = 'F';
    PlateNumChar[i++] = 'G';
    PlateNumChar[i++] = 'H';
    PlateNumChar[i++] = 'J';
    PlateNumChar[i++] = 'K';
    PlateNumChar[i++] = 'L';
    PlateNumChar[i++] = 'M';
    PlateNumChar[i++] = 'N';
    PlateNumChar[i++] = 'P';
    PlateNumChar[i++] = 'Q';
    PlateNumChar[i++] = 'R';
    PlateNumChar[i++] = 'S';
    PlateNumChar[i++] = 'T';
    PlateNumChar[i++] = 'U';
    PlateNumChar[i++] = 'V';
    PlateNumChar[i++] = 'W';
    PlateNumChar[i++] = 'X';
    PlateNumChar[i++] = 'Y';
    PlateNumChar[i++] = 'Z';
}
void Ocr::PlateProvinceInit()
{
    int i = 0;
    PlateProvince[i++] = "京";
    PlateProvince[i++] = "沪";
    PlateProvince[i++] = "津";
    PlateProvince[i++] = "渝";
    PlateProvince[i++] = "鲁";
    PlateProvince[i++] = "冀";
    PlateProvince[i++] = "晋";
    PlateProvince[i++] = "蒙";
    PlateProvince[i++] = "辽";
    PlateProvince[i++] = "吉";
    PlateProvince[i++] = "黑";
    PlateProvince[i++] = "苏";
    PlateProvince[i++] = "浙";
    PlateProvince[i++] = "皖";
    PlateProvince[i++] = "闽";
    PlateProvince[i++] = "赣";
    PlateProvince[i++] = "豫";
    PlateProvince[i++] = "湘";
    PlateProvince[i++] = "鄂";
    PlateProvince[i++] = "粤";
    PlateProvince[i++] = "桂";
    PlateProvince[i++] = "琼";
    PlateProvince[i++] = "川";
    PlateProvince[i++] = "贵";
    PlateProvince[i++] = "云";
    PlateProvince[i++] = "藏";
    PlateProvince[i++] = "陕";
    PlateProvince[i++] = "甘";
    PlateProvince[i++] = "青";
    PlateProvince[i++] = "宁";
    PlateProvince[i++] = "新";
    PlateProvince[i++] = "港";
    PlateProvince[i++] = "澳";
    PlateProvince[i++] = "台";
}

bool Ocr::MatchNumber(char Num)
{
    for(int i = 0; i < 35; i++){
        if(Num == PlateNumChar[i]){
            return true;
        }
    }
    return false;
}

bool Ocr::MatchProvince(string Characters)
{
    for(int i = 0; i < 35; i++){
        if(Characters == PlateProvince[i]){
            return false;
        }
    }
    return false;
}

bool Ocr::Detect(const char * imagePath, const  char* imageName)
{
    char szInfo[1024] = {0};
    //	log_message(INFO, "开始进行 [%s%s] 文字识别...", imagePath, imageName);
    qDebug() << "开始进行 [" << imagePath << imageName << "] 文字识别...";

    memset(&params, 0, sizeof(params));
    OCR_BOOL bRet = OcrDetect(handle, imagePath, imageName, &params);
    if (bRet) {
        int nLen = OcrGetLen(handle);
        if (nLen > 0) {
            if (OcrGetResult(handle, szInfo, nLen)) {
                //				log_message(INFO, "文字识别结果: %s", szInfo);
                qDebug() << "文字识别结果: " << szInfo;
            }
        }
    }
    char *p, *ptr;
    string CarPlate = "";
    int szInfoLen = strlen(szInfo);
    int pos = 0;
    for(int i = 0; i < 34; i++){
        for(int j = 0; j < szInfoLen; j++){
            if((p = strstr(szInfo + pos, PlateProvince[i].c_str())) == NULL){
                break;
            }
            //找到省标
            pos = p - szInfo;
            if(pos > (szInfoLen - 9)){
                //				log_message(INFO, "剩余字符串车牌不全[%d]: %s", strlen(&szInfo[pos]), &szInfo[pos]);
                qDebug() << "剩余字符串车牌不全[" << strlen(&szInfo[pos]) << "]: " << &szInfo[pos];

                CarPlate = "无车牌";
                break;
            }

            if((szInfo[pos + 3] > ('A' - 1)) && (szInfo[pos + 3] < ('Z' + 1))){
                //初步判断为车牌，如粤A
                ptr = p;
                for(int k = 0; k < strlen(ptr); k++){
                    if(ptr[k] == '\n'){
                        ptr[k] = '\0';
                        break;
                    }
                }

                CarPlate = ptr;
                if(CarPlate.length() < 9){//粤A12345
                    break;
                }
                //				log_message(INFO, "车牌长度: %d 车牌号: %s", CarPlate.length(), CarPlate.c_str());
                qDebug() << "车牌长度: " << CarPlate.length() << " 车牌号: " << CarPlate.c_str();

                QString sPath = QCoreApplication::applicationDirPath();
                QString imgPath = sPath + "/BackupImg/"+QDate::currentDate().toString("yyyy-MM-dd");

                QDir dir(imgPath);
                if (!dir.exists())
                {
                    dir.mkpath(imgPath);
                }

                QString sBackupFileName = imgPath + "/" + QString(CarPlate.c_str())+QDateTime::currentDateTime().toString("_yyyy-MM-dd_hh:mm:ss")+".png";

                qDebug() << GBK("sBackupFileName:%1").arg(sBackupFileName);

                QFile::copy(sPath + "/resource/images/Ocr.png",sBackupFileName);
                // 构造完整的图片路径
                //QString fullImagePath = QString("%1/%2").arg(imagePath).arg(imageName);

                uploadResult(CarPlate.length() ,CarPlate.c_str(), sBackupFileName);

                return true;
            }
        }
        pos = 0;
    }

    return false;
}



void Ocr::uploadResult(int plateLength, const char* plateData, QString fullImagePath)
{
    qDebug() << "传入识别结果";

    QString plateString = QString::fromUtf8(plateData, plateLength);

    logInfo(GBK("临牌识别结果:%1").arg(plateString));

    // 读取图片数据

    QByteArray baPlateDataGBK = UTF82GBK(QByteArray(plateData,plateLength));
    logInfo(GBK("baImagthGBK:%1").arg(QString(baPlateDataGBK.toHex())));

    emit sigSendPlateData(baPlateDataGBK);


    // 将图片数据转换为 Base64 字符串
    /*QString base64String = imageData.toBase64();

    QJsonObject jsonObj;
    jsonObj["plateNum"] = plateString;
    jsonObj["plateColor"] = 7;  //7临牌

    QDateTime m_dtTmpPlateTime = QDateTime::currentDateTime();;
    QString staDateTime = m_dtTmpPlateTime.toString("yyyy-MM-ddTHH:mm:ss.zzz");

    jsonObj["idenTime"] = staDateTime;//7识别时间
    jsonObj["picBase64Str"] = base64String;//识别图片Base64 .jpg
    jsonObj["plateReliability"] = 9901;


    emit sigDisplayTempPlate(plateString);*/
}



bool Ocr::Exit()
{
    if (handle) {
        OcrDestroy(handle);
    }
    return true;
}
