/** @file
 * QT Based Web application
 * @section debug Debugging
 * @code
 * export QUERY_STRING=act=do&name=Olli
 * ./qcgi.cgi
 * @endcode
 *
 * @section deps Dependencies
 * Must have installed
 * - libqtcore4
 * - libqt4-dev
 * - libqt4-sql
 * - libqjson0, libqjson-dev (Only for QT4)
 * - DB Drivers:
 *   - libqt4-sql-mysql
 *   - libqt4-sql-odbc
 *   - libqt4-sql-sqlite
 *   - libqt4-sql-tds
 
 * @section linkage Linkage
 * It seems Qt 4.6 creates linkage to X libraries (33 ldd deps).
 * Qt 4.8 seems to have fixed this (15 deps, no linkage to X).
 * 
 * @todo Field Plugins
 * @todo Router based on QRegExp (http://qt-project.org/doc/qt-4.8/qregexp.html)
 *   - route.add("", pnames, defaults)
 * # References
 * - https://stackoverflow.com/questions/22959848/how-to-use-qjson-library-in-qt
 */
#include <stdio.h>
#include <stdio.h>
//using namespace std;
#include <iostream> // cout

#include <QtCore>
#include <QtSql>
#include <QTableView>
// #include <QRegExp> // Not used

// QJson
//#include <qjson/qjson_export.h>
//#include <qjson/parser.h>
//#include <qjson/serializer.h>

#include "qstoredvariant.h"

#include "QWeb.h"
#include <router.h>

// #include <pcre.h>

// 

// Q_DECLARE_METATYPE(SDStreamEmbed)


// http://developer.qt.nokia.com/forums/viewthread/1208

// TODO: Fix pattern

QSqlDatabase dbinst;
/** Load content of a file into a QByteArray.
 * @param fname Filename for file to load
 * @return QByteArray (TODO: On empty file ?)
 * Caller should do following checks
 * @code
 * QByteArray str = loadfile("path/to/file.txt");
 * if (str.isEmpty()) {...}
 * // Could also test: if (str.isNull()) {...}
 * @endcode
*/
QByteArray loadfile(QString fname) {
   //char buf[1024] = {0};
   QByteArray json; // How to make this empty
   QFile jfile(fname); // Allows char * ?
   if (!jfile.exists()) {return(json);}
   bool ok = jfile.open(QIODevice::ReadOnly);
   if (!ok) { printf("File Not opened !\n"); return json; }
   // jfile.errorString()
   //jfile.read(buf, sizeof(buf)); // 
   json = jfile.readAll(); // read(jfile.size());
   // json.append (buf);
   //if (!fmt) {fmt = "QVariantMap"}
   //DEBUG: printf("%s", buf);
   // Close jfile ?
   jfile.close(); // ?
   return(json);
}
/** Load JSON content from a named file into QVariant.
 * The root of content is (by default) expected to be in QVariantMap (JSON Object).
 * TODO: Allow to specify expected type, default to QVariantMap.
 * @param fname File name for config file.
 * @param rootfmt Format of the QVariant topnode of JSON data structure. Likely "QVariantMap" or "QVariantList"
 * @return QVariant presenting the root of JSON data structure loaded. If the root of the QVariant data did not match
 * the rootfmt above, a cleared QVariant is returned.
 *
 * In any normal cases returned QVariant is likely to be:
 * - QVariantMap (JSON Object/Hash)
 * - QVariantList (JSON Array)
 * 
 * rootfmt parameter forces the returned root node to be in the format passed, Otherwise
 * a cleared QVariant is returned.
 * 
 * This can be checked outside by (also includes example of using as QVariantMap):
 * @code
 * QVariant conf = loadjsonconfig("/path/to/my.json");
 * if (conf.typeName() != "QVariantMap") {
 *    puts("File did not have a JSON Object");
 * }
 * // Now safely convert to QVariantMap
 * QVariantMap confmap = conf.toMap();
 * @endcode
 */
