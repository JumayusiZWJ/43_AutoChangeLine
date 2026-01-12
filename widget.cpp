#include "widget.h"
#include "ui_widget.h"

#include <QDateTime>
#include <QFileDialog>
#include <QMessageBox>
#include <QSerialPort>

Widget::Widget(QWidget *parent): QWidget(parent), ui(new Ui::Widget)
{
    ui->setupUi(this);
    this->setLayout(ui->gridLayoutGlobal);
    writeCntGobal=0;
    readCntGobal=0;
    serialStatus=false;
    serialPort = new QSerialPort(this);
    timer=new QTimer(this);
    sysTick=new QTimer(this);

    connect(sysTick,SIGNAL(timeout()),this,SLOT(time_reflash()));
    sysTick->start(100);

    connect(serialPort,&QSerialPort::readyRead,this,&Widget::on_serialData_readytoRead);
    connect(timer,&QTimer::timeout,[=](){
        on_btnSendContext_clicked();
    });

    ui->comboBox_baudRate->setCurrentIndex(6);
    ui->comboBox_dataBit->setCurrentIndex(3);

    QList <QSerialPortInfo> serialList=QSerialPortInfo::availablePorts();
    for(QSerialPortInfo serialInfo:serialList)
    {
        //qDebug()<<serialInfo.portName();
        ui->comboBox_serialNum->addItem(serialInfo.portName());
    }

    ui->btnSendContext->setEnabled(false);
    ui->checkBoxSendInTime->setEnabled(false);
}

Widget::~Widget()
{
    delete ui;
}


void Widget::on_btnCloseOrOpenSerial_clicked()
{
    if(serialStatus==false)
    {

        //1.选择端口号
        serialPort->setPortName(ui->comboBox_serialNum->currentText());
        //2.配置波特率
        serialPort->setBaudRate(ui->comboBox_baudRate->currentText().toInt());
        //3.配置数据位
        serialPort->setDataBits(QSerialPort::DataBits(ui->comboBox_dataBit->currentText().toUInt()));
        //4.配置校验位
        /*MARK DOWN :
            enum Parity {
                NoParity = 0,
                EvenParity = 2,
                OddParity = 3,
                SpaceParity = 4,
                MarkParity = 5,
                UnknownParity = -1
            };
            Q_ENUM(Parity)
        */
        switch(ui->comboBox_checkBit->currentIndex())
        {
        case 0:
            serialPort->setParity(QSerialPort::NoParity);
            break;

        case 1:
            serialPort->setParity(QSerialPort::EvenParity);
            break;

        case 2:
            serialPort->setParity(QSerialPort::OddParity);
            break;

        case 3:
            serialPort->setParity(QSerialPort::SpaceParity);
            break;

        case 4:
            serialPort->setParity(QSerialPort::MarkParity);
            break;


        default:
            serialPort->setParity(QSerialPort::UnknownParity);
            break;
        }
        //5.配置停止位
        serialPort->setStopBits(QSerialPort::StopBits(ui->comboBox_stopBit->currentText().toInt()));
        //6.流控
        if(ui->comboBox_fileCon->currentText()=="None")
            serialPort->setFlowControl(QSerialPort::NoFlowControl);
        //7.打开串口
        if(serialPort->open(QIODevice::ReadWrite))
        {
            qDebug()<<"serial open";

            serialStatus=true;
            ui->btnSendContext->setEnabled(true);

            ui->btnCloseOrOpenSerial->setText("关闭串口 ");
            ui->comboBox_dataBit->setEnabled(false);
            ui->comboBox_fileCon->setEnabled(false);
            ui->comboBox_stopBit->setEnabled(false);
            ui->comboBox_baudRate->setEnabled(false);
            ui->comboBox_checkBit->setEnabled(false);
            ui->comboBox_serialNum->setEnabled(false);

            ui->checkBoxSendInTime->setEnabled(true);

        }else{
            QMessageBox msgBox;
            msgBox.setWindowTitle("错误");
            msgBox.setText("此串口已被占用或拔出!");
            msgBox.exec();
        }
    }else{
        serialStatus=false;
        ui->btnSendContext->setEnabled(false);

        serialPort->close();
        ui->btnCloseOrOpenSerial->setText("打开串口 ");
        ui->comboBox_dataBit->setEnabled(true);
        ui->comboBox_fileCon->setEnabled(true);
        ui->comboBox_stopBit->setEnabled(true);
        ui->comboBox_baudRate->setEnabled(true);
        ui->comboBox_checkBit->setEnabled(true);
        ui->comboBox_serialNum->setEnabled(true);

        ui->checkBoxSendInTime->setEnabled(false);
        ui->checkBoxSendInTime->setCheckState(Qt::Unchecked);
        timer->stop();
        ui->lineEditTimeeach->setEnabled(true);
        ui->lineEditSendContext->setEnabled(true);
    }
}

