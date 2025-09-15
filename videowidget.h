#ifndef VIDEOWIDGET_H
#define VIDEOWIDGET_H

#include <QWidget>
#include <QPixmap>

class VideoWidget : public QWidget {
    Q_OBJECT

public:
    VideoWidget(QWidget *parent = nullptr);

public slots:
    void dateImage(QPixmap pixmap);
    void VideoShow(int nPos);
    void VideoHide();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QPixmap currentPixmap;
};

#endif // VIDEOWIDGET_H
