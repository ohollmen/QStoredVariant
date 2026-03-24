#ifndef CRUDHDLRS_H
#define CRUDHDLRS_H

#include <QHttpServer>

bool crud_init_from_env(QString *errorMessage = nullptr);
void crud_assign_handlers(QHttpServer &server);

#endif
