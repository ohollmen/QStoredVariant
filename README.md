# QCGI + StoredHash

- QCGI - A thin CGI module for parsing query paameters, etc.
- qstoredvariant.cpp - ORM Persister (QStoredVariant) written utilizing QVariant and QSql

## Dependencies / Prerequisites (QT4, QT5, QT6)

Install following packages on you Debian/Ubuntu dev environment (or equivalens on your non-Debian based distro)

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
Ubuntu 24.04 Dependency bugs: packages libqt6httpserver6 and libqt6websockets6 fail to deliver / create the basename version .so w/o version suffixes (e.g. libQt6WebSockets.so) on the filesystem and these have to be created manually (e.g.):
```
pushd /usr/lib/x86_64-linux-gnu/
ls -al libQt6Http* libQt6Web*
sudo ln -s libQt6HttpServer.so.6 libQt6HttpServer.so
sudo ln -s libQt6WebSockets.so.6 libQt6WebSockets.so
popd
```

## Development dependencies
```
sudo apt install cmake build-essential
# Code formatting
sudo apt install clang-format
# Test DB population / mods.
sudo apt install sqlite3
```


# Codebase Design / Structure

## Files

- qcgi - The CGI entrypoint executable (qcgi.cpp)
- conn.*.json - Connection configurations (JSON)
- install.py / install.j2 - Jinja 2 templating to create Apache virtualhost config.
- QWeb.cpp
- QStoredVariant

## Distro Transition 18.04 => 24.04

- libqjson-dev / libqjson0 "JSON data to QVariant objects" lib is not mor packaged into Debian / Ubuntu
  - By  Flavio Castelli (w. 28 Contributors), still exists on GitHub
  - Historical source: http://qjson.sourceforge.net/
  - Modern source: https://github.com/flavio/qjson - archived by the owner on Nov 17, 2025. It is now read-only.

## Qt Info refs

- Qt HTTP Server: https://doc.qt.io/qt-6/qthttpserver-index.html
  - Example colorpalette server: https://doc.qt.io/qt-6/qthttpserver-colorpalette-example.html
  - main app entrypoint file: https://doc.qt.io/qt-6/qthttpserver-colorpalette-main-cpp.html
  - Hello world example: https://doc.qt.io/qt-6/qthttpserver-simple-example.html

## Testing

Testing with small python based test suite:
```
# Initialize SQLite3 DB and table users.
make table
# Run server (with cmake built inary, from original build-time path)
export QCGI_CONFIG_FILE=./conn.testusers.json && ./build/httpserver &
# Run tests
tests/testusers_mods.py
```