QVariant loadjsonconfig(QString fname, const char * rootfmt = "QVariantMap") { // const to silence compiler
   
   QVariant jsontree; // declare below ? Not due to return
   QByteArray jsonstr = loadfile(fname);
   if (jsonstr.isEmpty()) {return(jsontree);} // Test if any content is there
   //if () {}
   fprintf(stderr, "Got %lld B of JSON from '%s'\n", jsonstr.size(), fname);
   bool ok;
   // See: https://uwekorn.com/2014/05/29/qjson-wrapper.html - Replace QJson with Qt's own JSON handling in Qt5
   // https://github.com/xhochy/qjson-qt5json-wrapper
   // https://forum.qt.io/topic/51045/solved-problems-parsing-a-json-resulting-qjsondocument-always-empty-null/20
   // #ifdef IN_QT5
   // jsontree = QJsonWrapper::parseJson(jsonstr, &ok); // GitHub Wrapper
   QJsonParseError error;
   QJsonDocument doc = QJsonDocument::fromJson( jsonstr, &error );
   if (error.error) { fprintf(stderr, "Error parsing JSON: %s\n", error.errorString().toLatin1().data()); return jsontree; }
   jsontree = doc.toVariant(); // jsontree is QVariant (empty, unpopulated before this)
   /*
   #else
   // Legacy
   QJson::Parser parser;
   jsontree = parser.parse (jsonstr, &ok);
   // Seems N/A:  parser.errorMessage().text().toAscii().data()
   // Failed - clear Q variant (sets it to "type Invalid and frees up any resources used")
   if (!ok) {printf("Variant map parsing failed");jsontree.clear();return(jsontree);}
   #endif
   */
   // printf("Parsed: %s", jsonstr.data());
   // TODO: allow other types as well
   if (strcmp(jsontree.typeName(), rootfmt)) {printf("Faulty type\n");jsontree.clear();return(jsontree);}
    printf("Got Variant of type: %s", jsontree.typeName()); // Should say 'QVariantMap'
   return(jsontree);
}

/** Open Connection based on connection config in QVariantMap passed here.
 * Must Contain members:
 * - host - Hostname of the database server
 * - dbname - DB name
 * - userid - username to autheticate as
 * - passwd - password to autheticate with
 * 
 * Optional:
 * - connid - Connection ID label (as supported by QSqlDatabase::addDatabase())
 * - dbtype (mysql, sqlite, db2, psql, odbc, oci)
 * 
 * Notes:
 * - Postgres is often labeled "pgsql" elswhere, check the spelling.
 * - dbtype "tds" (QTDS) is not supported after Qt 4.7 - use ODBC
 * - For odbc (QODBC) the database name in dbname must be DSN, DSN filename or full DSN string
 *   - e.g. "MyAPP", "/etc/odbc.ini" (?) or "DRIVER=..."
 * - For SQLite3, set "dbname" to DB filename (.sqlite) - preferring absolute filename.
 * - To use ODBC in Debian - must install dependency libqt4-sql-odbc
 * - To use users private ".odbc.ini", the file must reside in users homedir (e.g. for a webapp
 *   webapp users homedir, not developers).
 * 
 * @param conf DB Connection config QVariantMap with members listed above
 * @return pointer to QSqlDatabase DB Connection.
 * 
 * @see http://qt-project.org/doc/qt-4.8/qsqldatabase.html
 * @see http://doc.trolltech.com/4.2/plugins-howto.html
 */
