#include "GameWidget.h"
#include <QApplication>
#include <cstdio>
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    app.setOrganizationName("Rain Defender");
    QCoreApplication::setApplicationName("RainDefender");
    try {
        GameWidget game;
        game.show();
        return app.exec();
    } catch (const std::exception &e) {
        std::fprintf(stderr,"Rain Defender: %s\n",e.what());
        return 1;
    }
}
