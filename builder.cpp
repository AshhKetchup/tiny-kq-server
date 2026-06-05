#include "logger.cpp"
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
using namespace std;
class HttpRequest {
private:
  string url;            // required
  string method = "GET"; // required
  map<string, string> headers;
  map<string, string> queryParams;
  string body;
  int timeout = 50; // required

  // Private constructor - can only be accessed by the Builder
  HttpRequest() {}

public:
  friend class HttpRequestBuilder;

  // Method to execute the HTTP request
  void execute() {
    Logger::Instance().info("executing request");

    if (!queryParams.empty()) {
      Logger::Instance().info("query params:");
      for (const auto &param : queryParams) {
        cout << "  " << param.first << "=" << param.second << endl;
      }
    }

    Logger::Instance().info("headers:");
    for (const auto &header : headers) {
      cout << "  " << header.first << ": " << header.second << endl;
    }

    if (!body.empty()) {
      Logger::Instance().info("body: \n " + body);
    }
  }
};

class HttpRequestBuilder {
private:
  HttpRequest req;

public:
  // Method chaining
  HttpRequestBuilder &withUrl(const string &u) {
    req.url = u;
    return *this;
  }

  HttpRequestBuilder &withMethod(string method) {
    req.method = method;
    return *this;
  }

  HttpRequestBuilder &withHeader(const string &key, const string &value) {
    req.headers[key] = value;
    return *this;
  }

  HttpRequestBuilder &withQueryParams(const string &key, const string &value) {
    req.queryParams[key] = value;
    return *this;
  }

  HttpRequestBuilder &withBody(const string &body) {
    req.body = body;
    return *this;
  }

  HttpRequestBuilder &withTimeout(int timeout) {
    req.timeout = timeout;
    return *this;
  }

  // Build method to create the immutable HttpRequest object
  HttpRequest build() {
    // Validation logic can be added here
    if (req.url.empty()) {
      Logger::Instance().error("URL cannot be empty");
      throw runtime_error("URL cannot be empty");
    }

    return req;
  }
};

int main() {
  Logger::Instance().info("logger done!");
  // Using Builder Pattern (nested class)
  HttpRequestBuilder request =
      HttpRequestBuilder()
          .withUrl("https://api.example.com")
          .withMethod("POST")
          .withHeader("Content-Type", "application/json")
          .withHeader("Accept", "application/json")
          .withQueryParams("key", "1245")
          .withBody("{\"name\": \"Aditya\"}")
          .withTimeout(60);

  request.withTimeout(40);
  HttpRequest req = request.build();
  request.withTimeout(10);
  HttpRequest req1 = request.build();
  Logger::Instance().info("request sent");
  req1.execute(); // Guaranteed to be in a consistent state
}
