#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QStyleFactory>
#include <QMessageBox>
#include <QTimer>
#include <QFileDialog>
#include <QFile>
#include <QDataStream>

void MainWindow::actualizarcapacidad(double *capacidadvar, QLineEdit *capacidadedit, double *nivelvar)
{
    bool ok;
    double nuevaCapacidad = capacidadedit->text().toDouble(&ok);

    if (ok && nuevaCapacidad > 0) {
        *capacidadvar = nuevaCapacidad;
        if (*nivelvar > nuevaCapacidad) {
            *nivelvar = nuevaCapacidad;
            QMessageBox::warning(this, "Capacidad Ajustada", "El nivel de agua ha sido reducido para ajustarse a la nueva capacidad máxima del tanque.");
        }
    }
    if (ok) {
        capacidadedit->setText(QString::number(*capacidadvar));
    }
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    QApplication::setStyle(QStyleFactory::create("Fusion"));

    captanque = ui->capacidadprin->text().toDouble();
    capAux1 = ui->capacidad3->text().toDouble();
    capAux2 = ui->capacidad2->text().toDouble();
    QMaxEntradaTanque = ui->Qmaxprin->text().toDouble();
    QMaxSalidaTanque = ui->qmaxmedio->text().toDouble();
    QMaxSalidaAux1 = ui->Qmax3->text().toDouble();
    QMaxSalidaAux2 = ui->Qmax2->text().toDouble();
    nivelTanque = 0.0;
    nivelAux1 = 0.0;
    nivelAux2 = 0.0;
    ui->dial1->setRange(0, static_cast<int>(QMaxEntradaTanque));
    ui->dialmedio->setRange(0, static_cast<int>(QMaxSalidaTanque));
    ui->dial3->setRange(0, static_cast<int>(QMaxSalidaAux1));
    ui->dial2->setRange(0, static_cast<int>(QMaxSalidaAux2));

    connect(ui->Qmaxprin, &QLineEdit::editingFinished, this, [this]() {
        bool bandera;
        double nuevoCaudal = ui->Qmaxprin->text().toDouble(&bandera);

        if (bandera && nuevoCaudal > 0) {
            QMaxEntradaTanque = nuevoCaudal;
            ui->dial1->setRange(0, static_cast<int>(QMaxEntradaTanque));
        } else {
            QMessageBox::warning(this, "Error de Entrada", "Ingrese un caudal máximo de entrada numérico positivo.");
            ui->Qmaxprin->setText(QString::number(QMaxEntradaTanque));
        }
    });
    connect(ui->qmaxmedio, &QLineEdit::editingFinished, this, [this](){
        QMaxSalidaTanque = ui->qmaxmedio->text().toDouble();
        ui->dialmedio->setRange(0, static_cast<int>(QMaxSalidaTanque));
    });
    connect(ui->Qmax3, &QLineEdit::editingFinished, this, [this](){
        QMaxSalidaAux1 = ui->Qmax3->text().toDouble();
        ui->dial3->setRange(0, static_cast<int>(QMaxSalidaAux1));
    });
    connect(ui->Qmax2, &QLineEdit::editingFinished, this, [this](){
        QMaxSalidaAux2 = ui->Qmax2->text().toDouble();
        ui->dial2->setRange(0, static_cast<int>(QMaxSalidaAux2));
    });
    connect(ui->capacidadprin, &QLineEdit::editingFinished, this, [this](){
        actualizarcapacidad(&captanque, ui->capacidadprin, &nivelTanque);
    });
    connect(ui->capacidad3, &QLineEdit::editingFinished, this, [this](){
        actualizarcapacidad(&capAux1, ui->capacidad3, &nivelAux1);
    });
    connect(ui->capacidad2, &QLineEdit::editingFinished, this, [this](){
        actualizarcapacidad(&capAux2, ui->capacidad2, &nivelAux2);
    });

    QTimer *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::sistema);
    timer->start(200);

    // ** CORRECCIÓN PARA GUARDAR/CARGAR: CONEXIONES MANUALES **
    // Usamos los nombres de objeto 'guardar' y 'cargar' de tu archivo .ui
    connect(ui->guardar, &QAction::triggered, this, &MainWindow::guardar);
    connect(ui->cargar, &QAction::triggered, this, &MainWindow::cargar);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::sistema()
{
    const double tiempo = 0.2 / 3600.0;

    int QEntradaTanque = qMin(ui->dial1->value(), static_cast<int>(QMaxEntradaTanque));
    double QNetoTanque = QEntradaTanque;

    bool aux1Habilitado = ui->check1->isChecked();
    bool aux2Habilitado = ui->check2->isChecked();
    bool aux1PuedeRecibir = aux1Habilitado && (nivelAux1 < capAux1);
    bool aux2PuedeRecibir = aux2Habilitado && (nivelAux2 < capAux2);
    int auxQueReciben = (aux1PuedeRecibir ? 1 : 0) + (aux2PuedeRecibir ? 1 : 0);

    if (nivelTanque >= captanque) {
        QNetoTanque = 0.0;
    }

    double QSalidaTanque = 0.0;

    if (nivelTanque > 0.1 * captanque) {

        if (auxQueReciben > 0) {

            QSalidaTanque = qMin(ui->dialmedio->value(), static_cast<int>(QMaxSalidaTanque));

            double QPorTanque = QSalidaTanque;

            if (auxQueReciben == 2) {
                QPorTanque /= 2.0;
            }

            if (aux1PuedeRecibir) {
                double increm = QPorTanque * tiempo;
                nivelAux1 = qMin(nivelAux1 + increm, capAux1);
            }
            if (aux2PuedeRecibir) {
                double increm = QPorTanque * tiempo;
                nivelAux2 = qMin(nivelAux2 + increm, capAux2);
            }

            QNetoTanque -= QSalidaTanque;
        }
    }

    nivelTanque += QNetoTanque * tiempo;
    nivelTanque = qMin(nivelTanque, captanque);
    nivelTanque = qMax(nivelTanque, 0.0);
    double QSalidaAux1 = 0.0;
    if (nivelAux1 > 0.1 * capAux1) {
        double QEfectivo = ui->dial3->value();
        QSalidaAux1 = qMin(QEfectivo, QMaxSalidaAux1);
    }

    double QSalidaAux2 = 0.0;
    if (nivelAux2 > 0.1 * capAux2) {
        double QEfectivo = ui->dial2->value();
        QSalidaAux2 = qMin(QEfectivo, QMaxSalidaAux2);
    }

    nivelAux1 -= QSalidaAux1 * tiempo;
    nivelAux2 -= QSalidaAux2 * tiempo;
    nivelAux1 = qMax(nivelAux1, 0.0);
    nivelAux2 = qMax(nivelAux2, 0.0);

    int pc = static_cast<int>(nivelTanque * 100.0 / captanque);
    ui->tanqueprincipal->setValue(pc);
    ui->contadorprin->display(QEntradaTanque);

    int p1 = static_cast<int>(nivelAux1 * 100.0 / capAux1);
    ui->tanqueaux3->setValue(p1);
    ui->contaux3->display(QSalidaAux1);

    int p2 = static_cast<int>(nivelAux2 * 100.0 / capAux2);
    ui->tanqueaux2->setValue(p2);
    ui->contaux2->display(QSalidaAux2);

    ui->contmedio->display(QSalidaTanque);
}