QSqlDatabase * openconnection (QVariantMap conf) { // QVariant conf or QMap<QString, QVariant> conf.
   // Loop Via Connections
   if (conf.isEmpty())  {puts("conf is empty !");return(NULL);}
   if (conf.size() < 4) {puts("not enough info (keys) for conn !");return(NULL);}
   
   QString dbtype("QMYSQL"); // Default
   // TODO: make uppercase (toUpper), prefix w. 'Q'
   if (conf.contains("dbtype")) {
      dbtype = "Q" + conf.value("dbtype").value<QString>().toUpper();
      //DEBUG:printf("Set DB type to: %s\n", dbtype.toAscii().data());
   }
   QString connid("c1"); // Should have Default ?
   
   // Support connection identifier ?
   if (conf.contains("connid")) { connid = conf.value("connid").value<QString>(); }
   // else {  }
   dbinst = QSqlDatabase::addDatabase(dbtype, connid);
   QSqlDatabase * db = &dbinst;
   // http://qt-project.org/doc/qt-4.8/qvariant.html#value
   //  QString s = v.value<QString>();
   db->setHostName(conf.value("host").value<QString>());
   db->setDatabaseName(conf.value("dbname").value<QString>());
   db->setUserName(conf.value("userid").value<QString>());
   db->setPassword(conf.value("passwd").value<QString>());
   if (conf.contains("port")) { db->setPort (conf.value("port").value<int>()); }
   // DB backend specific Key-Val Options (TODO: take from "dbopts")
   //db.setConnectOptions("CLIENT_SSL=1;CLIENT_IGNORE_SPACE=1");
   bool ok = db->open();
   // Throw Exception ???
   if (!ok) {printf("openconnection: NOT ok: %s\n", db->lastError().text().toLatin1().data());return(NULL);}
   if (!db->isValid()) {puts("DB NOT VALID");return(NULL);}
   if (!db->isOpen ()) {puts("DB NOT OPEN");return(NULL);}
   return(db);
}
/** Construct shp from JSON / QVariant info.
 * Does not take care of any kind of DB connectivity, but creates a QStoredVariant extracting 
 * table,pkey and autoid from QVariantMap config object.
 * 
 * @param conf - Config node with table, pkey, autoid
 * @return QStoredVariant persister.
*/
QStoredVariant shp_from_json(QVariantMap conf) {
   QStoredVariant shp; // Construct _after_ getting all mandatory comps ?
   QString table = conf.value("table").value<QString>();
   QString autoid = conf.value("autoid").value<QString>(); // int ?
   QStringList pkey = conf.value("pkey").value<QStringList>(); // QList (no type) would not work
   if (! table.isEmpty() && ! autoid.isEmpty() && ! pkey.isEmpty()) {
      bool ok;
      shp.table = table;
      shp.autoid = autoid.toInt(&ok, 10);
      // clear table name on errors (!). TODO: Signal in some other way ?
      if (!ok) { shp.table.clear();return(shp); } // How to reset / empty shp
      if (!pkey.count() > 0) { shp.table.clear();return(shp); } // No primary keys !
      shp.pkey = pkey;
   }
   return(shp);
}
/** Create a Pool of QStoredVariant persisters based on configuration as QMap.
 * @param confarr - (JSON/Qvariant) Array of QStoredVariant config nodes (with table,pkey,autoid)
 * @return Pool of persisters (w/o connections). If confarr was unusable, Pool will be empty.
 */
QMap<QString, QStoredVariant> get_persisters(QList<QVariant> confarr) { // QList<QVariantMap>
  QMap<QString, QStoredVariant> pool;
  if (confarr.isEmpty()) { return pool; }
  int cnt = confarr.size(); // .count()
  printf("get_persisters: %d persister items\n\n", cnt);
  //for (int i = 0; i < cnt; ++i) {
  QList<QVariant>::iterator i;
  for (i = confarr.begin(); i != confarr.end(); ++i) {
    //OLD:QVariantMap it = confarr.at(i); // list.value(i), at() is faster per doc.
    // QVariant it_v = confarr.at(i);
    QVariant it_v = *i;
    if (!it_v.isValid()) { printf("Variant Not Valid\n");continue; }
    if (it_v.type() != QVariant::Map) { printf("Not Correct type (Is: %d, %s)", it_v.type(),  QVariant::typeToName(it_v.type())); continue; }
    QVariantMap it = it_v.toMap();
    if (it.isEmpty()) { printf("VariantMap Empty\n");continue; }
    QStoredVariant shp = shp_from_json(it);
    if (shp.table.isEmpty()) { printf("Tabname Empty\n"); continue; } // Could not be converted
    pool.insert(shp.table, shp); // Must clone key ?
  }
  return pool; // Goes to static ... QStoredVariant::persisters. Return count ?
}
/** Get Persister for a table by table name (from QStoredVariant static pool).
 * @param table - Table name
 * @return SHP Persister (of type QStoredVariant)
 * 
 */
