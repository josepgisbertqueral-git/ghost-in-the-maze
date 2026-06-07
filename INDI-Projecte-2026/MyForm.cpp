#include "MyForm.h"

MyForm::MyForm (QWidget* parent) : QWidget(parent)
{
  ui.setupUi(this);
}

void MyForm::mostraRestart(QString text)
{
  ui.pushButton_2->setText(text);
}


