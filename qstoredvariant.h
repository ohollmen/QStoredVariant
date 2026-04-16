#include <QtCore>
#include <QtSql>
/** Simple QSql persister.
 * @author Olli Hollmen
 */
class QStoredVariant {
   public:
   QString table; /**< Table Where Objects are stored */
   QStringList pkey; /**< QList<QString>. */
   int autoid; /**< Has automatically managed sequential (integer) ID  */
   QSqlDatabase dbh; /**< Qt Database connection */
   QStringList attrnames; /**< QList<QString>. Exlicit Attributes for the loading / Model context */
   int debug; /**< Produce debug output on various peristence ops. */
   QString connid;
   /* Class vars */
   static QMap<QString, QStoredVariant> persisters; /**< Perister map. */
   // inline allows to init static / class var in C++ > v17
   inline static QSqlDatabase * dbh_sh = nullptr; /**< Shared connection for all persisters */
   /* Methods */
   //QStoredVariant(QString table, QStringList pkey, QSqlDatabase dbh);
   QStoredVariant(QString, QStringList, QSqlDatabase, int autoid = 1);
   QStoredVariant();
   QString whereid(); // QStringList ids
   // Turn Hash/Map into a simple AND filter
   // QString wherehash(QMap);
   QSqlQueryModel * load(QString id);
   QSqlQueryModel * load(QStringList ids);
   QSqlQueryModel * loadset(QString * filter = NULL);
   QVariantList loadset2(QString * filter = NULL);
   QList<int> samplepkoffset(QSqlQueryModel model);
   bool insert(const QMap<QString,QString> &map);
   bool update(const QMap<QString,QString> &map, const QList<QString> &ids);
   bool remove(const QString &idstr);
   bool remove(const QList<QString> &ids);
   // QString sql QSqlQuery query
   bool query_exec_vals(QSqlQuery &query, const QStringList &vals);
   QSqlRecord colmeta();
   QStringList cols();
   int count(QString filter = QString());
   QSqlDatabase getconn();
};