QStoredVariant get_persister(QString table) {
  printf("Lookup connection for table: '%s'\n", table.toLatin1().data());
  QStoredVariant shp = QStoredVariant::persisters.value(table);
  //if (!shp.connid) { printf("SHP Missing connid !\n"); return shp; }
  // Check QSqlDatabase 
  // if (!shp.dbh.isValid()) { printf("get_persister: shp missing connection for \"%s\" (Not valid)\n", shp.table.toLatin1().data() ); }
  return shp;
}
/** Set or refresh (shared) connection on all individually.
* @param conn - QSql connection to database (must be a valid connection - cheked here)
* @return 0 for success, vals > 1 for errors.
*/
int peristerpool_setconn(QSqlDatabase conn) {
  if (!conn.isValid()) { printf("peristerpool_setconn - Connection to share is not valid !");return 1; }
  QMapIterator<QString, QStoredVariant> i(QStoredVariant::persisters);
  while (i.hasNext()) {
    i.next();
    // cout << i.key() << ": " << i.value() << endl;
    //  error: passing ‘const QSqlDatabase’ as ‘this’ argument discards qualifiers [-fpermissive]
    // i.value().dbh = conn; // error: passing ‘const QSqlDatabase’ as ‘this’ argument discards qualifiers [-fpermissive]
    QStoredVariant shp = i.value();
    shp.dbh = conn;
    printf("peristerpool_setconn: For table=%s, autoid=%d, conn = %s\n", shp.table.toLatin1().data(), shp.autoid, conn.isValid() ? "ok" : "NOT ok");
  }
  return 0;
}
int peristerpool_setconnid(QString connid) {
  if (connid.isEmpty()) { return 1; }
  QMapIterator<QString, QStoredVariant> i(QStoredVariant::persisters);
  while (i.hasNext()) {
    i.next();
    QStoredVariant shp = i.value();
    shp.connid = connid;
  }
  return 0;
}
/** Get the global / default connection from persister pool (not from individual table persister) */
QSqlDatabase getconn() {
   return * QStoredVariant::dbh_sh;
   //return QSqlDatabase::database(connid);
}
// Todo: Have indices of pk fields in userdata (QList<int>), pick them up from QSqlRecord
// QVariant value ( int index ) const
// QVariant value ( const QString & name ) const
QString testplugin_pk2x(QString * str, QSqlRecord * rec) { // userdata
   //QStoredVariant* shp =  (QStoredVariant*)userdata;
   //rec.value(i)
   return QString(QString("<a href=\"?act=single&recid=") + *str + QString("\">") + *str + QString("</a>") ); // 
}
/** Create a Qmap keyed by query model filed names.
* Values will be QVariant:s containing ...
*/
QMap<QString,QVariant> QVariantMap_populate(QSqlQueryModel * model) {
   // Note: this seems to be of same type as db.record(table)
   QSqlRecord rec = model->record(0);
   int ccnt  = rec.count();
   QMap<QString, QVariant> obj; // This *could* be ordered collection.
   for (int fi=0;fi < ccnt;fi++) {
      QString name = rec.fieldName(fi);
      QVariant value = rec.value(fi); // QString str ... toString()
      obj.insert(name, value);
      
   }
   return(obj);
}

/** Create QVariantList out of a QSql resultset contained in QSqlQueryModel.
 * @param model Qt (Core/SQL) QSqlQueryModel from an earlier DB Query.
 * @return Qlist of QVariants (aka QVariantList) in "Array of Objects" format.
 * @todo Optimize and "cache" QSqlRecord columns
 */
//QVariantList
QList<QVariant> QVariantList_populate(QSqlQueryModel * model) {
   QVariantList list; // Synonym for QList ( const QList<T> & other )  QList<QVariant>.
   if (!model) {return(list);} // throw
   QSqlRecord mrec = model->record();
   int rcnt = model->rowCount();
   int ccnt = mrec.count();
   QList<QString> attrlist;
   // Must be Qt > 4.6 to have reserve()
   // #ifdef HAVE_RESERVE
   list.reserve(rcnt); // Pre-extend this to match result set size (to avoid constant re-alloc)
   attrlist.reserve(ccnt);
   // #endif
   
   
   for (int j=0;j < ccnt;j++) {attrlist.append(mrec.fieldName(j));}
   for (int i=0;i<rcnt;i++) {
      QSqlRecord rec = model->record(i);
      QVariantMap jrec; // Can we create this with predefined keys ?
      // foreach fields
      for (int j=0;j < ccnt;j++) {
         QVariant val = rec.value(j); // 
         jrec.insert(attrlist[j], val);
      }
      list.append(jrec);
   }
   return(list);
}
// Aim to get QVariantMap ; //  QMap<QString, QVariant>.
//QString attrn = rec.fieldName(j);jrec.insert(attrn, val); // Pre-populate these ?

