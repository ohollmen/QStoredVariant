/**
Code formatters:
- clang-format (IndentWidth: 2)
- uncrustify https://github.com/uncrustify/uncrustify (nl_if_brace)
*/
#include "crudhdlrs.h"

#include "qstoredhash.h"

#include <QFile>
#include <QHttpServerRequest>
#include <QHttpServerResponse>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QSqlError>
#include <QSqlQueryModel>
#include <QSqlRecord>
#include <QUrlQuery>

namespace {

QSqlDatabase g_crud_db;
bool g_crud_init_done = false;

QHttpServerResponse json_response(const QJsonObject &payload,
                                  QHttpServerResponse::StatusCode status = QHttpServerResponse::StatusCode::Ok)
{
    return QHttpServerResponse(payload, status);
}

QHttpServerResponse json_ok(const QJsonValue &data)
{
    QJsonObject payload;
    payload.insert("status", "ok");
    payload.insert("data", data);
    return json_response(payload);
}

QHttpServerResponse json_err(const QString &message,
                             QHttpServerResponse::StatusCode status = QHttpServerResponse::StatusCode::BadRequest)
{
    QJsonObject payload;
    payload.insert("status", "err");
    payload.insert("msg", message);
    return json_response(payload, status);
}

QStringList variant_to_string_list(const QVariant &value)
{
    if (value.metaType().id() == QMetaType::QStringList) {
        return value.toStringList();
    }

    if (value.metaType().id() == QMetaType::QVariantList) {
        const QVariantList values = value.toList();
        QStringList list;
        list.reserve(values.size());
        for (const QVariant &entry : values) {
            list.append(entry.toString());
        }
        return list;
    }

    const QString single = value.toString();
    if (single.isEmpty()) { return {}; }
    return {single};
}

QVariantMap load_config_object(const QString &path, QString *errorMessage)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Could not open config file: %1").arg(path);
        }
        return {};
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Invalid JSON config: %1").arg(parseError.errorString());
        }
        return {};
    }

    return doc.object().toVariantMap();
}

QSqlDatabase open_connection(const QVariantMap &conf, QString *errorMessage)
{
    QString dbtype = QStringLiteral("QMYSQL");
    if (conf.contains("dbtype")) {
        dbtype = QStringLiteral("Q") + conf.value("dbtype").toString().toUpper();
    }

    const QString connid = conf.value("connid", QStringLiteral("crud_http")).toString();
    QSqlDatabase db = QSqlDatabase::contains(connid)
                           ? QSqlDatabase::database(connid)
                           : QSqlDatabase::addDatabase(dbtype, connid);

    db.setHostName(conf.value("host").toString());
    db.setDatabaseName(conf.value("dbname").toString());
    db.setUserName(conf.value("userid").toString());
    db.setPassword(conf.value("passwd").toString());
    if (conf.contains("port")) {
        db.setPort(conf.value("port").toInt());
    }

    if (!db.open()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("DB open failed: %1").arg(db.lastError().text());
        }
        return {};
    }

    return db;
}

QMap<QString, QStoredVariant> build_persisters(const QVariantList &tables, const QSqlDatabase &db)
{
    QMap<QString, QStoredVariant> persisters;

    for (const QVariant &tableVar : tables) {
        const QVariantMap tableConf = tableVar.toMap();
        if (tableConf.isEmpty()) {
            continue;
        }

        const QString table = tableConf.value("table").toString();
        const QStringList pkey = variant_to_string_list(tableConf.value("pkey"));
        const int autoid = tableConf.value("autoid").toInt();

        if (table.isEmpty() || pkey.isEmpty()) {
            continue;
        }

        QStoredVariant persister(table, pkey, db, autoid);
        persister.dbh = db;
        persister.connid = db.connectionName();
        persisters.insert(table, persister);
    }

    return persisters;
}

