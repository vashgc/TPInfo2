#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QDebug>
#include <QtMath>
#include <QFile>
#include <QDataStream>
#include <QMessageBox>
#include <QFileDialog>
#include <QLineEdit>
QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);    ~MainWindow();

private slots:
    void sistema();
    void guardar();
    void cargar();

private:
    Ui::MainWindow *ui;
    double nivelTanque;
    double nivelAux1;
    double nivelAux2;
    double captanque;
    double capAux1;
    double capAux2;
    double QMaxEntradaTanque;
    double QMaxSalidaTanque;
    double QMaxSalidaAux1;
    double QMaxSalidaAux2;
    void aplicarestado();
    void actualizarcapacidad(double *capacidadvar, QLineEdit *capacidadedit, double *nivelvar);
};

#endif // MAINWINDOW_H