// Declaration of static ... MUST be outside main
//QMap<QString, QStoredVariant> QStoredVariant::persisters;
//QSqlDatabase * QStoredVariant::dbh_sh;


int dbapp_init() {
   char * connfname = getenv("QCGI_CONFIG_FILE");
   if (!connfname) { printf("Config filename not given in env. var QCGI_CONFIG_FILE.\n"); return 1; }
   QString connfile(connfname);
   fprintf(stderr, "Loading config '%s' ...\n", connfname);
   QVariant confv = loadjsonconfig(connfile);
   fprintf(stderr, "Loaded config ... done\n");
   //DOESNOTWORK:cout << confv.toString() << "\n\n\n<hr >\n";
   QVariantMap conf = confv.toMap();
   // Extract persisters
   // QVariant shpconfarr_qv = conf.value("tables");
   // QList<QVariant> shpconfarr_qv = conf.values("tables");
   QVariant v = conf.value("tables");
   QList<QVariant> list = v.toList();
   if (!list.count()) { return 2; }
   //printf("Got %d (shp) table ents to set persisters for\n", list.count());
   // printf("Got: %s in tables\n", shpconfarr_qv[0].typeName().toLatin1.data());
   //QList<QVariantMap> shpconfarr = shpconfarr_qv.toList();
   // QMap<QString, QStoredVariant> QStoredVariant::persisters;
   //exit(1);
   // QStoredVariant::persisters = get_persisters(shpconfarr_qv);
   QStoredVariant::persisters = get_persisters(list);
   QSqlDatabase * db = openconnection(conf);
   QStoredVariant::dbh_sh = db;
   if (!db || !db->isOpen()) {puts("Not Connected: " + db->lastError().text().toLatin1() + "\n"); return 3; }
   fprintf(stderr, "Connected by connid = %s\n", db->connectionName().toLatin1().data());
   // Set Connections (on pool)
   //OLD: int err = peristerpool_setconn(*db);
   int err = peristerpool_setconnid(db->connectionName()); //    conf.value("connid").value<QString>()
   if (err) { printf("Something wrong setting the connections (conn or connid)\n");return 1; }
   printf("Pers.Pool with %lld persisters\n", QStoredVariant::persisters.count());
   return 0;
}

int handle_qweb_listview (QCGI * q) { // WREQ * wreq
  QStoredVariant shp = get_persister("users"); // Reports missing persister db conn
  shp.dbh = getconn(); // shp.connid
  QSqlDatabase * db = &(shp.dbh);
  // if (!db || !db->isOpen()) {puts("Database not in shape");}
  // QTableView * view
  int allcnt = shp.count();
  //cout << "Ents in DB:" + allcnt;
  fprintf(stderr, "Ents (from shp.count()): %d\n", allcnt);
  
  bool hasqsize = db->driver()->hasFeature(QSqlDriver::QuerySize);
  fprintf(stderr, "hasqsize: %d\n", (int)hasqsize);
  QString filter(""); // DUMMY  for now !! take from params !
  QSqlQueryModel * model = shp.loadset(&filter); // &shp
  
  
  //if (q->param("fmt")) { // && 
     // JSON Output
     // Moved to: handle_listjson (See below)
    // return 0;
     
     //QJson::Serializer serializer;
     // serializer.setIndentMode(); // NEWER QJson ?
     //QByteArray json = serializer.serialize(list); // , &ok
     //cout << "<pre>" << json << "</pre>";
  //}
  //else {
     // Col Headings 0...n ("Name", "Salary")
     // Col indices are queriable from sampled record: int indexOf ( const QString & name )
     //model->setHeaderData(0, Qt::Horizontal, QObject::tr("Entry ID"), Qt::DisplayRole);
     model->setHeaderData(1, Qt::Horizontal, QObject::tr("User Name"), Qt::DisplayRole);
     model->setHeaderData(2, Qt::Horizontal, QObject::tr("Emp. Number"), Qt::DisplayRole);
     QWebview::tableview(model);
     // 
     //cout << "<a href=\"?act=list&fmt=json\">JSON Output</a>\n";
     printf("<a href=\"?act=listjson\">JSON Output</a>\n");
  //}
  // 
  return(0);
}

