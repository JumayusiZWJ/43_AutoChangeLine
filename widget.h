#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QSerialPortInfo>
#include <QDebug>
#include <QTimer>

QT_BEGIN_NAMESPACE
namespace Ui { class Widget; }
QT_END_NAMESPACE

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();

private slots:
    void on_btnCloseOrOpenSerial_clicked();

    void on_btnSendContext_clicked();

    void on_serialData_readytoRead();

    void on_checkBoxSendInTime_clicked(bool checked);

    void on_btnRevClear_clicked();

    void on_btnRevSave_clicked();

    void time_reflash();

    void on_checkBoxHexDisplay_clicked(bool checked);

private:
    Ui::Widget  *ui;
    QSerialPort *serialPort;
    int writeCntGobal;
    int readCntGobal;
    QString sendBack;
    bool serialStatus;
    QTimer *timer;
   // QString nowTime;

    QString getSystime();
    QTimer  *sysTick;
};
#endif // WIDGET_H
