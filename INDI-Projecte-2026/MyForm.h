#include "ui_MyForm.h"

class MyForm : public QWidget
{
    Q_OBJECT

public:
    MyForm (QWidget *parent=0);

private slots:
    // Canvia el text del botó Start (p.ex. a "Restart Game" en acabar la partida)
    void mostraRestart(QString text);

private:
    Ui::MyForm ui;
};
