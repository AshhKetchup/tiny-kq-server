#include <iostream>
#include <string>
using namespace std;
class Logger {
public:
  enum class lvl { INFO, WARNING, ERROR };

  static Logger &Instance() {
    static Logger instance;
    return instance;
  }
  void info(string msg) { cout << "[info]" << msg << endl; }
  void error(string msg) { cout << "[error] " << msg << endl; }
  void warning(string msg) { cout << "[warning] " << msg << endl; }
};