QStoredVariant lookup_persister(const QString &otype, QString *errorMessage)
{
    if (!g_crud_init_done) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("CRUD server is not initialized");
        }
        return {};
    }

    if (!QStoredVariant::persisters.contains(otype)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Unknown object type: %1").arg(otype);
        }
        return {};
    }

    QStoredVariant persister = QStoredVariant::persisters.value(otype);
    persister.dbh = g_crud_db;
    return persister;
}

QJsonObject model_row_to_json(QSqlQueryModel *model, int row)
{
    QJsonObject object;
    if (!model) { return object; }

    const QSqlRecord record = model->record(row);
    for (int i = 0; i < record.count(); ++i) {
        object.insert(record.fieldName(i), QJsonValue::fromVariant(record.value(i)));
    }
    return object;
}

QJsonArray model_to_json_array(QSqlQueryModel *model)
{
    QJsonArray rows;
    if (!model) {return rows;}

    for (int row = 0; row < model->rowCount(); ++row) {
        rows.append(model_row_to_json(model, row));
    }
    return rows;
}

QMap<QString, QString> request_data_map(const QHttpServerRequest &request)
{
    QMap<QString, QString> data;
    const QByteArray body = request.body();
    const QByteArray contentType = request.value("content-type").toLower();

    if (contentType.startsWith("application/json")) {
        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(body, &error);
        if (error.error == QJsonParseError::NoError && doc.isObject()) {
            const QVariantMap map = doc.object().toVariantMap();
            for (auto it = map.cbegin(); it != map.cend(); ++it) {
                data.insert(it.key(), it.value().toString());
            }
            return data;
        }
    }

    const QUrlQuery bodyQuery(QString::fromUtf8(body));
    const auto items = bodyQuery.queryItems();
    for (const auto &item : items) {
        data.insert(item.first, item.second);
    }
    return data;
}

QVariantMap to_variant_map(const QMap<QString, QString> &data)
{
    QVariantMap variantMap;
    for (auto it = data.cbegin(); it != data.cend(); ++it) {
        variantMap.insert(it.key(), it.value());
    }
    return variantMap;
}

QHttpServerResponse hdl_crud_insert(const QString &otype, const QHttpServerRequest &request)
{
    QString errorMessage;
    QStoredVariant persister = lookup_persister(otype, &errorMessage);
    if (persister.table.isEmpty()) {
        return json_err(errorMessage, QHttpServerResponse::StatusCode::NotFound);
    }

    const QMap<QString, QString> data = request_data_map(request);
    if (data.isEmpty()) {
        return json_err(QStringLiteral("Insert request body was empty"));
    }

    if (!persister.insert(data)) {
        return json_err(QStringLiteral("Insert failed"), QHttpServerResponse::StatusCode::InternalServerError);
    }

    QJsonObject payload;
    payload.insert("otype", otype);
    payload.insert("inserted", true);
    payload.insert("values", QJsonObject::fromVariantMap(to_variant_map(data)));
    return json_ok(payload);
}

QHttpServerResponse hdl_crud_list(const QString &otype, const QHttpServerRequest &request)
{
    Q_UNUSED(request);

    QString errorMessage;
    QStoredVariant persister = lookup_persister(otype, &errorMessage);
    if (persister.table.isEmpty()) {
        return json_err(errorMessage, QHttpServerResponse::StatusCode::NotFound);
    }

    QSqlQueryModel *model = persister.loadset();
    return json_ok(model_to_json_array(model));
}

QHttpServerResponse hdl_crud_single(const QString &otype, const QString &id, const QHttpServerRequest &request)
{
    Q_UNUSED(request);

    QString errorMessage;
    QStoredVariant persister = lookup_persister(otype, &errorMessage);
    if (persister.table.isEmpty()) {
        return json_err(errorMessage, QHttpServerResponse::StatusCode::NotFound);
    }

    QSqlQueryModel *model = persister.load(id);
    if (!model || model->rowCount() < 1) {
        return json_err(QStringLiteral("Entry not found"), QHttpServerResponse::StatusCode::NotFound);
    }

    return json_ok(model_row_to_json(model, 0));
}

