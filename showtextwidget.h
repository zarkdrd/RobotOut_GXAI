#ifndef SHOWTEXTWIDGET_H
#define SHOWTEXTWIDGET_H

#include <QWidget>
#include <QLabel>

class ShowTextWidget : public QWidget {
    Q_OBJECT

public:
    ShowTextWidget(QWidget *parent = nullptr);

public slots:
    void ShowText(int nPos,QString sShowText);

private:
    int getDivisionValue(int x,int y);
    //int countPlainTextEditFixedHeight(QPlainTextEdit *plainTextEdit,int &nRowCount);
    //void getTextLineCount(QTextBlock& block, int& lineCount);

protected:
    void paintEvent(QPaintEvent *event) override;

    QLabel *m_pTextEdit;

    int m_nScreenWidth;
    int m_nScreenHeight;

};

#endif // SHOWTEXTWIDGET_H
