
#include "qstoredvariant.h"

// 
QMap<QString, QStoredVariant> QStoredVariant::persisters;
//QSqlDatabase * QStoredVariant::dbh_sh = nullptr; // inlined init in *.h
/** @file qstoredvariant.cpp
 * Qt StoredHash DB Persister. Retrieve and Store QVariant structures from / to SQL databases with help from QSql.
 * 
 * Enables easy DB persistence in a Qt Application with an entry stored in QMap.
 * Examples of usage:
 * @code
 * QStoredVariant shp(...);
 * QSqlQueryModel * model = shp.load(QString("907"));
 * display(model);
 * @endcode
 * 
 * @todo enable output only on this->debug. For errors consider throwing exceptions.
*/

// Store via QSqlTableModel::insertRowIntoTable ? protected ?
   // QSqlTableModel tmodel;
   // QSqlRecord rec;
   // Populate rec
// tmodel.setTable(this.table);
   // Protected 
   //bool ok = tmodel.insertRowIntoTable (rec);
   
/** Execute a pre-generated and prepared query stored in QSqlQuery.
 * Before calling this function Query *must*:
 * - be prepared with query.prepare()
 * - have values bound with query.bindValue() 
 * @param query - QSqlQuery prepared before execution here
 * @param vals - Query parameter values (passed as strings). NOT NEEDED ?
 */
bool QStoredVariant::query_exec_vals(QSqlQuery &query, const QStringList &vals) {
  if (this->debug) { printf("query_exec_vals(q,vals): %s\n", query.lastQuery().toUtf8().constData()); }
  // Should bind here or is already bound outside ?
  for (int i = 0;i < vals.size();i++) { query.bindValue(i, vals[i]); }
  printf("Done binding, review bindings (vals: %lld, bound: %lld)...\n", vals.size(), query.boundValues().count());
  for (int i = 0;i < vals.size();i++) {
    QVariant vn = query.boundValue(i);
    printf("Param[%d] = %s\n", i, vn.toString().toUtf8().constData() );
  }
  //puts("<pre>" + query.lastQuery().toAscii().constData() + "</pre>\n");
  bool ok = query.exec();
  if (!ok) { fprintf(stderr, "query_exec_vals: Failed to .exec() query: %s\n", query.lastError().text().toUtf8().constData()); }
  return ok;
}
/** Insert an entry with attributes and values in a QMap into QSql DB.
 * Note: QMap keys must be single-valued, i.e. there must not be multiple values for a key in QMap (even if QMap allows this, this is checked).
 * @param map QMap with values of entry.
 * @return none.
 */
bool QStoredVariant::insert(const QMap<QString,QString> &map) {
  //QStringList keys = map.uniqueKeys(); // QT5
  QStringList keys = map.keys(); // QT6
  QStringList vals = map.values();
  QStringList holders; // match INSERT vals
  if (keys.size() != vals.size()) {printf("sizes keys vs. vals not matching");return false;}
  for (int i=0;i < keys.size();i++) { holders.append("?"); } // OR: ":name"
  QString qins = "INSERT INTO " + this->table + "(" + keys.join(", ") + ") VALUES (" + holders.join(",") + ");";
  QSqlQuery query(this->dbh);
  query.prepare(qins);
  // for (int i = 0;i < vals.size();i++) { query.bindValue(i, vals[i]); }
  
  const bool ok = this->query_exec_vals(query, vals);
  
  // On Insert (or update too as IDs could have changed ?)
  // See if QSqlDriver::hasFeature() for QSqlDriver::LastInsertId (7) is needed ?
  // bool flastid = db.driver()->hasFeature(QSqlDriver::LastInsertId);   // QSqlDriver::Transactions
  QVariant retid; // Multiple (QStringList/QVariantList retids) ?
  if (this->autoid) { retid = query.lastInsertId(); printf("Got autoid: %d\n", retid.toInt()); }
  else { retid = static_cast<int>(ok); }
  return(retid.toInt()); // return int ! static_cast<int>(myBool);
  //return ok;
}

/** Update an entry with attributes and values in a QMap into QSql DB.
 * Note: QMap keys must be single-valued, i.e. there must not be multiple values for a key in QMap (even if QMap allows this, this is checked).
 * @param map QMap with values of entry.
 * @param ids Entry IDs as a QList (composite keys will have multiple values)
 * @return none.
 */
