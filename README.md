# QStoredVariant and CRUD HTTPServer

QStoredVariant is a minimalistic ORM / CRUD Persister based on QT QSqlDatabase and QVariant.
It enables easy database create,retrieve,update,delete (CRUD) persistence with simple JSON configuration.
It ships with small (QT QHttpServer based) embedded CRUD/ REST webserver that bridges REST/HTTP to
QStoredVariant functionality.

<!-- - QCGI - A thin CGI module for parsing query parmeters, etc. -->
- **qstoredvariant.cpp** - ORM Persister (QStoredVariant) written utilizing QVariant and QSql
- **httpserver.cpp** - embedded CRUD HTTP server

## Dependencies / Prerequisites (QT4, QT5, QT6)

Install following packages on your Debian/Ubuntu dev environment (or equivalents on your
non-Debian based distro):

```
# QT4
sudo apt-get install libqjson0 libqjson-dev
sudo apt-get install libqt4-dev libqt4-sql libqt4-sql-mysql
# QT5
sudo apt install qtbase5-dev libqt5core5a libqt5sql5 libqt5sql5-mysql libqt5sql5-sqlite
# QT6 (Also: libqt6core5compat6) Also qt6-tools-dev (TODO: libqt6httpserver6) Ubuntu 24.04 Qt: 6.4.2
# qt6-base-dev brings in: libqt6core6t64 libqt6sql6t64 qmake6
sudo apt install qt6-base-dev   libqt6sql6-mysql libqt6sql6-sqlite
sudo apt install libqt6httpserver6 qt6-httpserver-dev qt6-websockets-dev
```

<!--
Ubuntu 24.04 Dependency bugs: packages libqt6httpserver6 and libqt6websockets6 fails
to deliver / create the basename version .so w/o version suffixes (e.g. libQt6WebSockets.so)
on the filesystem and these have to be created manually (e.g.):
```
pushd /usr/lib/x86_64-linux-gnu/
ls -al libQt6Http* libQt6Web*
sudo ln -s libQt6HttpServer.so.6 libQt6HttpServer.so
sudo ln -s libQt6WebSockets.so.6 libQt6WebSockets.so
popd
```
-->

## Development dependencies
```
# Build tools
sudo apt install cmake build-essential
# Code formatting, DB population / mods, Document generation
sudo apt install clang-format sqlite3 doxygen libcriterion-dev
```

## Building the QStoredVariand and REST/CRUD httpserver

Execute the cmake based build by calling the cmake target of (legacy) Makefile `make qmake` or
issue the raw command behind the qmake target (idiomatic sequence of building about any cmake SW project):

```
rm -rf ./build/* && mkdir -p build && cd build && cmake .. && make && cd ..
```

## Testing the QStoredVariant via CRUD HTTPServer

Testing with small python based test suite:
```
# Initialize SQLite3 DB (in /tmp, locals filesystem) and table users.
make table
# Run CRUD HTTP server (with cmake built binary, from original build-time path)
export QCGI_CONFIG_FILE=./conn.testusers.json && ./build/httpserver &
# Run (Python) over-the-http tests
tests/testusers_mods.py
```

<!--
# Codebase Design / Structure

## Files

- qcgi - The CGI entrypoint executable (qcgi.cpp)
- conn.*.json - Connection configurations (JSON)
- install.py / install.j2 - Jinja 2 templating to create Apache virtualhost config.
- QWeb.cpp
- QStoredVariant
-->

## History of QStoredHash

- Created 2012 for QT4 as ORM mirroring CPAN StoredHash module (by same author) and basically test
  "how hard would it be to implement same in a systems / low level language (C++)". QT was chosen because
  it had (still has) the nice high level QSqlDatabase supporting multiple backends (MySQL, SQLite,
  PostgreSQL, ...).
- Ported to QT5 2018 (with ease)
- Ported to QT6 2026 (with ease again, gave up the libqjson in favor of the QT built-in JSON parser classes)

## Distro Transition Ubuntu 18.04 => 24.04 (QT5 => QT6)

- libqjson-dev / libqjson0 "JSON data to QVariant objects" lib is no more packaged into Debian / Ubuntu
  - By  Flavio Castelli (w. 28 Contributors), still exists on GitHub (but archived)
  - Historical source: http://qjson.sourceforge.net/
  - Modern source: https://github.com/flavio/qjson - archived by the owner on Nov 17, 2025. It is now read-only.
- Discontinued libqjson support in favor of QT-native QJsonDocument

## Qt Info refs

- Qt HTTP Server: https://doc.qt.io/qt-6/qthttpserver-index.html
  - Example colorpalette server: https://doc.qt.io/qt-6/qthttpserver-colorpalette-example.html
  - main app entrypoint file: https://doc.qt.io/qt-6/qthttpserver-colorpalette-main-cpp.html
  - Hello world example: https://doc.qt.io/qt-6/qthttpserver-simple-example.html