void Widget::on_btnSendContext_clicked()
{
    int writeCnt=0;

    const char* sendData=ui->lineEditSendContext->text().toLocal8Bit().constData();

    if(ui->checkBoxHexSend->isChecked()){
        QString temp=ui->lineEditSendContext->text();
        //判断是否为偶数位
        QByteArray tempArray=temp.toLocal8Bit();
        if(tempArray.size()%2!=0)
        {
           ui->labelSendStatus->setText("Error Input!");
           return;
        }
        //判断是否符合十六进制的表达
        for(char c:tempArray)
        {
            if(!std::isxdigit(c)){
                ui->labelSendStatus->setText("Error Input!");
                return;
            }else{
            }
        }

        if(ui->checkBoxSendNewLine->isChecked())
            tempArray.append("\r\n");

        //转换成十六进制数发送
        QByteArray arraySend=QByteArray::fromHex(tempArray);
        writeCnt=serialPort->write(arraySend);
    }else{
        //若非十六进制
        if(ui->checkBoxSendNewLine->isChecked())
        {
          QByteArray arraySendData(sendData,strlen(sendData));
          arraySendData.append("\r\n");
          writeCnt=serialPort->write(arraySendData);
        }else
        writeCnt=serialPort->write(sendData);

    }

    //发送失败的清空
    if(writeCnt==-1){
        ui->labelSendStatus->setText("Send Error!");
    }else{
        writeCntGobal+=writeCnt;
        qDebug()<<"Send Ok! "<<sendData<<"cnt:"<<writeCnt;

        ui->labelSendStatus->setText("Send OK!");
        //ui->labelSendcnt->setNum(writeCntGobal);
        ui->labelSendcnt->setText("Sent:"+QString::number(writeCntGobal));

        if(strcmp(sendData,sendBack.toStdString().c_str())!=0)
        {
            ui->textEditRecord->append(sendData);
            sendBack=QString::fromUtf8(sendData);
        }
    }
}

void Widget::on_serialData_readytoRead()
{
    QString revMessage = serialPort->readAll();

    qDebug()<<"revCnt"<<revMessage.size()<<"context:"<<revMessage;

    if(revMessage != NULL){
        if(ui->checkBoxLine->isChecked())
        revMessage = revMessage + "\r\n";

        if(ui->checkBoxHexDisplay->isChecked())
        {
            //将接受到的字符串转换为十六进制
            QByteArray tempHexString=revMessage.toUtf8().toHex().toUpper();
            //捕获原来控件上的内容
            QString orignalString=ui->textEditRev->toPlainText();
            //拼接字符串
            tempHexString=orignalString.toUtf8()+tempHexString;
            ui->textEditRev->setText(QString::fromUtf8(tempHexString));

        }else{
            if(ui->checkBoxRevTime->checkState()== Qt::Unchecked){
                ui->textEditRev->insertPlainText(revMessage);
            }
            else if(ui->checkBoxRevTime->checkState()== Qt::Checked){
                ui->textEditRev->insertPlainText("["+getSystime()+"]"+revMessage);
            }
            readCntGobal += revMessage.size();
            ui->labelRevcnt->setText("Received:"+QString::number(readCntGobal));
    }
  }
}

void Widget::on_checkBoxSendInTime_clicked(bool checked)
{
  if(checked)
  {
     ui->lineEditTimeeach->setEnabled(false);
     ui->lineEditSendContext->setEnabled(false);
     timer->start(ui->lineEditTimeeach->text().toInt());
  }else{
     ui->lineEditTimeeach->setEnabled(true);
     ui->lineEditSendContext->setEnabled(true);
     timer->stop();

  }
}

void Widget::on_btnRevClear_clicked()
{
    ui->textEditRev->setText("");
}

void Widget::on_btnRevSave_clicked()
{
    QString fileName=QFileDialog::getSaveFileName(this,tr("Save File"),
   "E:\\6_Qt Projects\\42_SerialTime\\SerialData\\serialData.txt",
    tr("Text(*.txt)") );

    if(fileName!=NULL)
    {
        QFile file(fileName);
        if(!file.open(QIODevice::WriteOnly|QIODevice::Text))
            return;

        QTextStream out(&file);
        out<<ui->textEditRev->toPlainText();
        file.close();
    }
}

QString Widget::getSystime()
{
    QDateTime currentTime=QDateTime ::currentDateTime();
    QDate date=currentTime.date();
    QTime time=currentTime.time();

    QString nowTime=QString("%1-%2-%3 %4:%5:%6")
            .arg(date.year(),4,10,QChar('0'))
            .arg(date.month(),2,10,QChar('0'))
            .arg(date.day(),2,10,QChar('0'))
            .arg(time.hour(),2,10,QChar('0'))
            .arg(time.minute(),2,10,QChar('0'))
            .arg(time.second(),2,10,QChar('0'));

    return nowTime;
}

void Widget::time_reflash()
{
   ui->labelCurrentTime->setText(getSystime());
}

void Widget::on_checkBoxHexDisplay_clicked(bool checked)
{
    if(checked){
        //1.读取textEdit上的内容
        QString temp=ui->textEditRev->toPlainText();
        //2.转换成Hex
        QByteArray qtemp=temp.toUtf8();
        qtemp=qtemp.toHex();
        //3.显示
        QString lastShow;
        temp=QString::fromUtf8(qtemp).toUpper();
        for(int i=0;i<temp.size();i+=2){
            lastShow+=temp.mid(i,2)+" ";
        }
        ui->textEditRev->setText(lastShow.toUpper());
    }else{
        //1.读取textEdit上的Hex内容
        QString tempHexString=ui->textEditRev->toPlainText();
        QByteArray tempHexQByteArray=tempHexString.toUtf8();
        QByteArray tempQByteString=QByteArray::fromHex(tempHexQByteArray);
        ui->textEditRev->setText(QString::fromUtf8(tempQByteString));
    }
}