int handle_listjson(QCGI * q) {
  QStoredVariant shp = get_persister("users"); // q->params("ot");
  
  // if (!shp.isValid()) { printf();}
  shp.dbh = getconn(); // shp.connid
  QSqlDatabase * db = &(shp.dbh);
  QString filter(""); // DUMMY  for now !! take from params !
  QSqlQueryModel * model = shp.loadset(&filter); // &shp
  QVariantList list = QVariantList_populate(model);
  q->json(list);
  return 0;
}
/** Produce a details / single entry view.
 */
int handle_qt_singleview (QCGI * q) { // WREQ * wreq
  char * otype = "users";
  QStoredVariant shp = get_persister(otype);
  QString * id = q->param("recid");
  if (id->isNull() || id->isEmpty()) {printf("No Recid !");return(0);}
  //printf("Print single entry: %d", 1000); // id->toLatin1()
  // cout << "Entry ID: " << id->toLatin1();
  // QSqlDatabase * db = QSqlDatabase::database("c1"); // "c1"
  shp.dbh = getconn(); // shp.connid
  QSqlQueryModel * model = shp.load(*id); // &shp, 
  if (!model) {fprintf(stderr, "No model for the single item !");return(1);}
  /////////////////////////////////////
  int rcnt = model->rowCount();
  if (rcnt != 1) {printf("Need Exactly one record");return(0);} // cout << "Need Exactly one record";
  if (q->param("fmt")) {
    QMap<QString,QVariant> obj = QVariantMap_populate(model);
    q->json(obj);
    return 0;
    //QJson::Serializer serializer;
    //QByteArray json = serializer.serialize(obj); // , &ok
    //cout << "<pre>" << json << "</pre>";
  }
  else { QWebview::showsingle(model); }
  return(0);
}
/** Make an ORM Create/Insert into a table.
 */
int handle_store(QCGI * q) { // WREQ * wreq
  // char * actid = wreq_actid(wreq);
  char * otype = "users";
  QStoredVariant shp = get_persister(otype);
  shp.dbh = getconn();
  // Must have ID
  QString * id = q->param("recid");
  // char * actid = wreq_param(wreq, "recid");
  // Convert params to QMap (param uses QHash, convert to QMap)
  QMap<QString, QString> map = q->parammap();
  QStringList ids("666");
  shp.insert(map);
  //shp.update(map, ids);
  return(0);
}
/** Generate a new/edit form.
 */
int handle_form(QCGI * q) {
  QStoredVariant shp = get_persister("users");
  shp.dbh = getconn();
  QStringList cols = shp.cols();
  QTextStream cout(stdout, QIODevice::WriteOnly);
  cout << "<table>";
  cout << "<input type=\"hidden\" name=\"act\" value=\"\" />\n";
  cout << "<input type=\"hidden\" name=\"recid\" value=\"\" />\n";
  for (int i = 0;i < cols.size();i++) {
     cout << "<tr><td>" << cols[i] << "</td><td><input type=\"text\" name=\"" + cols[i]+"\" value=\"\"></td></tr>\n";
  
  }
  cout << "</table>";
  return 0;
}
//#ifdef NONE
ACT actions[] = {
  {.actid="list",   .rurl="", .re=0, .method_flags=0, .hdlr=WEBHDLR(handle_qweb_listview)},
  // handle_listjson
  {.actid="listjson",.rurl="", .re=0, .method_flags=0, .hdlr=WEBHDLR(handle_listjson)},
  {.actid="single", .rurl="", .re=0, .method_flags=0, .hdlr=WEBHDLR(handle_qt_singleview)},
  {.actid="store",  .rurl="", .re=0, .method_flags=0, .hdlr=WEBHDLR(handle_store)},
  {.actid="form",   .rurl="", .re=0, .method_flags=0, .hdlr=WEBHDLR(handle_form)} //,
  //{.actid="", .rurl="", .re=0, .method_flags=0, .hdlr=NULL}
};
//#endif