QHttpServerResponse hdl_crud_update(const QString &otype, const QString &id, const QHttpServerRequest &request)
{
    QString errorMessage;
    QStoredVariant persister = lookup_persister(otype, &errorMessage);
    if (persister.table.isEmpty()) {
        return json_err(errorMessage, QHttpServerResponse::StatusCode::NotFound);
    }

    const QMap<QString, QString> data = request_data_map(request);
    if (data.isEmpty()) {
        return json_err(QStringLiteral("Update request body was empty"));
    }

    const QList<QString> ids = id.split('|');
    if (!persister.update(data, ids)) {
        return json_err(QStringLiteral("Update failed"), QHttpServerResponse::StatusCode::InternalServerError);
    }

    QJsonObject payload;
    payload.insert("otype", otype);
    payload.insert("id", id);
    payload.insert("updated", true);
    payload.insert("values", QJsonObject::fromVariantMap(to_variant_map(data)));
    return json_ok(payload);
}

QHttpServerResponse hdl_crud_delete(const QString &otype, const QString &id, const QHttpServerRequest &request)
{
    Q_UNUSED(request);

    QString errorMessage;
    QStoredVariant persister = lookup_persister(otype, &errorMessage);
    if (persister.table.isEmpty()) {
        return json_err(errorMessage, QHttpServerResponse::StatusCode::NotFound);
    }

    if (!persister.remove(id)) {
        return json_err(QStringLiteral("Delete failed"), QHttpServerResponse::StatusCode::InternalServerError);
    }

    return QHttpServerResponse(QHttpServerResponse::StatusCode::NoContent);
}

} // namespace

bool crud_init_from_env(QString *errorMessage)
{
    const QByteArray envPath = qgetenv("QCGI_CONFIG_FILE");
    if (envPath.isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("QCGI_CONFIG_FILE is not set");
        }
        return false;
    }

    const QVariantMap conf = load_config_object(QString::fromUtf8(envPath), errorMessage);
    if (conf.isEmpty()) { return false; }

    g_crud_db = open_connection(conf, errorMessage);
    if (!g_crud_db.isValid() || !g_crud_db.isOpen()) {
        return false;
    }

    const QVariantList tables = conf.value("tables").toList();
    QStoredVariant::persisters = build_persisters(tables, g_crud_db);
    QStoredVariant::dbh_sh = &g_crud_db;
    g_crud_init_done = !QStoredVariant::persisters.isEmpty();

    if (!g_crud_init_done && errorMessage) {
        *errorMessage = QStringLiteral("No valid table definitions found in config");
    }

    return g_crud_init_done;
}

void crud_assign_handlers(QHttpServer &server)
{
    server.route("/crud/<arg>/", QHttpServerRequest::Methods(QHttpServerRequest::Method::Post),
                 [](const QString &otype, const QHttpServerRequest &request) {
                     return hdl_crud_insert(otype, request);
                 });

    server.route("/crud/<arg>", QHttpServerRequest::Methods(QHttpServerRequest::Method::Get),
                 [](const QString &otype, const QHttpServerRequest &request) {
                     return hdl_crud_list(otype, request);
                 });

    server.route("/crud/<arg>/<arg>", QHttpServerRequest::Methods(QHttpServerRequest::Method::Get),
                 [](const QString &otype, const QString &id, const QHttpServerRequest &request) {
                     return hdl_crud_single(otype, id, request);
                 });

    server.route("/crud/<arg>/<arg>", QHttpServerRequest::Methods(QHttpServerRequest::Method::Put),
                 [](const QString &otype, const QString &id, const QHttpServerRequest &request) {
                     return hdl_crud_update(otype, id, request);
                 });

    server.route("/crud/<arg>/<arg>", QHttpServerRequest::Methods(QHttpServerRequest::Method::Delete),
                 [](const QString &otype, const QString &id, const QHttpServerRequest &request) {
                     return hdl_crud_delete(otype, id, request);
                 });
}
