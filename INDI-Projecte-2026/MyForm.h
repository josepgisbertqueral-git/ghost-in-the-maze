#include "ui_MyForm.h"

class MyForm : public QWidget
{
    Q_OBJECT

public:
    MyForm (QWidget *parent=0);

private slots:
    // Reben els signals de MyGLWidget
    void actualitzaCoins(int recollides, int total);
    void mostraVictoria();
    void mostraGameOver();

private:
    Ui::MyForm ui;
};