bool QStoredVariant::update(const QMap<QString,QString> &map, const QList<QString> &ids) {
  //QStringList keys = map.uniqueKeys(); // QT5
  QStringList keys = map.keys(); // QT6
  QStringList vals = map.values();
  QStringList setkv; // UPDATE
  if (keys.size() != vals.size()) {printf("sizes keys vs. vals not matching");return false;}
  if (!ids.size()) { printf("No id values for update()"); return false; }
  int i=0; // Must remain outside loop
  for (i=0;i < keys.size();i++) { setkv.append(keys[i] + " = ?"); }
  QString qupd = "UPDATE " + this->table + " SET " + setkv.join(",") + " WHERE " + this->whereid(); // + ";";
  QSqlQuery query(this->dbh);
  for (int j=0;j < ids.size();j++) { vals.append(ids[j]); }
  query.prepare(qupd);
  // Reset i for bound vals. Add all: vals +ids
  //for (i = 0;i < vals.size();i++) { query.bindValue(i, vals[i]); }
  // Do NOT reset i. Add pkeys. Use i inside loop for bind index.
  //OLD/ORG:
  //for (int j=0;j < ids.size();j++) { query.bindValue(i, ids[j]); i++; } // Inc i !!!
  
  // OR: addBindValue(vals); // Takes Variant (QMap), can pass all in one shot.
  return this->query_exec_vals(query, vals); // qupd

}

bool QStoredVariant::remove(const QString &idstr) {
  return this->remove(idstr.split('|'));
}

bool QStoredVariant::remove(const QList<QString> &ids) {
  if (!ids.size()) { printf("No id values for remove()"); return false; }
  if (ids.size() != this->pkey.size()) {
    printf("Error in pkey vs. ids: %lld / %lld", static_cast<long long>(this->pkey.size()), static_cast<long long>(ids.size()));
    return false;
  }

  QString qdel = "DELETE FROM " + this->table + " WHERE " + this->whereid() + ";";
  QSqlQuery query(this->dbh);
  query.prepare(qdel);
  // for (int i = 0; i < ids.size(); ++i) { query.bindValue(i, ids[i]); }

  return this->query_exec_vals(query, QStringList(ids.begin(), ids.end()));
}
/** Sample PK Offsets from the QSqlQueryModel.
 * @param mode QSqlQueryModel to sample from
 * @return QList of integers indicating offsets of primary keys.
 */
QList<int> QStoredVariant::samplepkoffset(QSqlQueryModel model) {
  QSqlRecord mrec = model.record();
  int ccnt = mrec.count();
  // consider    rec.contains(fld)
  QStringList pkey = this->pkey;
  QList<int> pkidxs;
  for (int i =0;i<pkey.size();i++) { // OR rec.
    QString pkfn = pkey[i];
    // int    QSqlTableModel::fieldIndex ( const QString & fieldName )
    // QSqlField fld = rec.field (pkey[i]); // We will NOT get to know offset. Must have nested loops ?
    for (int j;j<ccnt;j++) {
      QSqlField fld = mrec.field (j);
      if (pkfn == fld.name()) { pkidxs.append(j); }
    }
  }
  return(pkidxs);
}
// Init empty
QStoredVariant::QStoredVariant() {
  // persisters = QMap<QString, QStoredVariant>; // Work i progress
}
/** Constructor
 * @todo Add autoid
 */
QStoredVariant::QStoredVariant(QString table, QStringList pkey, QSqlDatabase dbh, int autoid) {
   this->table = table;
   this->pkey = pkey;
   this->dbh = dbh;
   this->autoid = autoid;
}
/** Generate a where clause to identify entry.
 * This may / will be used in single entry context like loading  or updating an entry.
 * @todo allow Qlist of values for a hard-embedding values into the query.
 * @todo Wildcard prevention in the caller !!!
 */
QString QStoredVariant::whereid() { // QStringList ids
  // QString where("");
  QStringList idcomps;
  // QString holder(" = ?");
  for (int i = 0;i < this->pkey.size();i++) {
    idcomps.append(this->pkey[i] + " = ?");
  }
  return(idcomps.join(" AND "));
}

/** Count number of entries in table schema (with optional WHERE-filter).
* Optional where filter must include full where clause starting with " WHERE ...".
* @param filter - Optional query filter.
* @return Number of entries
*/
int QStoredVariant::count(QString filter) {
  QString qstr("SELECT COUNT(*) cnt FROM " + this->table);
  // Allow filter
  if (!filter.isEmpty()) {qstr.append(filter);}
  //QSqlDatabase dbh = getconn(this->connid);
  QSqlQuery query(this->dbh);
  // TODO: See QSqlDriver::QuerySize https://qt-project.org/forums/viewthread/19903
  bool ok = query.exec(qstr);
  if (!ok) { printf("Q Error: %s\n", query.lastError().text().toLatin1().data()); return(-1);}
  query.next(); // query.first();
  QSqlRecord rec = query.record();
  int cnt = rec.value(0).toInt();
  return(cnt);
}

