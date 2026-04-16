/** @file
* ## Running the app
* ```
* export QCGI_CONFIG_FILE=./conn.testusers.json && ./httpserver
* ```
*/
#include "crudhdlrs.h"

#include <QCoreApplication>
#include <QHostAddress>
#include <QHttpServer>
#include <QDebug>
#include <QTcpServer>

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);

    QHttpServer server;
    QString errorMessage;
    if (!crud_init_from_env(&errorMessage)) {
        qCritical().noquote() << errorMessage;
        return 1;
    }

    crud_assign_handlers(server);
    
    QTcpServer tcpserver;
    if (!tcpserver.listen(QHostAddress::Any, 8080)) {
        qCritical().noquote() << tcpserver.errorString();
        return 1;
    }

    server.bind(&tcpserver);

    return app.exec();
}
