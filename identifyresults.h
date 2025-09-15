#ifndef IDENTIFYRESULTS_H
#define IDENTIFYRESULTS_H

#include <QWidget>
#include <QPixmap>

class identifyResults : public QWidget
{
    Q_OBJECT
public:
    identifyResults(QWidget *parent = nullptr);

public slots:
    void receive_palte(QString  palte);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    //QPixmap currentPixmap;
    QString my_palte;
};

#endif // IDENTIFYRESULTS_H
