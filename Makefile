# Traditional Makefile for QT-based CGI
# # Installing dependencies
# Lot of dependencies can be found by searching APT: libqt4
#     # Qt Development
#     sudo apt-get install --no-install-recommends libqt4-dev
#     # Qt Database
#     sudo apt-get install libqt4-sql libqt4-sql-mysql libqt4-sql-sqlite
#     # JSON / libqjson
#     sudo apt-get install libqjson0 libqjson-dev
# http://qjson.sourceforge.net/
# # QT 5 Deps
# Info from: https://askubuntu.com/questions/508503/whats-the-development-package-for-qt5-in-14-04
# https://docs.google.com/spreadsheets/d/16ycob0pe97H0Bz70WWXgx1-wNp6cVr1OcdQFaf5N7s8/edit?usp=sharing
#      sudo apt-get install --no-install-recommends  qtbase5-dev
#      sudo apt-get install --no-install-recommends  libqt5sql5-mysql libqt5sql5-psql
# # Notes on early Debian (squeeze)
# - QJson is available as (packaged) version 0.7.1-1
# - Qt QList (4:4.6.3-4+squeeze1, i.e Qt 4.6) does NOT have reserve() method.
# man freetds.conf
# client charset ISO-8859-1
# dump /tmp/freetds.log append
# tds version 7.0

# QT4
QTBASE4=/usr/include/qt4/
QTINC=-I$(QTBASE4) -I$(QTBASE4)/Qt -I$(QTBASE4)/QtCore -I$(QTBASE4)/QtGui/
# LDFLAGS empty is OK for 4 (or default). -fPIC for CFLAGS does not seem to be necessary
CFLAGS=-fPIC -I.
LDFLAGS=
QTLIBS=-lQtCore -lQtSql  -lQtCore
# QT5
# Headers: /usr/include/x86_64-linux-gnu/qt5
# QtWidgets needed for QTableView
QTBASE5=/usr/include/x86_64-linux-gnu/qt5
QTINC=-I$(QTBASE5) -I$(QTBASE5)/Qt -I$(QTBASE5)/QtCore -I$(QTBASE5)/QtSql/ \
-I$(QTBASE5)/QtGui/ -I$(QTBASE5)/QtWidgets
# these are Not dirs: -I$(QTBASE5)/QtWidgets/QAction -I$(QTBASE5)/QtWidgets/QActionGroup -I$(QTBASE5)/QtWidgets/QTableView
CFLAGS=-DIN_QT5 -fPIC
LDFLAGS=-L/usr/lib/x86_64-linux-gnu/
QTLIBS=-lQt5Core -lQt5Sql  -lQt5Core
# QT6
QTBASE6=/usr/include/x86_64-linux-gnu/qt6
# Note: Need fix: sudo ln -s /usr/lib/x86_64-linux-gnu/libQt6HttpServer.so.6 /usr/lib/x86_64-linux-gnu/libQt6HttpServer.so
QTINC=-I$(QTBASE6) -I$(QTBASE6)/Qt -I$(QTBASE6)/QtCore -I$(QTBASE6)/QtSql/ -I$(QTBASE6)/QtGui/ -I$(QTBASE6)/QtWidgets -I$(QTBASE6)/QtNetwork -I$(QTBASE6)/QtHttpServer
CFLAGS=-fPIC
# find /usr/lib -name '*libQt6*'
QTLIBS=-lQt6Core -lQt6Sql  -lQt6Core -lQt6Network -lQt6HttpServer
# For SQLite3 on NFS (with ver. > 3.7.0+) .. as first arg
SQ3OPTS="file:sql/testusers.sqlite3?vfs=unix-dotfile"
# SQ3_PATH=sql
SQ3_PATH=/tmp
all: shp qweb
	# 
	g++ $(QTINC) $(CFLAGS) -I. -c qcgi.cpp
	# Link. Need library path for version of QT (QT 5) usr/lib/x86_64-linux-gnu/
	# Example: /usr/lib/x86_64-linux-gnu/libQt5Core.so.5
	# QT4 -lQtGui <= Not needed
	# Eliminated w. QT6: -lqjson
	g++ $(LDFLAGS) -o qcgi qcgi.o qstoredvariant.o QWeb.o router.o $(QTLIBS)  -lpcre
	#OLD:  QT5. -lQt5Gui
	#OLD: g++ $(LDFLAGS) -o qcgi qcgi.o qstoredvariant.o QWeb.o $(QTLIBS) -lqjson -lpcre
shp:
	g++ $(QTINC) $(CFLAGS) -c qstoredvariant.cpp
qweb:
	g++ $(QTINC) $(CFLAGS) -c QWeb.cpp
	g++ $(QTINC) $(CFLAGS) -I. -c router.c
newweb:
	# NEW: QHttpServer CRUD example
	g++ $(QTINC) $(CFLAGS) -I. -c qstoredvariant.cpp
	g++ $(QTINC) $(CFLAGS) -I. -c crudhdlrs.cpp
	g++ $(QTINC) $(CFLAGS) -I. -c httpserver_test.cpp
	g++ $(LDFLAGS) -o httpserver httpserver_test.o crudhdlrs.o qstoredvariant.o $(QTLIBS)
cmake:
	rm -rf ./build/* && mkdir -p build && cd build && cmake .. && make && cd ..
find:
	#find /usr/include -name "QtCore*" | xargs ls -al
	find /usr/lib -name "libQ*"
docs:
	doxygen .doxygen.conf
docsview:
	cd doxy_docs/html/ && python3 -m http.server && cd ../..
clean:
	rm -f *.o *.a qcgi httpserver
	rm -rf ./build/
table:
	cat sql/testusers.schema.sql | sqlite3 $(SQ3_PATH)/testusers.sqlite3
	ls -al sql/
	echo ".schema" | sqlite3 $(SQ3_PATH)/testusers.sqlite3
	echo "DELETE FROM users" | sqlite3 $(SQ3_PATH)/testusers.sqlite3
	echo "DELETE FROM sqlite_sequence WHERE name='users'" | sqlite3 $(SQ3_PATH)/testusers.sqlite3
	# OR: UPDATE sqlite_sequence SET seq = 0 WHERE name = 'users'
	cat sql/someusers.data.sql | sqlite3 $(SQ3_PATH)/testusers.sqlite3
	echo "SELECT * FROM users" | sqlite3 $(SQ3_PATH)/testusers.sqlite3
showtable:
	echo "SELECT * FROM users" | sqlite3 $(SQ3_PATH)/testusers.sqlite3