// QWidget: Must construct a QApplication before a QPaintDevice
int main (int argc, char ** argv) {
   // This does help in getting output out in sequence
   setvbuf(stdout, NULL, _IONBF, 0);
   QTextStream cout(stdout, QIODevice::WriteOnly);
   printf("Content-type: text/html\n\n");
   int foo = 0;
   //if (!qss) {qss = (char*)"";}
   QString defact = QString("list");
   QCGI * q = new QCGI();
   q->initreq(defact);
   fprintf(stderr, "Done initing request\n\n");
   //pcre *re; const char *error; int erroffset; // PCRE Vars
   //re = pcre_compile("/crud/(\w+)", 0, &error, &erroffset, NULL);
   //if (!re) { printf("PCRE compilation failed at offset %d: %s\n", erroffset, error); return 1; }

   QString act = q->act;
   
   dbapp_init();
   fprintf(stderr, "Done initing DB\n\n");
   ///////////////// ACTIONS INIT //////////////
   //ACT ** actions_init_AOS(ACT actions[], int actcnt) {
   ACT * actions_p[100] = {NULL};
   int i = 0;
   int actcnt = (sizeof(actions)/sizeof(ACT));
   for (i=0;i< actcnt;i++) { actions_p[i] = &(actions[i]); }
   int rerr = router_init(actions_p);
   //  return actions_p;
   //}
   printf("Done initing router: %d\n\n", rerr);
   ACT * curract = router_find_action(actions_p, act.toLatin1().data() );
   printf("Got Action: %s, Mapped to Action node: %lu\n\n", ( ! act.isEmpty() ? act.toLatin1().data() : "N/A"), (long unsigned)curract);
   int err;
   if (curract && curract->hdlr) {
     err = (*curract->hdlr)(q);
     fprintf(stderr, "Got dispatched nicely !!!\n");
   }
   printf("Request return status: err=%d\n\n", err);
   return 0;
    

}


   //QWebApp * app = new QWebApp(); // &foo, NULL, foo
   //QWebApp app; // with parens Creates non-class type
   //app->setApplicationName ("Account Browser"); // setApplicationVersion 
   //char * rmeth = getenv("REQUEST_METHOD");
   //char * qss = getenv("QUERY_STRING");
   // char * pinfo = getenv("PATH_INFO");
   // SCRIPT_NAME
   //CONTENT_LENGTH
   //CONTENT_TYPE
   
#ifdef OLD
   // readparam() // Either GET (QUERY_STRING) or POST body
   QHash <QString, QString*> * para = q->parseparam(qss);
   //puts("<pre>");q->dump();puts("</pre>");
   // ->toStdString()
   
   QString * act = q->param("act");
   if (!act) {act = defact;} // Fix memleak NOT: delete(defact);defact = NULL;
   
   // qDebug()
   //cout << "Action is " << *act << "\n";
   // 
   //printf("<a href=\"?act=store&name=Olli+Hollmen&address=Boyle\">Click</a>\n");
#endif

   /////////////// LEGACY (end-of-main) ///////////////////////////
   /*
   // QStringList pkey;
   QString filter(""); // Empty string. NULL String is also empty
   
   if (act == "list") {
      // cout << "Searching all w. filter: " <<  filter.toLatin1();
      handle_qweb_listview (q);
   }
   else if (act == "single") { handle_qt_singleview (q); }
   else if (act == "store") { handle_store(q); }
   else if (act == "form") {
      
   }
   return(0);
   */

//
   //QString connfile("conn.acct.json"); // ACCT
   //QString connfile("conn.ftplog.json"); // FTPLOG
   //QString connfile("conn.people.json"); // PEOPLE
   //QString connfile("conn.site.json"); // SITE
//#define ACCT 1
//#define FTPLOG 1
//#define PEOPLE 1
//#define SITE 1
/*
#define DCIM 1
#ifdef ACCT
   QString table("T_SiteMap"); // T_SetupJobs,T_SiteMap
   pkey << "SiteId"; // SiteId,JobId,
#elif FTPLOG
    QString table("replog");
    pkey << "now" << "level"; // ISO TIme (!)
    // filter += " WHERE uid = 'ohollmen' LIMIT 200";
    filter.append(" WHERE uid = 'ohollmen' LIMIT 200");
#elif PEOPLE
    QString table("peopleres");
    pkey << "userid";
    filter.append("  LIMIT 200"); // WHERE cc = ''
#elif SITE
   QString table("T_Site");
   pkey << "SiteId";
   // filter.append("  LIMIT 200"); // NO NEED
#elif DCIM
   QString table("users");
   pkey << "userid";
   // filter.append("  LIMIT 200"); // NO NEED
#endif
   // Create single shp (Not sufficient for real app)
   // QStoredVariant shp(table, pkey, *db);
   //shp.debug = 1;
*/
