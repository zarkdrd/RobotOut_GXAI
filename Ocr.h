/*************************************************************************
    > File Name: include/Ocr.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-12-14
 ************************************************************************/

#ifndef _INCLUDE_ORC_H_
#define _INCLUDE_ORC_H_
#include <QObject>
#include <iostream>
#include <string>
#include <OcrLiteCApi.h>
#include <QJsonObject>

#define DET_MODEL "resource/models/ch_PP-OCRv3_det_infer.onnx"
#define CLS_MODEL "resource/models/ch_ppocr_mobile_v2.0_cls_infer.onnx"
#define REC_MODEL "resource/models/ch_PP-OCRv3_rec_infer.onnx"
#define KEY_FILE  "resource/models/ppocr_keys_v1.txt"

using namespace std;

class Ocr : public QObject{
    Q_OBJECT
	public:
        Ocr();
		~Ocr();
		bool Init();
		bool Exit();
        bool Detect(const  char* imagePath, const char* imageName);
		void PlateProvinceInit();
		void PlateNumCharInit();
		bool MatchNumber(char Num);
		bool MatchProvince(string Characters);
		bool MatchPlate(string Characters);
        void uploadResult(int plateLength, const char* plateData, QString fullImagePath);

        int CameraSite;
signals:
        void sigSendPlateData(QByteArray baTmpPlateData);
        //void sigDisplayTempPlate(QString plate);

	private:
		OCR_HANDLE handle;
		OCR_PARAM params;
		string PlateProvince[35];
		char PlateNumChar[35];
};

#endif //_INCLUDE_ORC_H_