/** Load a set of entries from QSql Database.
 * @param filter - Additional complete where clause to append to base query.
 * @return QSqlQueryModel *
 * @code
 * QStringList pkeys;
 * pkeys << "ProductID";
 * QStoredVariant shp("Product", pkeys, db); // CHECK QStringList("...")
 * QSqlQueryModel * model = shp.loadset();
 * @endcode
 * A QTableView can be created out of the QSqlQueryModel model with following steps:
 * @code
 * QTableView * view = new QTableView;
 * view->setModel(model);
 * @endcode
 * 
 * @todo param for parent (Optional) Parent Container to place view into
 * @see https://qt-project.org/forums/viewthread/19903
 */
// OLD return: QTableView *
QSqlQueryModel * QStoredVariant::loadset(QString * filter) {
   // QSqlDatabase * db = QSqlDatabase::database("c1");
   // Pass optional parent ?
   QSqlQueryModel * model = new QSqlQueryModel;
   // Pass (optional) Connection id ()
   // TODO: Use Default conn db = QSqlDatabase() if NONE passed
   //REDO: if (!db) {}
   QString qstr("SELECT * FROM " + this->table);
   if (filter && ! filter->isEmpty()) { qstr.append(*filter); }
   puts("Plan to Query: " + qstr.toLatin1() + "\n");
   //////////// OLD ///////
   //model->setQuery(qstr, this->dbh);
   ////////////// NEW - Create sth/query ///////////////
   QSqlQuery query(this->dbh);
   // 
   bool ok = query.exec(qstr);
   if (!ok) {return(model);}
   bool fo = query.isForwardOnly();
   
   if (this->debug) {printf("isForwardOnly = %d\n", (int)fo);}
   if (fo) {
     /////// .next() works, but .first() fails
     //while (query.next()) {puts("<pre>OK</pre>\n");query.record();} //
     //ok = query.first();
     //if (!ok) {puts("Failed first");}
   }
   // Try: 
   model->setQuery(std::move(query));
   if (fo) {
      while (model->canFetchMore()) {puts("<pre>OK</pre>\n");model->fetchMore();}
   }
   // QModelIndex mi; // Needed ? (NOT)
   // Add some actions ?
   //bool ok = model->insertColumns (cnt, 1); // const QModelIndex &
   //model->select(); // N/A
   //Returns the number of fields in the record.
   //QSqlRecord mrec = model->record();
   //int ccnt  = mrec.count();

   if (this->debug) {
     int ccnt = model->columnCount();
     int rcnt = model->rowCount();
     // QTextStream cout(stdout, QIODevice::WriteOnly);
     printf("Count: cols: %d, rows: %d\n", ccnt, rcnt);
   }
   return(model);
   /////////////////////////////////////////
   // view->setColumnWidth ( int column, int width );
   // Qt::SortOrder order Qt::AscendingOrder= 0, Qt::DescendingOrder= 1
   // view->sortByColumn ( int column,  Qt::DescendingOrder);
   //return(view);
}
/**  Load a set of entries from QSql Database (into QVariantList).*/
QVariantList QStoredVariant::loadset2(QString * filter) {
  QString qstr("SELECT * FROM " + this->table);
  if (filter && ! filter->isEmpty()) { qstr.append(*filter); }
  puts("Plan to Query: " + qstr.toLatin1() + "\n");
  QSqlQuery query(this->dbh);
  bool ok = query.exec(qstr);
  QVariantList rows;
  // if (query.driver()->hasFeature(QSqlDriver::QuerySize)) {
  // int rowcnt = query.size(); // For DB:s that support it (ORA, MySQL). Others -1 
  // if (rowcnt > -1) { rows.reserve(rowcnt); } // If row count was known (to avoid realloc)
  const QSqlRecord rec = query.record(); // get column names once, outside loop
  const int cols = rec.count();
  while (query.next()) {
    QVariantMap row;
    for (int i = 0; i < cols; i++) {
      row.insert(rec.fieldName(i), query.value(i));
    }
    rows.append(std::move(row)); // move the map into rows, avoiding copy
  }
  return rows; // NRVO - compiler eliminates the return copy
}
/** Direct to JSON ! Then: QJsonDocument doc(rows);QByteArray json = doc.toJson(doc); // was format !?
QJsonArray queryToJsonArray(QSqlQuery &query) {
    QJsonArray rows;
    const QSqlRecord rec = query.record();
    const int cols = rec.count();
    while (query.next()) {
        QJsonObject row;
        for (int i = 0; i < cols; i++) {
            row.insert(rec.fieldName(i), QJsonValue::fromVariant(query.value(i)));
        }
        rows.append(std::move(row));
    }
    return rows; // NRVO applies here too
}
*/
/** Load single entry passing string form id.
 * Id value may contain a composite key delimited by '|' character, which is processed into ID list here.
 * For the rest see load(QStringList idvals).
 * @param idstr IDs (one or more) packed into a 
 */
