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
struct TestHttpAttempt {
  std::string url;
  bool http10;
  int timeoutMs;
  uint32_t startedAtMs;
  int clientStopsAtBegin;
  bool ended = false;
};
inline std::vector<TestHttpAttempt> httpAttempts;
inline std::deque<bool> httpBeginResults;
class HTTPClient {
public:
  void setTimeout(int timeoutMs) { timeoutMs_ = timeoutMs; }
  void useHTTP10(bool enabled) { http10_ = enabled; }
  bool begin(WiFiClientSecure &client, const String &url) {
    url_ = url;
    attemptIndex_ = httpAttempts.size();
    httpAttempts.push_back({url.c_str(), http10_, timeoutMs_, millis(), client.stopCalls});
    if (httpBeginResults.empty()) return true;
    const bool result = httpBeginResults.front();
    httpBeginResults.pop_front();
    return result;
  }
  bool begin(WiFiClientSecure &client, const String &host, int, const String &uri, bool) {
    return begin(client, host + uri);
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
  void end() { httpAttempts.at(attemptIndex_).ended = true; }
private:
  bool http10_ = false;
  int timeoutMs_ = 0;
  size_t attemptIndex_ = 0;
  String url_;
  WiFiClient stream_;
};
