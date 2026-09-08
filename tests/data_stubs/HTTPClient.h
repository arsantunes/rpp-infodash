#pragma once
#include "WiFiClientSecure.h"
#include <deque>
#include <vector>
#include <stdexcept>
constexpr int HTTP_CODE_OK = 200;
struct TestHttpResponse {
  int status;
  std::string body;
  bool disconnect = false;
};
inline std::deque<TestHttpResponse> httpResponses;
inline std::vector<std::string> httpRequests;
class HTTPClient {
public:
  void setTimeout(int) {}
  bool begin(WiFiClientSecure &, const String &url) { url_ = url; return true; }
  bool begin(WiFiClientSecure &, const String &host, int, const String &uri, bool) {
    url_ = host + uri; return true;
  }
  int GET() {
    if (httpResponses.empty()) throw std::runtime_error("unexpected HTTP request");
    httpRequests.emplace_back(url_.c_str());
    const auto response = httpResponses.front();
    httpResponses.pop_front();
    stream_.body = response.body;
    stream_.position = 0;
    if (response.disconnect) WiFi.connection = WL_DISCONNECTED;
    return response.status;
  }
  WiFiClient &getStream() { return stream_; }
  void end() {}
private:
  String url_;
  WiFiClient stream_;
};
