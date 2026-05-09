#include <QApplication>
#include "montecarlowidget.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    MonteCarloWidget widget;
    widget.resize(1100, 600);
    widget.show();

    return app.exec();
}