void MainWindow::aplicarestado()
{
    ui->capacidadprin->setText(QString::number(captanque));
    ui->capacidad3->setText(QString::number(capAux1));
    ui->capacidad2->setText(QString::number(capAux2));

    ui->Qmaxprin->setText(QString::number(QMaxEntradaTanque));
    ui->dial1->setRange(0, static_cast<int>(QMaxEntradaTanque));

    ui->qmaxmedio->setText(QString::number(QMaxSalidaTanque));
    ui->dialmedio->setRange(0, static_cast<int>(QMaxSalidaTanque));

    ui->Qmax3->setText(QString::number(QMaxSalidaAux1));
    ui->dial3->setRange(0, static_cast<int>(QMaxSalidaAux1));

    ui->Qmax2->setText(QString::number(QMaxSalidaAux2));
    ui->dial2->setRange(0, static_cast<int>(QMaxSalidaAux2));

    sistema();
}

void MainWindow::guardar()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Guardar simulacion", "", "Simulación (*.sim)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, "Error de Archivo", "No se pudo abrir el archivo para escribir.");
        return;
    }

    QDataStream out(&file);
    out << nivelTanque << nivelAux1 << nivelAux2
        << captanque << capAux1 << capAux2
        << QMaxEntradaTanque << QMaxSalidaTanque
        << QMaxSalidaAux1 << QMaxSalidaAux2;

    out << ui->check1->isChecked() << ui->check2->isChecked();

    file.close();
    ui->statusbar->showMessage("Simulacion guardada correctamente.", 3000);
}

void MainWindow::cargar()
{
    QString fileName = QFileDialog::getOpenFileName(this, "Cargar Simulación", "", "Simulación (*.sim)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::critical(this, "Error de Archivo", "No se pudo abrir el archivo para leer.");
        return;
    }

    QDataStream in(&file);
    bool check1, check2;

    in >> nivelTanque >> nivelAux1 >> nivelAux2
        >> captanque >> capAux1 >> capAux2
        >> QMaxEntradaTanque >> QMaxSalidaTanque
        >> QMaxSalidaAux1 >> QMaxSalidaAux2;

    in >> check1 >> check2;
    ui->check1->setChecked(check1);
    ui->check2->setChecked(check2);

    file.close();

    aplicarestado();
    ui->statusbar->showMessage("Estado cargado. Simulación reanudada.", 3000);
}