QSqlQueryModel * QStoredVariant::load(QString idstr) {
  QStringList idvals = idstr.split('|');
  // Number of idvals vs. this->pkey will be checked by call below
  return(this->load(idvals));
}

/** Fetch single entry by ID from a QSql database as QSqlQueryModel.
 * @param db QSqlDatabase *
 * @param id Identifier or the entry (QString works even for numeric primary keys)
 * Example of use:
 * ```
 * QStoredVariant shp(...);
 * QString ids("239");
 * QSqlQueryModel ent = shp.load(ids);
 * ```
 */
QSqlQueryModel * QStoredVariant::load(QStringList idvals) { //  QString id
  // Query with prerpared statement MUST Be processed before setting to QSqlQueryModel !
  // OLD: QStringList idvals = id.split('|'); // Moved to other load()
  // Check number of declared pkeys vs. passed pk/id values.
  if (idvals.size() != this->pkey.size()) {
    printf("Error in pkey vs. idvals: %lld / %lld",
           static_cast<long long>(this->pkey.size()),
           static_cast<long long>(idvals.size()));
  }
  //QSqlDatabase dbh = getconn(this->connid);
  QSqlQuery query(this->dbh); // *db
  query.prepare("SELECT * FROM " + this->table +" WHERE " + this->whereid());
  // Start bindings at 0 (unlike ODBC)
  for (int i = 0;i < idvals.size();i++) { query.bindValue(i, QVariant(idvals[i]) ); }
  query.exec(); // TODO: Use
  // this->query_exec_vals(query, idvals);
  
  //QSqlQuery query = model->query();
  //query.addBindValue("value");
  QSqlQueryModel *model = new QSqlQueryModel;
  model->setQuery(std::move(query));
  if (model->lastError().isValid()) {
     // cout << "Have errors :" << model->lastError().text();
     printf("Have Errors: %s", model->lastError().text().toLatin1().data());
     // return(0);
  } // 
  //query.
  if (this->debug) {
    QSqlRecord mrec = model->record();
    int ccnt  = mrec.count();
    int rcnt = model->rowCount();
    printf("Model: Counts: cols: %d, rows: %d\n", ccnt, rcnt);
  }
  return(model);
}
/** Get column meta information from a table as (value-empty) QSqlRecord.
 * "value-empty" here means that there are no model / result set with entries associated with QSqlRecord,
 * only the DB meta information for columns.
 * @param 
 */
QSqlRecord QStoredVariant::colmeta() {
  QSqlQueryModel model;
  // No need: QSqlDatabase dbh = getconn(this->connid);
  // No need: QSqlQuery query(this->dbh);
  model.setQuery("SELECT * FROM " + this->table + " WHERE 1 = 0;", this->dbh);
  
  // Can also do: model.columnCount();
  //QSqlRecord mrec = model.record();
  // Also simply(?):
  QSqlRecord mrec = this->dbh.record(this->table);
  if (this->debug) {printf("colmeta: Got %d rows\n", mrec.count());} // model.rowCount()
  return(mrec);
}

/** Get the column names in table */
QStringList QStoredVariant::cols() {
  //QSqlQuery query(this->dbh);
  //query.prepare("SELECT * FROM " + this->table + " WHERE 1 = 0;");
  //query.exec();
  //QSqlTableModel model;
  //model->record(this->table);
  //PROTECTED:model->setQuery(query);
  //QSqlRecord mrec = model->record();
  QSqlRecord mrec = this->colmeta();
  int ccnt = mrec.count();
  if (this->debug) {printf("cols: Got %d cols\n", ccnt);}
  QStringList anames;
  for (int i = 0;i < ccnt;i++) { anames.append(mrec.fieldName(i)); }
  return(anames);
}
/** Wrapper for getting DB Connection.
 * Could use QSqlDatabase::database(connid) directly, but this allows possible
 * variablity for getting the right connection.
 * Gets the connection by Connection ID (connid) to which this persister subscribed to.
 */
QSqlDatabase QStoredVariant::getconn() {
  return *QStoredVariant::dbh_sh;
  //return QSqlDatabase::database(this->connid);
}
